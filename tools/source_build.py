#!/usr/bin/env python3
"""Link compiled source units in place of their configured original ranges and verify the target."""

import argparse
import concurrent.futures
import csv
import hashlib
import json
import os
import platform
import re
import shutil
import struct
import subprocess
import sys
import threading
from pathlib import Path

import baseline
import prodg_cc
import setup_compiler
import sdk_cc


ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build" / "source"
NEUTRAL = re.compile(r"(?:fn|lbl)_([0-9A-F]{8})")
SAFE_PATH = re.compile(r"[A-Za-z0-9_./+-]+")
LINKER_SYMBOLS = {"__start", "_SDA_BASE_", "_SDA2_BASE_"}
# CodeWarrior's name for a function-local static of an `extern inline` function, which it emits as
# a weak object in every object that includes the function's header (plan(), weak inline statics).
WEAK_INLINE_STATIC = re.compile(r"[A-Za-z_][A-Za-z0-9_]*\$localstatic[0-9]+\$[A-Za-z_][A-Za-z0-9_]*")
# SN's ngcld defines _f_<section> at the start of each output section and _e_<section> one past
# its last object; start-up code that clears .bss and .sbss names them. A configured external of
# that form is given to the linker as an absolute symbol, like the out-of-image addresses, and owns
# no bytes. It must name a target section .<section>: _f_ at its start, _e_ after its start and at
# most at its end (linker_bound).
LINKER_BOUNDARY = re.compile(r"_([fe])_([A-Za-z0-9_]+)")
# The entry symbol is defined by the link script unless a linked unit (the start-up code) defines
# it; that definition must lie at the target's entry address.
ENTRY_SYMBOL = "__start"
LINK_TIMEOUT = 600
# A unit with holdouts compiles each function into its own section, so a holdout's code can be
# left out of the link while every other function keeps its bytes (holdout_object). The flag
# comes from the unit's named profile (owner ruling of 2026-11-20); load_manifest requires it.
FUNCTION_SECTIONS = "-ffunction-sections"
# Extracted assets (owner ruling of 2026-12-03): a unit may define a data object whose initial
# bytes are an original asset kept out of Git, such as the system font image. The build writes
# those bytes from the verified original executable to ASSETS/<file>, an include file of
# comma-separated byte values that the unit's source includes in the object's initializer.
ASSETS = ROOT / "build" / "assets"
ASSET_FILE = re.compile(r"[A-Za-z0-9_]+\.inc")
# Build inputs the report is bound to; tools/progress.py rejects reports from other versions.
TRUSTED_TOOLS = ("tools/source_build.py", "tools/prodg_cc.py", "tools/sdk_cc.py", "tools/setup_compiler.py",
                 "tools/baseline.py", "tools/compiler-tools.json", "tools/baseline-tools.json",
                 "tools/diagnostic_object.py", "config/GN7E69-rev0/baseline.json", "config/GN7E69-rev0/analysis.json")

SHT_PROGBITS, SHT_SYMTAB, SHT_STRTAB, SHT_NOBITS = 1, 2, 3, 8
SHF_WRITE, SHF_ALLOC, SHF_EXECINSTR = 1, 2, 4
SHN_UNDEF, SHN_ABS, SHN_COMMON = 0, 0xFFF1, 0xFFF2
STB_LOCAL, STB_GLOBAL, STB_WEAK = 0, 1, 2
STT_OBJECT, STT_FUNC, STT_SECTION, STT_FILE = 1, 2, 3, 4


def address(text):
    if not isinstance(text, str) or not re.fullmatch(r"0x[0-9A-F]{8}", text):
        raise ValueError(f"Address must be written as 0xXXXXXXXX in uppercase hexadecimal: {text!r}")
    return int(text, 16)


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


# ELF32 big-endian PowerPC reading and raw-object writing -----------------------------------

def read_elf(data):
    """Return the allocatable sections and the symbols of a relocatable or executable ELF."""
    if data[:7] != b"\x7fELF\x01\x02\x01" or struct.unpack_from(">H", data, 18)[0] != 20:
        raise ValueError("Not a big-endian PowerPC ELF32 file")
    shoff = struct.unpack_from(">I", data, 32)[0]
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", data, 46)
    headers = []
    for index in range(shnum):
        fields = struct.unpack_from(">IIIIIIIIII", data, shoff + index * shentsize)
        headers.append(dict(zip(("name", "type", "flags", "addr", "offset", "size",
                                 "link", "info", "align", "entsize"), fields)))

    def string(table, offset):
        start = headers[table]["offset"] + offset
        return data[start:data.index(b"\0", start)].decode("ascii")

    sections = []
    for index, header in enumerate(headers):
        header["index"] = index
        header["name"] = string(shstrndx, header["name"]) if index else ""
        if header["type"] == SHT_PROGBITS:
            header["data"] = data[header["offset"]:header["offset"] + header["size"]]
        sections.append(header)
    symbols = []
    for header in sections:
        if header["type"] != SHT_SYMTAB:
            continue
        for index in range(1, header["size"] // 16):
            name, value, size, info, _, shndx = struct.unpack_from(
                ">IIIBBH", data, header["offset"] + index * 16)
            symbols.append({"name": string(header["link"], name), "value": value, "size": size,
                            "bind": info >> 4, "type": info & 15, "shndx": shndx})
    return sections, symbols


def write_object(path, sections, symbols=()):
    """Write a relocatable ELF with the given sections and global symbols; no relocations."""
    names = bytearray(b"\0")

    def intern(table, text):
        offset = len(table)
        table += text.encode("ascii") + b"\0"
        return offset

    strtab = bytearray(b"\0")
    entries = [struct.pack(">IIIBBH", 0, 0, 0, 0, 0, 0),
               struct.pack(">IIIBBH", intern(strtab, Path(path).name), 0, 0, STT_FILE, 0, SHN_ABS)]
    for index in range(len(sections)):
        entries.append(struct.pack(">IIIBBH", 0, 0, 0, STT_SECTION, 0, index + 1))
    local_count = len(entries)
    for symbol in symbols:
        entries.append(struct.pack(">IIIBBH", intern(strtab, symbol["name"]), symbol["value"],
                                   symbol.get("size", 0), (symbol.get("bind", STB_GLOBAL) << 4)
                                   | symbol.get("type", 0), 0, symbol["shndx"]))
    body = bytearray(52)
    headers = [(0,) * 10]
    for section in sections:
        nobits = section["type"] == SHT_NOBITS
        offset = len(body)
        if not nobits:
            body += section["data"]
        body += b"\0" * (-len(body) % 4)
        headers.append((intern(names, section["name"]), section["type"], section["flags"], 0, offset,
                        section["size"], 0, 0, section.get("align", 1), 0))
    symtab_index = len(headers)
    for name, kind, content, link, info, align, entsize in (
            (".symtab", SHT_SYMTAB, b"".join(entries), symtab_index + 1, local_count, 4, 16),
            (".strtab", SHT_STRTAB, bytes(strtab), 0, 0, 1, 0)):
        headers.append((intern(names, name), kind, 0, 0, len(body), len(content), link, info, align, entsize))
        body += content + b"\0" * (-len(content) % 4)
    shstrndx = len(headers)
    name_offset = intern(names, ".shstrtab")
    headers.append((name_offset, SHT_STRTAB, 0, 0, len(body), len(names), 0, 0, 1, 0))
    body += names + b"\0" * (-len(names) % 4)
    struct.pack_into(">16sHHIIIIIHHHHHH", body, 0, b"\x7fELF\x01\x02\x01" + b"\0" * 9, 1, 20, 1, 0, 0,
                     len(body), 0x80000000, 52, 0, 0, 40, len(headers), shstrndx)
    for header in headers:
        body += struct.pack(">IIIIIIIIII", *header)
    Path(path).write_bytes(bytes(body))


# Target and manifest ----------------------------------------------------------------------

def target_sections(binary, target, small_data):
    """Placeholder sections with their target extents, contents and DOL kinds."""
    loaded = {}
    for index in range(18):
        offset, start, size = (struct.unpack_from(">I", binary, base + index * 4)[0]
                               for base in (0x00, 0x48, 0x90))
        if size:
            loaded[start] = {"offset": offset, "size": size, "kind": "code" if index < 7 else "data"}
    bss_start, bss_size = struct.unpack_from(">II", binary, 0xD8)
    starts = [address(value) for value in target["sections"].values()]
    sections = []
    for name, start in zip(target["sections"], starts):
        if start in loaded:
            entry = loaded.pop(start)
            contents = binary[entry["offset"]:entry["offset"] + entry["size"]]
            kind, size = entry["kind"], entry["size"]
        else:
            # Uninitialized placeholders extend to the next placeholder or the DOL BSS end.
            end = min([s for s in starts if s > start] + [bss_start + bss_size])
            if not bss_start <= start < end <= bss_start + bss_size:
                raise ValueError(f"Placeholder {name} is neither loaded nor uninitialized")
            contents, kind, size = None, "bss", end - start
        sections.append({"name": name, "output": small_data.get(name, name), "start": start,
                         "end": start + size, "kind": kind, "contents": contents})
    if loaded:
        raise ValueError("Executable sections are missing from the placeholder configuration")
    return sections


def language_flags(profile):
    """The wrapper's -x option for a profile that sets its language; the flags are then part of
    every unit's flags, so the compile cache key and the report record it."""
    return ["-x", profile["language"]] if "language" in profile else []


def load_manifest(manifest, sections, compiler_version, comparisons=None, evidence=None):
    """Validate the unit manifest; return (units, externals, include directories).

    `comparisons` is the parsed comparisons.json and `evidence` the rows of evidence.tsv (as
    holdout_evidence reads them); each is read from the repository only when a unit declares
    holdouts, which must be registered partials there with a HOLDOUT: evidence row each."""
    if manifest.get("schema") != 1 or manifest.get("target") != "GN7E69-rev0":
        raise ValueError("Unit manifest must use schema 1 for target GN7E69-rev0")
    if manifest.get("compiler") != compiler_version:
        raise ValueError("Unit manifest compiler differs from the pinned compiler")
    allowed = {"schema", "target", "compiler", "include_dirs", "profiles", "externals", "units"}
    if set(manifest) - allowed:
        raise ValueError(f"Unknown manifest fields: {sorted(set(manifest) - allowed)}")
    for directory in manifest.get("include_dirs", []):
        repository_path(directory)
    profiles = manifest.get("profiles", {})
    versions = {}
    for name, profile in profiles.items():
        if set(profile) - {"source_root", "compiler", "compiler_version", "include_dirs", "language"} \
                != {"flags", "evidence"} or not profile["evidence"].strip():
            raise ValueError(f"Profile {name} needs flags, an evidence locator and optionally source_root")
        if "source_root" in profile:
            source_root(profile["source_root"])
        compiler = profile.get("compiler", "prodg")
        if compiler not in {"prodg", "mwcc"}:
            raise ValueError(f"Profile {name} uses an unsupported compiler")
        # An SDK profile may select another pinned CodeWarrior version for a whole library; the
        # versions it may name are listed in tools/compiler-tools.json.
        if compiler == "mwcc":
            default, extra = setup_compiler.sdk_versions()
            versions[name] = profile.get("compiler_version", default)
            if "compiler_version" in profile and profile["compiler_version"] not in extra:
                raise ValueError(f"Profile {name} selects an SDK compiler that is not pinned")
        elif "compiler_version" in profile:
            raise ValueError(f"Profile {name}: compiler_version applies only to SDK profiles")
        else:
            versions[name] = compiler_version
        # "language" sets the front end for every unit of the profile (ProDG -x), for files whose
        # name does not give it, such as a .c file the original build compiled as C++.
        if "language" in profile and (compiler != "prodg" or profile["language"] not in prodg_cc.CPP_LANG):
            raise ValueError(f"Profile {name} language must be c or c++ for the ProDG compiler")
        for directory in profile.get("include_dirs", []):
            repository_path(directory)
        flags = profile["flags"]
        if not all(isinstance(flag, str) for flag in flags) or prodg_cc.OPTIONS & set(flags) \
                or any(flag.startswith("-I") and not (compiler == "mwcc" and flag == "-I-") for flag in flags):
            raise ValueError(f"Profile {name} contains wrapper options or include paths")
        if compiler == "mwcc":
            sdk_cc.validate_flags(flags)
        else:
            prodg_cc.parse(flags + ["--dir", ".", "-c", "unit.c", "-o", "unit.o"])
    externals = {}
    for name, entry in manifest.get("externals", {}).items():
        if NEUTRAL.fullmatch(name) or name in LINKER_SYMBOLS or set(entry) != {"address", "evidence"} \
                or not entry["evidence"].strip():
            raise ValueError(f"External {name} must be a non-neutral name with address and evidence")
        externals[name] = address(entry["address"])
    by_name = {section["name"]: section for section in sections}
    units, ranges, sources, followed, asset_files = [], [], set(), [], set()
    for unit in manifest.get("units", []):
        if set(unit) - {"link_roots", "folded", "storage", "kept_locals", "holdouts", "assets"} \
                != {"source", "profile", "evidence", "sections"} \
                or not unit["evidence"].strip():
            raise ValueError("Each unit needs exactly source, profile, evidence and sections; "
                             "flags belong to a profile")
        source = repository_path(unit["source"])
        if unit["source"] in sources:
            raise ValueError(f"Duplicate unit source {unit['source']}")
        sources.add(unit["source"])
        if unit["profile"] not in profiles:
            raise ValueError(f"Unit {unit['source']} uses unknown profile {unit['profile']}")
        roots = unit.get("link_roots")
        # A unit that configures no code range keeps none of its functions: the linker discarded
        # every one (owner ruling of 2026-12-03), so its link_roots list no symbols and name each
        # discarded function, and only its data is linked.
        codeless = all((by_name.get(entry.get("placement")) or {}).get("kind") != "code"
                       for entry in unit["sections"] if isinstance(entry, dict))
        # A holdouts unit's link_roots list only its discarded functions; holdout_functions checks them.
        if roots is not None and "holdouts" not in unit:
            # SDK libraries discard unknown library code; any other unit names each function
            # the linker discards, and retained_layout checks that list exactly. A unit whose
            # roots exist only so the linker drops its folded functions may discard nothing else.
            # An SDK unit without kept code names its discarded functions too (units without kept code).
            keys = {"symbols", "evidence"}
            if profiles[unit["profile"]].get("compiler", "prodg") != "mwcc" or codeless:
                keys = keys | {"discarded"}
            names = link_root_names
            if not isinstance(roots, dict) or set(roots) != keys \
                    or not isinstance(roots["evidence"], str) or not roots["evidence"].strip() \
                    or not names(roots["symbols"], empty=codeless and "discarded" in keys) \
                    or (not roots["symbols"] and (not roots.get("discarded") or "folded" in unit)) \
                    or ("discarded" in keys and (not names(roots["discarded"], empty="folded" in unit)
                                                 or set(roots["discarded"]) & set(roots["symbols"]))):
                raise ValueError("link_roots need distinct symbol names and retention evidence"
                                 + ("" if "discarded" not in keys else
                                    ", and a list of the discarded functions"))
        placed = []
        for entry in unit["sections"]:
            if set(entry) - {"follows"} != {"section", "placement", "start", "end"}:
                raise ValueError(f"Unit {unit['source']} section entries need section, placement, start, end "
                                 "and optionally follows")
            target = by_name.get(entry["placement"])
            start, end = address(entry["start"]), address(entry["end"])
            if target is None or not target["start"] <= start < end <= target["end"]:
                raise ValueError(f"{unit['source']} {entry['section']} range is outside {entry['placement']}")
            # A unit with holdouts maps its code section once per linked run between them.
            if any(entry["section"] == other["section"] for other in placed) \
                    and not ("holdouts" in unit and target["kind"] == "code" and "follows" not in entry):
                raise ValueError(f"{unit['source']} maps {entry['section']} more than once")
            follows = entry.get("follows")
            if "follows" in entry and (target["kind"] != "code" or not isinstance(follows, str)):
                raise ValueError(f"{unit['source']} {entry['section']}: follows names the unit's own code "
                                 "section and applies only to data placed in a code section")
            placed.append({"section": entry["section"], "placement": entry["placement"],
                           "start": start, "end": end, "kind": target["kind"], "follows": follows})
            ranges.append((start, end, unit["source"]))
        if not placed:
            raise ValueError(f"Unit {unit['source']} has no configured ranges")
        for entry in placed:
            if entry["follows"] is None:
                continue
            code = followed_code(placed, entry)
            if code is None or code["follows"] is not None or code["placement"] != entry["placement"] \
                    or not code["end"] <= entry["start"]:
                raise ValueError(f"{unit['source']} {entry['section']} must follow another configured section "
                                 f"of the same unit earlier in {entry['placement']}")
            followed.append((code["end"], entry["start"], unit["source"], entry["section"]))
        folded = folded_symbols(unit.get("folded"), placed, unit["source"])
        assets = asset_entries(unit.get("assets"), placed, unit["source"])
        for row in assets or ():
            if row["file"] in asset_files:
                raise ValueError(f"{unit['source']}: asset file {row['file']} is already used")
            asset_files.add(row["file"])
        storage = storage_symbols(unit.get("storage"), sections, unit["source"])
        for name, (start, end) in (storage or {}).items():
            ranges.append((start, end, f"{unit['source']} storage {name}"))
        holdouts = None
        if "holdouts" in unit:
            if comparisons is None:
                comparisons = json.loads((ROOT / "config/GN7E69-rev0/comparisons.json").read_text())
            if evidence is None:
                evidence = holdout_evidence(ROOT)
            holdouts = holdout_functions(unit, placed, comparisons, evidence, by_name)
            for row in holdouts:
                ranges.append((row["start"], row["end"], f"{unit['source']} holdout {row['symbol']}"))
                if "pool" in row:
                    ranges.append((row["pool"]["start"], row["pool"]["end"],
                                   f"{unit['source']} holdout {row['symbol']} pool"))
        kept = kept_symbols(unit.get("kept_locals"), placed, unit["source"], holdouts)
        if folded and kept and set(folded) & set(kept):
            raise ValueError(f"{unit['source']}: a symbol cannot be both folded and kept")
        # Owner ruling of 2026-11-20: -ffunction-sections comes from a named profile, never from
        # the tool. A holdouts unit needs such a ProDG profile, and only a holdouts unit may use one
        # (its code is linked from the derived object's runs, not from per-function sections).
        sectioned = FUNCTION_SECTIONS in profiles[unit["profile"]]["flags"]
        if holdouts and (not sectioned or profiles[unit["profile"]].get("compiler", "prodg") != "prodg"):
            raise ValueError(f"{unit['source']}: holdouts need a named ProDG profile whose flags include "
                             f"{FUNCTION_SECTIONS} (for example game_cpp_holdouts), not {unit['profile']}")
        if sectioned and not holdouts:
            raise ValueError(f"{unit['source']}: profile {unit['profile']} compiles with {FUNCTION_SECTIONS}, "
                             "which only a unit with holdouts may use")
        root = profiles[unit["profile"]].get("source_root")
        compile_path = None
        if root:
            directory, prefix, depth = source_root(root)
            relative = Path(unit["source"]).relative_to(directory) \
                if Path(unit["source"]).is_relative_to(directory) else None
            if relative is None:
                raise ValueError(f"Unit {unit['source']} is outside its profile's source root {directory}")
            compile_path = f"{prefix}/{relative.as_posix()}"
        units.append({"source": unit["source"], "path": source, "profile": unit["profile"],
                      "flags": language_flags(profiles[unit["profile"]]) + profiles[unit["profile"]]["flags"],
                      "sections": placed,
                      "compiler": profiles[unit["profile"]].get("compiler", "prodg"),
                      "compiler_version": versions[unit["profile"]],
                      "include_dirs": profiles[unit["profile"]].get("include_dirs", []),
                      "source_root": root, "compile_path": compile_path, "link_roots": roots,
                      "folded": folded, "storage": storage, "kept_locals": kept, "holdouts": holdouts,
                      "assets": assets})
    ranges.sort()
    for left, right in zip(ranges, ranges[1:]):
        if right[0] < left[1]:
            raise ValueError(f"Configured ranges overlap: {left[2]} and {right[2]}")
    for gap_start, gap_end, source, name in followed:
        if any(gap_start < end and start < gap_end for start, end, _ in ranges):
            raise ValueError(f"{source} {name}: another configured range lies between it and the code it follows")
    return units, externals, [directory for directory in manifest.get("include_dirs", [])]


def followed_code(placed, entry):
    """The configured section that data entry `entry` follows, or None. A holdouts unit maps its
    .text once per linked run, so data that follows .text follows the run that ends last."""
    return max((other for other in placed if other["section"] == entry["follows"] and other is not entry),
               key=lambda other: other["end"], default=None)


def link_root_names(values, empty=False):
    """Whether `values` is a list of distinct symbol names link_roots may list (non-empty unless `empty`)."""
    return isinstance(values, list) and (empty or bool(values)) and len(set(values)) == len(values) \
        and all(isinstance(n, str) and re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", n)
                and n not in LINKER_SYMBOLS and not n.startswith("__original_") for n in values)


def folded_symbols(folded, placed, source):
    """Validate a unit's folded local duplicates; return {name: target address} or None.

    `folded` is {"symbols": {name: address}, "evidence": locator}. Each name is a local symbol
    the unit defines that the original linker folded into a byte-identical same-named local
    of another file at that address, or a global the unit defines that duplicates another
    file's definition at that address, the one the original linker kept; fold_object checks the
    compiled object."""
    if folded is None:
        return None
    if not isinstance(folded, dict) or set(folded) != {"symbols", "evidence"} \
            or not isinstance(folded["evidence"], str) or not folded["evidence"].strip() \
            or not isinstance(folded["symbols"], dict) or not folded["symbols"]:
        raise ValueError(f"{source}: folded needs a non-empty symbols map and evidence")
    result = {}
    for name, value in folded["symbols"].items():
        if not name or NEUTRAL.fullmatch(name) or name in LINKER_SYMBOLS:
            raise ValueError(f"{source}: folded symbol {name!r} must be a descriptive name")
        result[name] = address(value)
        if any(entry["start"] <= result[name] < entry["end"] for entry in placed):
            raise ValueError(f"{source}: folded symbol {name} targets the unit's own range")
    return result


def asset_entries(assets, placed, source):
    """Validate a unit's extracted assets; return [{"symbol", "start", "end", "file"}] or None.

    `assets` lists {"symbol", "start", "end", "file"} rows. Each row names a data object the unit
    defines over exactly start-end, inside one of the unit's configured initialized-data ranges
    (never code or uninitialized data), whose initial bytes the build writes from the verified
    original to ASSETS/<file> for the source to include. check_assets requires an exact evidence
    data row for the extent and check_asset_symbols the compiled object's extent."""
    if assets is None:
        return None
    if not isinstance(assets, list) or not assets:
        raise ValueError(f"{source}: assets must list the extracted data objects")
    rows = []
    for row in assets:
        if not isinstance(row, dict) or set(row) != {"symbol", "start", "end", "file"} \
                or not isinstance(row["symbol"], str) or not isinstance(row["file"], str):
            raise ValueError(f"{source}: asset rows need symbol, start, end and file")
        name, start, end = row["symbol"], address(row["start"]), address(row["end"])
        if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name) or NEUTRAL.fullmatch(name):
            raise ValueError(f"{source}: asset symbol {name!r} must be a descriptive name")
        if not ASSET_FILE.fullmatch(row["file"]):
            raise ValueError(f"{source}: asset file {row['file']!r} must be a plain .inc file name")
        if not start < end or not any(entry["kind"] == "data" and entry["start"] <= start < end <= entry["end"]
                                      for entry in placed):
            raise ValueError(f"{source}: asset {name} 0x{start:08X}-0x{end:08X} is not inside one of the "
                             "unit's initialized-data ranges")
        rows.append({"symbol": name, "start": start, "end": end, "file": row["file"]})
    rows.sort(key=lambda row: row["start"])
    if any(right["start"] < left["end"] for left, right in zip(rows, rows[1:])) \
            or len({row["symbol"] for row in rows}) != len(rows) or len({row["file"] for row in rows}) != len(rows):
        raise ValueError(f"{source}: assets overlap or repeat a symbol or file")
    return rows


def check_assets(units, data):
    """Each asset extent must equal an evidence data row with exact edges."""
    for unit in units:
        for row in unit.get("assets") or ():
            if (row["start"], row["end"]) not in data:
                raise ValueError(f"{unit['source']}: asset {row['symbol']} 0x{row['start']:08X}-0x{row['end']:08X} "
                                 "does not equal an evidence data row with exact edges")


def write_assets(units, sections):
    """Write each unit's asset bytes, taken from the verified original's sections, to ASSETS."""
    ASSETS.mkdir(parents=True, exist_ok=True)
    for unit in units:
        for row in unit.get("assets") or ():
            section = next(s for s in sections if s["kind"] == "data" and s["start"] <= row["start"] < row["end"] <= s["end"])
            data = section["contents"][row["start"] - section["start"]:row["end"] - section["start"]]
            lines = (", ".join(f"0x{value:02X}" for value in data[at:at + 16]) + ","
                     for at in range(0, len(data), 16))
            text = "/* Generated by tools/source_build.py from the original executable; not in Git. */\n" \
                + "\n".join(lines) + "\n"
            path = ASSETS / row["file"]
            if not path.is_file() or path.read_text() != text:
                path.write_text(text)
    # A file no unit configures any more is removed, so no unit can still include it; only files
    # this function wrote (named as assets and starting with its header) are deleted.
    configured = {row["file"] for unit in units for row in unit.get("assets") or ()}
    for path in ASSETS.glob("*.inc"):
        if path.name not in configured and ASSET_FILE.fullmatch(path.name) \
                and path.read_text().startswith("/* Generated by tools/source_build.py"):
            path.unlink()


def check_asset_symbols(unit, symbols):
    """Each asset's symbol is one object the compiled unit defines over exactly the asset extent."""
    placed = {entry["index"]: entry for entry in unit["sections"] if "index" in entry}
    for row in unit.get("assets") or ():
        found = [symbol for symbol in symbols if symbol["name"] == row["symbol"] and symbol["type"] == STT_OBJECT
                 and symbol["shndx"] in placed]
        if len(found) != 1 or placed[found[0]["shndx"]]["start"] + found[0]["value"] != row["start"] \
                or found[0]["size"] != row["end"] - row["start"]:
            raise ValueError(f"{unit['source']}: asset {row['symbol']} is not one compiled object at "
                             f"0x{row['start']:08X}-0x{row['end']:08X}")


def storage_symbols(storage, sections, source):
    """Validate a unit's storage map; return {name: (start, end)} or None.

    `storage` lists {"symbol", "start", "end"} rows. A COMMON symbol has no section, so the
    original linker chose its address: after every file's .bss, or among one file's own
    uninitialized objects. A file static (a local object in the file's .bss or .sbss) may be
    mapped too, when the target interleaves that section's objects with other storage so that
    the section cannot be placed as one range (owner ruling of 2026-11-20 on #1368, questions 1
    and 5). Each row gives one such symbol the target extent an evidenced storage map records
    for it. The extent lies in one uninitialized or initialized data section, outside every
    configured range (load_manifest checks overlaps); common_object and plan() check it against
    the compiled object, and build() checks it against the evidence table."""
    if storage is None:
        return None
    if not isinstance(storage, list) or not storage:
        raise ValueError(f"{source}: storage must list COMMON symbols or file statics with their target extents")
    result = {}
    for row in storage:
        if not isinstance(row, dict) or set(row) != {"symbol", "start", "end"} \
                or not isinstance(row["symbol"], str) or not row["symbol"]:
            raise ValueError(f"{source}: storage rows need symbol, start and end")
        name = row["symbol"]
        if NEUTRAL.fullmatch(name) or name in LINKER_SYMBOLS or name.startswith(("__original_", "__storage_")):
            raise ValueError(f"{source}: storage symbol {name} must be the compiled COMMON or file-static name")
        if name in result:
            raise ValueError(f"{source}: duplicate storage symbol {name}")
        start, end = address(row["start"]), address(row["end"])
        if not any(section["kind"] != "code" and section["start"] <= start < end <= section["end"]
                   for section in sections):
            raise ValueError(f"{source}: storage {name} 0x{start:08X}-0x{end:08X} is not inside one data section")
        result[name] = (start, end)
    return result


def storage_reference(start):
    """The undefined global a mapped file static's references name; plan() defines it at `start`."""
    return f"__storage_{start:08X}"


def common_object(native, storage, output, source):
    """Model the original linker's allocation of a unit's mapped COMMON symbols and file statics.

    Every COMMON symbol of the object must have exactly one storage row, at its compiled size
    and COMMON alignment (the symbol value), and every row must name such a symbol or a mapped
    file static. In the derived object each mapped COMMON symbol's table entry becomes an
    undefined global reference, which the link resolves to the definition plan() places at its
    storage address. (ngcld 3.9.3 links a COMMON symbol against such a definition but warns,
    L0016, when the COMMON is small enough for small data and the definition lies outside a
    small-data section.)

    A file static is a local, sized, untyped or object symbol of an uninitialized (.bss/.sbss)
    section. Its row must give its compiled size, at its compiled alignment (the section's, or
    the largest power of two dividing its offset when that is smaller). Mapping one file static
    of a section maps the section: every other symbol defined in it must be a mapped file static
    too (the section is placed by the map, never also as a configured range), and every
    relocation that reaches the section, through a static or the section symbol, must land
    inside one mapped static's extent; it is redirected to a new undefined global
    `__storage_<start>` with the offset into the static as its addend, which plan() defines at
    the static's target start. The section's size becomes 0 and its alignment 1, and the statics
    become local absolute symbols at their target addresses, so the linker allocates nothing for
    them and cannot pad the output section for them either.
    Section bytes, other relocations and every other symbol are unchanged. Writes `output` and
    returns {static name: compiled section name}."""
    data = bytearray(native)
    sections, symbols = read_elf(bytes(data))
    tables = [section for section in sections if section["type"] == SHT_SYMTAB]
    if len(tables) != 1:
        raise ValueError(f"{source}: storage requires exactly one symbol table")
    symtab, strtab = tables[0], sections[tables[0]["link"]]
    commons, statics = {}, {}
    nobits = {section["index"]: section for section in sections
              if section["type"] == SHT_NOBITS and section["flags"] & SHF_ALLOC}
    for index, symbol in enumerate(symbols, 1):
        if symbol["shndx"] != SHN_COMMON:
            continue
        name = symbol["name"]
        if name not in storage:
            raise ValueError(f"{source}: common symbol {name} has no placement")
        start, end = storage[name]
        if name in commons or symbol["bind"] != STB_GLOBAL or end - start != symbol["size"] \
                or start % max(symbol["value"], 1):
            raise ValueError(f"{source}: storage {name} differs from its compiled COMMON size or alignment")
        commons[name] = index
    for name in sorted(set(storage) - set(commons), key=lambda name: storage[name]):
        found = [index for index, symbol in enumerate(symbols, 1) if symbol["name"] == name]
        symbol = symbols[found[0] - 1] if len(found) == 1 else None
        section = nobits.get(symbol["shndx"]) if symbol else None
        if symbol is None or section is None or symbol["bind"] != STB_LOCAL \
                or symbol["type"] not in (0, STT_OBJECT) or not symbol["size"] \
                or symbol["value"] + symbol["size"] > section["size"]:
            raise ValueError(f"{source}: storage names a symbol that is not a compiled COMMON symbol "
                             f"or file static: {name}")
        start, end = storage[name]
        align = max(section["align"], 1)
        if symbol["value"]:
            align = min(align, symbol["value"] & -symbol["value"])
        if end - start != symbol["size"] or start % align:
            raise ValueError(f"{source}: storage {name} differs from its compiled size or alignment")
        statics[found[0]] = (name, symbol, section, len(symbols) + 1 + len(statics))
    mapped = {section["index"] for _, _, section, _ in statics.values()}
    for index, symbol in enumerate(symbols, 1):
        if symbol["shndx"] in mapped and symbol["type"] != STT_SECTION and index not in statics:
            section = nobits[symbol["shndx"]]["name"]
            raise ValueError(f"{source}: file static {symbol['name'] or '(unnamed)'} in {section} has no "
                             f"placement; a section with mapped file statics is placed wholly by the map")
    if statics:
        extents = sorted(statics.items(), key=lambda item: item[1][1]["value"])
        for section in sections:
            if section["type"] == 9 and sections[section["info"]]["flags"] & SHF_ALLOC:
                raise ValueError(f"{source}: file-static storage requires explicit-addend relocations")
            if section["type"] != 4:
                continue
            for at in range(section["offset"], section["offset"] + section["size"], 12):
                site, info, addend = struct.unpack_from(">IIi", data, at)
                index = info >> 8
                if not 0 < index <= len(symbols) or symbols[index - 1]["shndx"] not in mapped:
                    continue
                reached = symbols[index - 1]["value"] + addend
                owner = next((item for number, item in extents
                              if item[2]["index"] == symbols[index - 1]["shndx"]
                              and (index == number or symbols[index - 1]["type"] == STT_SECTION)
                              and item[1]["value"] <= reached < item[1]["value"] + item[1]["size"]), None)
                if owner is None:
                    raise ValueError(f"{source}: a relocation reaches {nobits[symbols[index - 1]['shndx']]['name']} "
                                     "outside its mapped file statics")
                struct.pack_into(">Ii", data, at + 4, owner[3] << 8 | info & 255, reached - owner[1]["value"])
        for index, (name, symbol, section, _) in statics.items():
            at = symtab["offset"] + index * 16
            struct.pack_into(">I", data, at + 4, storage[name][0])
            struct.pack_into(">H", data, at + 14, SHN_ABS)
        shoff = struct.unpack_from(">I", data, 32)[0]
        for index in mapped:
            # Size 0 and alignment 1: the linker still sees the input section (and may place it
            # as an orphan in the output section of its name), but it can neither take nor pad bytes.
            struct.pack_into(">I", data, shoff + index * 40 + 20, 0)
            struct.pack_into(">I", data, shoff + index * 40 + 32, 1)
    for index in commons.values():
        at = symtab["offset"] + index * 16
        struct.pack_into(">II", data, at + 4, 0, 0)
        struct.pack_into(">H", data, at + 14, SHN_UNDEF)
    if not statics:
        Path(output).write_bytes(bytes(data))
        return {}
    added, names = [], b""
    for name, _, _, _ in sorted(statics.values(), key=lambda item: item[3]):
        added.append(struct.pack(">IIIBBH", strtab["size"] + len(names), 0, 0, STB_GLOBAL << 4, 0, SHN_UNDEF))
        names += storage_reference(storage[name][0]).encode("ascii") + b"\0"
    append_symbols(data, symtab, strtab, added, names, output)
    return {name: section["name"] for name, _, section, _ in statics.values()}


def check_storage(units, data, sections):
    """Each storage extent must equal an evidence data row with exact edges, and storage in a
    loaded section must hold zero bytes in the target, as linker-allocated COMMON storage does."""
    for unit in units:
        for name, (start, end) in (unit.get("storage") or {}).items():
            if (start, end) not in data:
                raise ValueError(f"{unit['source']}: storage {name} 0x{start:08X}-0x{end:08X} does not equal "
                                 "an evidence data row with exact edges")
            section = next(s for s in sections if s["start"] <= start < end <= s["end"])
            if section["contents"] is not None \
                    and any(section["contents"][start - section["start"]:end - section["start"]]):
                raise ValueError(f"{unit['source']}: storage {name} 0x{start:08X}-0x{end:08X} is not zero "
                                 "in the target")


def kept_symbols(kept, placed, source, holdouts=None):
    """Validate a unit's kept local copies; return {name: address} or None.

    `kept_locals` is {"symbols": {name: address}, "evidence": locator}. Each name is a local
    function (or table) the unit defines at that address in its own code (or data), the one copy
    the original linker kept for the same-named references of other files; keep_object checks the
    compiled object and plan() the placed address. In a unit with `holdouts` (holdout_functions'
    rows) a kept copy must be linked: in one of the code runs or a data section, never inside a
    holdout, whose range keeps the original bytes."""
    if kept is None:
        return None
    if not isinstance(kept, dict) or set(kept) != {"symbols", "evidence"} \
            or not isinstance(kept["evidence"], str) or not kept["evidence"].strip() \
            or not isinstance(kept["symbols"], dict) or not kept["symbols"]:
        raise ValueError(f"{source}: kept_locals needs a non-empty symbols map and evidence")
    result = {}
    for name, value in kept["symbols"].items():
        if not name or NEUTRAL.fullmatch(name) or name in LINKER_SYMBOLS:
            raise ValueError(f"{source}: kept local {name!r} must be a descriptive name")
        result[name] = address(value)
        for row in holdouts or ():
            if row["start"] <= result[name] < row["end"]:
                raise ValueError(f"{source}: kept local {name} lies in holdout {row['symbol']} "
                                 f"0x{row['start']:08X}-0x{row['end']:08X}; a kept copy must be in a linked run")
        if not any(entry["follows"] is None and entry["start"] <= result[name] < entry["end"]
                   for entry in placed):
            raise ValueError(f"{source}: kept local {name} lies outside the unit's sections")
    return result


def keep_object(native, kept, output, aliases=(), runs=False):
    """Model the original linker keeping one file's local copy for other files' references.

    For each kept name, which must be exactly one local function (in code) or object (in data)
    the compiled object defines, a global symbol with the same name, value, size and section is
    appended, so other units' undefined references to the name resolve to this copy. A name in
    `aliases` is also another unit's folded duplicate of this copy and gets a second global,
    `__folded_<name>`, the name that unit's folded references use. Section bytes, relocations and
    the existing symbols are unchanged. With `runs`, `native` is a holdouts unit's derived object
    (holdout_object), whose run sections hold its local functions as untyped sized labels; such a
    label in a run is a kept function, and its global copy is typed as one. A holdout's own
    symbols are gone from that object, so a holdout cannot be kept. Writes the derived object and
    returns {name: (symbol, section)}."""
    data = bytearray(native)
    sections, symbols = read_elf(bytes(data))
    tables = [section for section in sections if section["type"] == SHT_SYMTAB]
    if len(tables) != 1:
        raise ValueError("Keeping a local requires exactly one symbol table")
    symtab, strtab = tables[0], sections[tables[0]["link"]]
    result, added, names = {}, [], b""
    for name in kept:
        found = [symbol for symbol in symbols if symbol["name"] == name]
        symbol = found[0] if len(found) == 1 else None
        section = sections[symbol["shndx"]] if symbol and 0 < symbol["shndx"] < len(sections) else None
        kind = symbol["type"] if symbol else None
        if runs and kind == 0 and section is not None and section["flags"] & SHF_EXECINSTR \
                and section["name"].startswith(".text.holdout_run_"):
            kind = STT_FUNC
        if symbol is None or symbol["bind"] != STB_LOCAL or kind not in (STT_FUNC, STT_OBJECT) \
                or section is None or section["type"] != SHT_PROGBITS or not section["flags"] & SHF_ALLOC \
                or bool(section["flags"] & SHF_EXECINSTR) != (kind == STT_FUNC) \
                or not symbol["size"] or symbol["value"] + symbol["size"] > section["size"]:
            raise ValueError(f"Kept local {name} is not one local function or object defined in the unit")
        result[name] = (symbol, section)
        for alias in [name] + ([folded_reference(name)] if name in aliases else []):
            added.append(struct.pack(">IIIBBH", strtab["size"] + len(names), symbol["value"], symbol["size"],
                                     STB_GLOBAL << 4 | kind, 0, symbol["shndx"]))
            names += alias.encode("ascii") + b"\0"
    append_symbols(data, symtab, strtab, added, names, output)
    return result


def append_symbols(data, symtab, strtab, added, names, output):
    """Write `data` to `output` with symbol entries `added` and strings `names` appended to its
    symbol and string tables, which move to the end together with a new section header table."""
    shoff = struct.unpack_from(">I", data, 32)[0]
    _, shnum = struct.unpack_from(">HH", data, 46)
    headers = [bytearray(data[shoff + index * 40:shoff + index * 40 + 40]) for index in range(shnum)]
    for header, content in ((symtab, data[symtab["offset"]:symtab["offset"] + symtab["size"]] + b"".join(added)),
                            (strtab, data[strtab["offset"]:strtab["offset"] + strtab["size"]] + names)):
        data += b"\0" * (-len(data) % 4)
        struct.pack_into(">II", headers[header["index"]], 16, len(data), len(content))
        data += content
    data += b"\0" * (-len(data) % 4)
    struct.pack_into(">I", data, 32, len(data))
    data += b"".join(headers)
    Path(output).write_bytes(bytes(data))


def folded_reference(name):
    return f"__folded_{name}"


def folded_copy(name):
    """The name a unit's own definition of a folded global duplicate takes in its derived object."""
    return f"__folded_copy_{name}"


def fold_object(native, folded, output):
    """Model the original linker folding a unit's duplicates into another file's copies.

    For each folded local name, which must be exactly one defined local function or object, the
    relocations that target it are redirected to a new undefined symbol `__folded_<name>`, which
    the link resolves to the configured address; nothing else changes (ngcld rejects relocations
    against absolute symbols). A reference into a folded extent through any other symbol
    (a section symbol or an alias) is ambiguous and fails, except a branch from inside a folded
    function to its own body, which goes with that body. The folded function's body is left
    unreferenced for the linker's retention to drop; the folded object's bytes stay in place.

    A folded name may also be one global function or object: a duplicate global definition, such
    as an inline destructor and vtable emitted by two files that each `#pragma implementation`
    the same header, where the original linker kept the first file's definition and resolved
    every reference to it. Its relocations are redirected to a new undefined global of the same
    name, which the link resolves to the other file's definition (plan() checks it lies at the
    configured address), and the unit's own definition is renamed `__folded_copy_<name>` so it no
    longer defines the name; its value, size, binding and section are unchanged.
    Writes the derived object and returns {name: (symbol, section)}; each symbol keeps its
    compiled name and binding."""
    data = bytearray(native)
    sections, symbols = read_elf(bytes(data))
    tables = [section for section in sections if section["type"] == SHT_SYMTAB]
    if len(tables) != 1:
        raise ValueError("Folding requires exactly one symbol table")
    symtab, strtab = tables[0], sections[tables[0]["link"]]
    folds, added, names = {}, [], b""
    for name in folded:
        for derived in (folded_reference(name), folded_copy(name)):
            if any(symbol["name"] == derived for symbol in symbols):
                raise ValueError(f"Folded reference {derived} is already a symbol of the unit")
        found = [index for index, symbol in enumerate(symbols, 1) if symbol["name"] == name]
        symbol = symbols[found[0] - 1] if len(found) == 1 else None
        section = sections[symbol["shndx"]] if symbol and 0 < symbol["shndx"] < len(sections) else None
        if symbol is None or symbol["bind"] not in (STB_LOCAL, STB_GLOBAL) \
                or symbol["type"] not in (STT_OBJECT, STT_FUNC) \
                or section is None or section["type"] != SHT_PROGBITS or not section["flags"] & SHF_ALLOC \
                or bool(section["flags"] & SHF_EXECINSTR) != (symbol["type"] == STT_FUNC) \
                or not symbol["size"] or symbol["value"] + symbol["size"] > section["size"]:
            raise ValueError(f"Folded symbol {name} is not one local or global function or object defined "
                             "in the unit")
        folds[found[0]] = (name, symbol, section, len(symbols) + 1 + len(added))
        reference = folded_reference(name)
        if symbol["bind"] == STB_GLOBAL:
            # The duplicate definition takes a new name; references name the global itself.
            struct.pack_into(">I", data, symtab["offset"] + found[0] * 16, strtab["size"] + len(names))
            names += folded_copy(name).encode("ascii") + b"\0"
            reference = name
        added.append(struct.pack(">IIIBBH", strtab["size"] + len(names), 0, 0, STB_GLOBAL << 4, 0, SHN_UNDEF))
        names += reference.encode("ascii") + b"\0"
    extents = [(symbol["shndx"], symbol["value"], symbol["value"] + symbol["size"])
               for _, symbol, _, _ in folds.values()]
    for index, symbol in enumerate(symbols, 1):
        if index not in folds and symbol["type"] not in (STT_SECTION, STT_FILE) \
                and any(shndx == symbol["shndx"] and start <= symbol["value"] < end
                        for shndx, start, end in extents):
            raise ValueError(f"Symbol {symbol['name']} aliases a folded symbol")
    for section in sections:
        if section["type"] == 9 and sections[section["info"]]["flags"] & SHF_ALLOC:
            raise ValueError("Folding requires explicit-addend relocations")
        if section["type"] != 4:
            continue
        for at in range(section["offset"], section["offset"] + section["size"], 12):
            site, info, addend = struct.unpack_from(">IIi", data, at)
            index = info >> 8
            # A branch inside a folded function's own body goes when the linker drops the body.
            inside = any(symbol["type"] == STT_FUNC and symbol["shndx"] == section["info"]
                         and symbol["value"] <= site < symbol["value"] + symbol["size"]
                         and 0 < index <= len(symbols) and symbols[index - 1]["shndx"] == symbol["shndx"]
                         and symbol["value"] <= symbols[index - 1]["value"] + addend
                         < symbol["value"] + symbol["size"]
                         for _, symbol, _, _ in folds.values())
            if index in folds:
                struct.pack_into(">I", data, at + 4, folds[index][3] << 8 | info & 255)
            elif inside:
                continue
            elif 0 < index <= len(symbols) and any(
                    shndx == symbols[index - 1]["shndx"] and start <= symbols[index - 1]["value"] + addend < end
                    for shndx, start, end in extents):
                raise ValueError("A relocation reaches a folded extent through another symbol")
    append_symbols(data, symtab, strtab, added, names, output)
    return {name: (symbol, section) for name, symbol, section, _ in folds.values()}


# Holdouts ----------------------------------------------------------------------------------
#
# Owner rulings of 2026-11-19 (the two released hulls) and 2026-11-20 (any file, after real
# attempts, with every holdout tracked): a file may be linked as one compiled source with only
# its non-exact functions' code left out. Those functions (the holdouts) stay registered
# partials in comparisons.json and their target ranges keep the original bytes; every data
# section of the file is linked whole, so their literal pools and jump tables must compile
# byte-exact. The unit compiles with -ffunction-sections from its named profile (for example
# game_cpp_holdouts), and the derived link object
# (holdout_object) drops each holdout's code section and redirects every reference to it to
# its target address. Tracking is enforced here: each holdout names its own source-form row in
# evidence.tsv, at its registered range, whose evidence starts with HOLDOUT: (the forms tried
# and the cause); build() refuses an exact holdout, and tools/files_closed.py never closes the file.

HOLDOUT_PREFIX = "HOLDOUT:"
HOLDOUT_LOCATOR = re.compile(r"evidence\.tsv source-form (0x[0-9A-F]{8})-(0x[0-9A-F]{8})")


def holdout_evidence(root):
    """The source-form rows of the target's evidence table: {(start, end): [evidence text]}."""
    path = Path(root) / "config/GN7E69-rev0/evidence.tsv"
    rows = {}
    if path.exists():
        with path.open() as file:
            for row in csv.DictReader(file, delimiter="\t"):
                if row["kind"] == "source-form" and row["start"] != "-" and row["end"] != "-":
                    rows.setdefault((int(row["start"], 16), int(row["end"], 16)), []).append(row["evidence"] or "")
    return rows


def holdout_record(source, symbol, start, end, locator, evidence):
    """Check a holdout's evidence locator: `evidence.tsv source-form 0xSTART-0xEND`, the holdout's
    registered range, naming exactly one row there whose evidence starts with HOLDOUT: and goes
    on to record the forms tried and the cause."""
    match = HOLDOUT_LOCATOR.fullmatch(locator) if isinstance(locator, str) else None
    if not match:
        raise ValueError(f"{source}: holdout {symbol} needs the evidence locator 'evidence.tsv source-form "
                         f"0x{start:08X}-0x{end:08X}' naming its {HOLDOUT_PREFIX} row")
    if (address(match.group(1)), address(match.group(2))) != (start, end):
        raise ValueError(f"{source}: holdout {symbol}'s evidence row {match.group(1)}-{match.group(2)} is not its "
                         f"registered range 0x{start:08X}-0x{end:08X}")
    texts = [text for text in evidence.get((start, end), []) if text.startswith(HOLDOUT_PREFIX)]
    if not texts:
        raise ValueError(f"{source}: holdout {symbol} has no source-form row 0x{start:08X}-0x{end:08X} in "
                         f"evidence.tsv whose evidence starts with {HOLDOUT_PREFIX} (record the forms tried "
                         "and the cause)")
    if len(texts) != 1:
        raise ValueError(f"{source}: holdout {symbol} has more than one {HOLDOUT_PREFIX} row at "
                         f"0x{start:08X}-0x{end:08X}")
    if not texts[0][len(HOLDOUT_PREFIX):].strip():
        raise ValueError(f"{source}: holdout {symbol}'s {HOLDOUT_PREFIX} row records nothing")


def holdout_reference(start):
    """The undefined symbol a derived object's references to the holdout at `start` name."""
    return f"__holdout_{start:08X}"


def holdout_run(start):
    """The derived object's section, and its global marker, for the code run at `start`."""
    return f".text.holdout_run_{start:08X}", f"__holdout_run_{start:08X}"


def holdout_functions(unit, placed, comparisons, evidence, by_name):
    """Validate a unit's holdouts; return [{"symbol", "start", "end", "evidence"}] in address order.

    `holdouts` is {"functions": [{"function": symbol or 0xADDRESS, "evidence": locator}],
    "evidence": locator}. Each entry names one function that comparisons.json registers for the
    same source; its registered extent is the target range that keeps the original bytes, and its
    locator names the HOLDOUT: row of evidence.tsv for that range (holdout_record). Any unit may
    declare holdouts (owner ruling of 2026-11-20). The unit's code entries are the linked runs
    between them: runs and holdouts tile one contiguous code range, with a holdout between any
    two runs. Each run is given the derived object's section that links it (`input`). build()
    checks that none of the holdouts is exact. An item may add its constant `pool` at the end of
    a data section (holdout_pool), which keeps the original bytes too. Read-only data may follow the code (`follows`
    .text), linked whole after the last run, when the code ends with that run.

    The unit may also list, as `link_roots: {"discarded": [...], "evidence": locator}`, functions
    SN's linker discarded (the existing discarded-function practice): compiled, their code is
    dropped like a holdout's, but they have no target range and are never measured. Each must not
    be a function comparisons.json registers or a neutral label; holdout_object checks that each is
    one compiled function that nothing kept references, and plan() that no other unit references
    a global one (an out-of-line inline function that -fno-weak emits as a global, such as an
    implicit constructor nothing calls)."""
    source, spec = unit["source"], unit["holdouts"]
    if not isinstance(spec, dict) or set(spec) != {"functions", "evidence"} \
            or not isinstance(spec["evidence"], str) or not spec["evidence"].strip() \
            or not isinstance(spec["functions"], list) or not spec["functions"]:
        raise ValueError(f"{source}: holdouts need a non-empty functions list and evidence")
    roots = unit.get("link_roots")
    # The derived object's run markers are its retention roots, so a holdouts unit's link_roots
    # name no symbols: only the discarded functions holdout_object drops.
    if roots is not None and (not isinstance(roots, dict) or set(roots) != {"discarded", "evidence"}
                              or not isinstance(roots["evidence"], str) or not roots["evidence"].strip()
                              or not link_root_names(roots["discarded"])):
        raise ValueError(f"{source}: a holdouts unit's link_roots are a non-empty list of distinct discarded "
                         "functions and evidence, without symbols")
    # kept_locals and folded may go with holdouts (each use needs its own owner approval). A folded
    # name is a local duplicate with no code of its own in the target, so it is never a holdout or
    # a discarded function; holdout_object drops a folded function's body (fold_object has already
    # redirected its references) and the folded object's bytes stay in their whole data section.
    folded = set(unit.get("folded", {}).get("symbols", {})) if isinstance(unit.get("folded"), dict) else set()
    rows = [row for entry in comparisons.get("units", []) if entry.get("source") == source
            for row in entry.get("functions", [])]
    if folded & ({row["symbol"] for row in rows} | set((roots or {}).get("discarded", ()))):
        raise ValueError(f"{source}: a folded symbol cannot be a registered function or a discarded function")
    result = []
    for entry in spec["functions"]:
        if not isinstance(entry, dict) or not {"function", "evidence"} <= set(entry) <= {"function", "evidence", "pool"}:
            raise ValueError(f"{source}: a holdout is {{\"function\": symbol or 0xXXXXXXXX start, \"evidence\": "
                             f"'evidence.tsv source-form 0xSTART-0xEND'}} and optionally its \"pool\", not {entry!r}")
        item = entry["function"]
        if not isinstance(item, str) or not item:
            raise ValueError(f"{source}: a holdout is a function symbol or its 0xXXXXXXXX start")
        if re.fullmatch(r"0x[0-9A-Fa-f]{8}", item):
            found = [row for row in rows if address(row["start"]) == address(item)]
        else:
            found = [row for row in rows if row["symbol"] == item]
        if len(found) != 1:
            raise ValueError(f"{source}: holdout {item} is not one function comparisons.json registers for this file")
        symbol, start, end = found[0]["symbol"], address(found[0]["start"]), address(found[0]["end"])
        holdout_record(source, symbol, start, end, entry["evidence"], evidence)
        row = {"symbol": symbol, "start": start, "end": end, "evidence": entry["evidence"]}
        if "pool" in entry:
            row["pool"] = holdout_pool(source, symbol, entry["pool"], placed, by_name)
        result.append(row)
    if len({row["symbol"] for row in result}) != len(result):
        raise ValueError(f"{source}: duplicate holdout")
    if len({row["pool"]["section"] for row in result if "pool" in row}) != sum("pool" in row for row in result):
        raise ValueError(f"{source}: two holdouts keep a pool at the end of the same data section")
    for name in (roots or {}).get("discarded", []):
        # A discarded function has no target code: it is neither a holdout nor any registered function.
        if name in {row["symbol"] for row in rows} or NEUTRAL.fullmatch(name):
            raise ValueError(f"{source}: discarded function {name} has a target range; a discarded function is "
                             "not a holdout or a registered function")
    result.sort(key=lambda row: row["start"])
    code = sorted((entry for entry in placed if entry["kind"] == "code" and entry["follows"] is None),
                  key=lambda entry: entry["start"])
    if not code or len({entry["section"] for entry in code}) != 1 \
            or len({entry["placement"] for entry in code}) != 1:
        raise ValueError(f"{source}: holdouts need one code section linked in runs of one placement")
    if code[0]["section"] != ".text":
        raise ValueError(f"{source}: holdouts link code runs of section .text, not {code[0]['section']}")
    target = by_name[code[0]["placement"]]
    pieces = sorted([(entry["start"], entry["end"], "run") for entry in code]
                    + [(row["start"], row["end"], row["symbol"]) for row in result])
    for left, right in zip(pieces, pieces[1:]):
        if right[0] != left[1]:
            raise ValueError(f"{source}: code runs and holdouts must tile one range; 0x{left[1]:08X} is "
                             f"followed by 0x{right[0]:08X}")
        if left[2] == right[2] == "run":
            raise ValueError(f"{source}: two code runs meet at 0x{right[0]:08X} without a holdout between them")
    if not target["start"] <= pieces[0][0] < pieces[-1][1] <= target["end"]:
        raise ValueError(f"{source}: holdouts lie outside {code[0]['placement']}")
    # Read-only data configured to follow the code (follows) is linked whole, from the derived
    # object's unchanged data section, after the last run (followed_code); plan() checks its
    # alignment and the zero padding as for any unit. The code must end with that run: a trailing
    # holdout would lie between the run and the data.
    for entry in placed:
        if entry["follows"] is not None and (entry["follows"] != ".text" or pieces[-1][2] != "run"):
            raise ValueError(f"{source}: {entry['section']} follows the code, so it must follow .text and the "
                             "unit's code must end with a linked run, not a holdout")
    for entry in code:
        entry["input"] = holdout_run(entry["start"])[0]
    return result


def holdout_pool(source, symbol, spec, placed, by_name):
    """Validate a holdout's `pool`: {"section", "start", "end"}; return it with its compiled offset.

    GCC 2.95 emits a function's address-constant pool words (lwz from a `.LC` word) into the
    file's .rodata right after the data it has emitted so far, so a function compiled last
    leaves its pool at the end of the section. When a holdout's pool differs from the target's
    (other words, or another count), the holdout's code is not the only part of the file that
    cannot link: the whole section would not compile byte-exact. A pool lets the unit's
    configured range of that data section end where the pool starts and keep the target's pool
    words (`start`-`end`, directly after that range in the same placement) as original bytes,
    like the holdout's code. holdout_object cuts the compiled section at the same offset and
    checks that only the holdout's own code reaches the cut tail."""
    if not isinstance(spec, dict) or set(spec) != {"section", "start", "end"} or not isinstance(spec["section"], str):
        raise ValueError(f"{source}: holdout {symbol}'s pool is {{\"section\", \"start\", \"end\"}}")
    start, end = address(spec["start"]), address(spec["end"])
    entry = next((entry for entry in placed if entry["section"] == spec["section"]), None)
    if entry is None or entry["kind"] != "data" or entry["follows"] is not None or start != entry["end"] \
            or not start < end <= by_name[entry["placement"]]["end"]:
        raise ValueError(f"{source}: holdout {symbol}'s pool must start where the unit's configured "
                         f"{spec['section']} range ends, inside the same initialized-data placement")
    return {"section": spec["section"], "start": start, "end": end, "offset": entry["end"] - entry["start"]}


def holdout_object(native, unit, output):
    """Write the derived link object of a unit with holdouts; return what it dropped and kept.

    `native` was compiled with -ffunction-sections: each code section holds exactly one function.
    In compiled order, the functions fill the unit's code runs and holdout ranges: a holdout's
    section stands for its registered target range whatever its compiled size, and every other
    function follows the previous one at its section alignment. The derived object
    - merges the function sections of each run, in order, into one section `.text.holdout_run_<start>`
      (zero padding where a function's alignment needs it), with a global marker
      `__holdout_run_<start>` so the linker's retention keeps it; symbols and relocations in it
      move by the function's offset in the run;
    - drops each holdout's code section, its relocations and the symbols defined in it;
    - redirects every relocation that reaches a holdout (through its function, a label in it or
      its section symbol) to a new undefined global `__holdout_<start>`, with the offset into the
      function added to the addend; plan() resolves it to the holdout's target start, inside the
      original bytes there. A global holdout name is reported in `globals`, so other units'
      references to it resolve to the same address;
    - drops each listed discarded function's code section, its relocations and the symbols defined
      in it, without an address: the compiled order skips it. Each must be one compiled function
      (a global one is reported in `discarded_globals`, for plan() to check that no other unit
      references it), and a relocation that reaches it from any kept section or a holdout (whose
      code the target has) fails, as the target's linker could not have discarded it then. An
      undefined symbol that only discarded functions reference is dropped too, so plan() need
      not resolve it; one that anything else references stays;
    - drops each folded function (unit["folds"], from fold_object, which ran on `native` first
      and redirected every other reference to it to `__folded_<name>`) the same way: it has no
      code of its own in the target. A folded object stays in its whole data section;
    Data sections and their relocations are unchanged apart from those redirections. The native
    object stays the receipt."""
    source = unit["source"]
    data = bytes(native)
    sections, symbols = read_elf(data)
    tables = [section for section in sections if section["type"] == SHT_SYMTAB]
    if len(tables) != 1:
        raise ValueError(f"{source}: holdouts require exactly one symbol table")
    symtab = tables[0]
    strtab = sections[symtab["link"]]
    for section in sections:
        if section["type"] == 9 and sections[section["info"]]["flags"] & SHF_ALLOC:
            raise ValueError(f"{source}: holdouts require explicit-addend relocations")
    code = [section for section in sections if section["flags"] & SHF_ALLOC and section["flags"] & SHF_EXECINSTR
            and section["size"]]
    owner = {}
    for section in code:
        functions = [symbol for symbol in symbols if symbol["type"] == STT_FUNC and symbol["shndx"] == section["index"]]
        if section["type"] != SHT_PROGBITS or len(functions) != 1 or functions[0]["value"] \
                or functions[0]["size"] != section["size"]:
            raise ValueError(f"{source}: code section {section['name']} is not exactly one function; holdouts "
                             f"need {FUNCTION_SECTIONS}")
        owner[section["index"]] = functions[0]
    names = [symbol["name"] for symbol in owner.values()]
    held = {row["symbol"]: row for row in unit["holdouts"]}
    for name in held:
        if names.count(name) != 1:
            raise ValueError(f"{source}: holdout {name} is not one compiled function of the unit")
    discarded = set((unit.get("link_roots") or {}).get("discarded", ()))
    for name in discarded:
        if names.count(name) != 1 or name in held:
            raise ValueError(f"{source}: discarded function {name} is not one compiled function of the unit")
    # A folded function (fold_object ran first and redirected every reference to it) has no code
    # of its own in the target either: its body is dropped like a discarded function's.
    folded = {name for name, (symbol, _) in (unit.get("folds") or {}).items() if symbol["type"] == STT_FUNC}
    for name in folded:
        if names.count(name) != 1 or name in held or name in discarded:
            raise ValueError(f"{source}: folded function {name} is not one compiled function of the unit")
    discarded |= folded
    # A holdout's pool (holdout_pool): its data section is cut where the configured range ends;
    # the tail is the holdout's constant pool, which only that holdout's code may reach.
    cut = {}
    for row in held.values():
        if "pool" not in row:
            continue
        pool = row["pool"]
        found = [section for section in sections if section["name"] == pool["section"]
                 and section["flags"] & SHF_ALLOC and not section["flags"] & SHF_EXECINSTR
                 and section["type"] == SHT_PROGBITS]
        if len(found) != 1 or found[0]["size"] <= pool["offset"]:
            raise ValueError(f"{source}: holdout {row['symbol']}'s pool: {pool['section']} does not compile "
                             f"past offset {pool['offset']:#x}")
        cut[found[0]["index"]] = (pool["offset"], row)
    runs = sorted((entry for entry in unit["sections"] if entry.get("input")), key=lambda entry: entry["start"])
    starts = [entry["start"] for entry in runs] + [row["start"] for row in held.values()]
    cursor, end = min(starts), max([entry["end"] for entry in runs] + [row["end"] for row in held.values()])
    members = {entry["start"]: [] for entry in runs}
    dropped, place, linked, gone = [], {}, [], {}
    for section in code:
        function = owner[section["index"]]
        if function["name"] in discarded:
            place[section["index"]] = ("discarded", function["name"])
            if function["name"] not in folded:
                gone[function["name"]] = section["size"]
            continue
        if function["name"] in held:
            row = held[function["name"]]
            if cursor != row["start"]:
                raise ValueError(f"{source}: holdout {row['symbol']} 0x{row['start']:08X} is not where the "
                                 f"compiled order reaches (0x{cursor:08X})")
            place[section["index"]] = ("holdout", row["start"])
            dropped.append(dict(row, compiled=section["size"]))
            cursor = row["end"]
            continue
        run = next((entry for entry in runs if entry["start"] <= cursor < entry["end"]), None)
        at = -(-cursor // max(section["align"], 1)) * max(section["align"], 1)
        if run is None or at + section["size"] > run["end"]:
            raise ValueError(f"{source}: compiled function {function['name']} at 0x{at:08X} does not fit a "
                             "configured code run")
        members[run["start"]].append(section)
        linked.append((function["name"], at))
        place[section["index"]] = ("run", run["start"], at - run["start"])
        cursor = at + section["size"]
    if cursor != end or len(dropped) != len(held):
        raise ValueError(f"{source}: the compiled functions end at 0x{cursor:08X}, not at the configured "
                         f"end 0x{end:08X} of the code runs and holdouts")
    # Only the pool's own holdout may reach a cut tail, through the section symbol plus addend or a
    # label in the tail (the tail's own words may name each other). No object may straddle the cut,
    # and no global symbol may lie in the tail.
    for index, (offset, row) in cut.items():
        for symbol in symbols:
            if symbol["shndx"] == index and symbol["type"] != STT_SECTION and (
                    symbol["value"] < offset < symbol["value"] + symbol["size"]
                    or (symbol["value"] >= offset and symbol["bind"] != STB_LOCAL)):
                raise ValueError(f"{source}: {symbol['name']} lies in or across holdout {row['symbol']}'s pool")
    for section in sections:
        if section["type"] != 4 or not cut:
            continue
        kind = place.get(section["info"], ("",))
        for at in range(section["offset"], section["offset"] + section["size"], 12):
            site, info, addend = struct.unpack_from(">IIi", data, at)
            symbol = symbols[(info >> 8) - 1] if info >> 8 else None
            if symbol is None or symbol["shndx"] not in cut:
                continue
            offset, row = cut[symbol["shndx"]]
            if symbol["value"] + addend < offset or (kind[0] == "holdout" and kind[1] == row["start"]) \
                    or (section["info"] in cut and site >= cut[section["info"]][0]):
                continue
            raise ValueError(f"{source}: {sections[section['info']]['name']} reaches holdout {row['symbol']}'s "
                             f"pool ({symbol['name'] or 'section'} + {addend:#x})")
    # New section table: unchanged sections keep their order; each run's merged section takes the
    # place of its first function; relocation sections follow the section table's other entries.
    new_sections, index_map, run_index = [None], {}, {}
    removed = {".symtab", ".strtab", ".shstrtab"}
    for section in sections[1:]:
        if section["index"] in place:
            kind = place[section["index"]]
            if kind[0] == "run" and kind[1] not in run_index:
                group = members[kind[1]]
                run = next(entry for entry in runs if entry["start"] == kind[1])
                body = bytearray()
                for member in group:
                    offset = place[member["index"]][2]
                    body += bytes(offset - len(body)) + member["data"]
                if len(body) != run["end"] - run["start"]:
                    raise ValueError(f"{source}: code run 0x{run['start']:08X} compiles to {len(body):#x} bytes, "
                                     f"not {run['end'] - run['start']:#x}")
                run_index[kind[1]] = len(new_sections)
                new_sections.append({"name": run["input"], "type": SHT_PROGBITS, "flags": group[0]["flags"],
                                     "data": bytes(body), "size": len(body), "link": 0, "info": 0,
                                     "align": max(max(member["align"], 1) for member in group), "entsize": 0})
            continue
        if section["type"] in (SHT_SYMTAB, 4) or section is strtab or section["index"] == shstrndx(data):
            continue
        if section["name"] in removed:
            continue
        index_map[section["index"]] = len(new_sections)
        content = None if section["type"] == SHT_NOBITS else data[section["offset"]:section["offset"] + section["size"]]
        if section["index"] in cut:
            content = content[:cut[section["index"]][0]]
            new_sections.append(dict(section, data=content, size=len(content)))
            continue
        new_sections.append(dict(section, data=content))
    for start, index in run_index.items():
        for member in members[start]:
            index_map[member["index"]] = index
    # An undefined symbol that only discarded functions' relocations name goes with them: their
    # code and relocations are dropped, so nothing needs it resolved. One that any other section's
    # relocation names (a run's, a holdout's, whose code the target has, or a data section's) stays.
    needed, unneeded = set(), set()
    for section in sections:
        if section["type"] != 4:
            continue
        discarding = place.get(section["info"], ("",))[0] == "discarded"
        for at in range(section["offset"], section["offset"] + section["size"], 12):
            (unneeded if discarding else needed).add(struct.unpack_from(">IIi", data, at)[1] >> 8)
    unneeded = {index for index in unneeded - needed
                if index and symbols[index - 1]["shndx"] == SHN_UNDEF and symbols[index - 1]["name"]}
    # Symbols: same order; run section symbols replace their members' section symbols, symbols
    # in a holdout's or discarded function's section go, as do undefined symbols only discarded
    # functions need, and the holdout references and run markers are appended.
    entries, mapping, run_symbol, first_global = [], {}, {}, None
    symtab_bytes = data[symtab["offset"]:symtab["offset"] + symtab["size"]]
    for index, symbol in enumerate(symbols, 1):
        if index == symtab["info"]:
            first_global = len(entries) + 1
        if index in unneeded:
            continue
        raw = symtab_bytes[index * 16:index * 16 + 16]
        name_offset, value, size, info, other, shndx = struct.unpack(">IIIBBH", raw)
        kind = place.get(shndx)
        if kind and kind[0] in ("holdout", "discarded"):
            mapping[index] = (kind[0], kind[1], value)
            continue
        if kind:
            start, offset = kind[1], kind[2]
            if symbol["type"] == STT_SECTION:
                if start not in run_symbol:
                    run_symbol[start] = len(entries) + 1
                    entries.append(struct.pack(">IIIBBH", 0, 0, 0, STB_LOCAL << 4 | STT_SECTION, 0,
                                               run_index[start]))
                mapping[index] = ("symbol", run_symbol[start], offset)
                continue
            value, shndx = value + offset, run_index[start]
            if info == STB_LOCAL << 4 | STT_FUNC:
                # strip-unused drops an unreferenced local function even inside a kept section, and a
                # file-static function whose only callers are holdouts has lost its references; as an
                # untyped label it stays with its run, as the target's linker kept it.
                info = STB_LOCAL << 4
        elif shndx in cut and symbol["type"] != STT_SECTION and value >= cut[shndx][0]:
            # A pool label goes with the cut tail; only the holdout, whose relocations go too, names it.
            mapping[index] = ("pool", cut[shndx][1]["symbol"], value)
            continue
        elif 0 < shndx < 0xFF00:
            if shndx not in index_map:
                raise ValueError(f"{source}: symbol {symbol['name']} is defined in a section holdouts cannot keep")
            shndx = index_map[shndx]
        mapping[index] = ("symbol", len(entries) + 1, 0)
        entries.append(struct.pack(">IIIBBH", name_offset, value, size, info, other, shndx))
    if first_global is None:
        first_global = len(entries) + 1
    strings = bytearray(data[strtab["offset"]:strtab["offset"] + strtab["size"]])
    references = {}
    for row in sorted(held.values(), key=lambda row: row["start"]):
        references[row["start"]] = len(entries) + 1
        entries.append(struct.pack(">IIIBBH", len(strings), 0, 0, STB_GLOBAL << 4, 0, SHN_UNDEF))
        strings += holdout_reference(row["start"]).encode("ascii") + b"\0"
    for start, index in sorted(run_index.items()):
        # The marker spans its run, as an original piece's marker does: strip-unused then keeps the
        # whole run, including file-static functions that only a holdout calls.
        entries.append(struct.pack(">IIIBBH", len(strings), 0, new_sections[index]["size"], STB_GLOBAL << 4, 0,
                                   index))
        strings += holdout_run(start)[1].encode("ascii") + b"\0"
    # Relocations: a run's members' records merge into one section, moved by each member's offset.
    relocations = {}
    for section in sections:
        if section["type"] != 4:
            continue
        target = place.get(section["info"])
        if target and target[0] == "discarded":
            continue
        if target and target[0] == "holdout":
            # A holdout's code is in the target, so it cannot reach a discarded function either.
            for at in range(section["offset"], section["offset"] + section["size"], 12):
                index = struct.unpack_from(">IIi", data, at)[1] >> 8
                if index and mapping.get(index, ("",))[0] == "discarded":
                    raise ValueError(f"{source}: discarded function {mapping[index][1]} is referenced from "
                                     f"{sections[section['info']]['name']}")
            continue
        key, base = (("run", target[1]), target[2]) if target else (("section", section["info"]), 0)
        records = relocations.setdefault(key, bytearray())
        for at in range(section["offset"], section["offset"] + section["size"], 12):
            site, info, addend = struct.unpack_from(">IIi", data, at)
            if section["info"] in cut and site >= cut[section["info"]][0]:
                continue  # a pool word's own relocation goes with the cut tail
            index = info >> 8
            if index:
                if index not in mapping:
                    raise ValueError(f"{source}: relocation names an unknown symbol")
                kind, new, delta = mapping[index]
                if kind == "pool":
                    raise ValueError(f"{source}: {sections[section['info']]['name']} names a label of holdout "
                                     f"{new}'s pool")
                if kind == "discarded":
                    raise ValueError(f"{source}: discarded function {new} is referenced from "
                                     f"{sections[section['info']]['name']}")
                if kind == "holdout":
                    new, delta = references[new], delta
                index, addend = new, addend + delta
            records += struct.pack(">IIi", site + base, index << 8 | info & 255, addend)
    symtab_index = len(new_sections) + sum(1 for records in relocations.values() if records)
    for (kind, value), records in relocations.items():
        if not records:
            continue
        info = run_index[value] if kind == "run" else index_map.get(value)
        if info is None:
            raise ValueError(f"{source}: relocations for a section holdouts cannot keep")
        new_sections.append({"name": ".rela" + new_sections[info]["name"], "type": 4, "flags": 0,
                             "data": bytes(records), "size": len(records), "link": symtab_index, "info": info,
                             "align": 4, "entsize": 12})
    new_sections.append({"name": ".symtab", "type": SHT_SYMTAB, "flags": 0, "data": bytes(16) + b"".join(entries),
                         "size": 16 * (len(entries) + 1), "link": symtab_index + 1, "info": first_global,
                         "align": 4, "entsize": 16})
    new_sections.append({"name": ".strtab", "type": SHT_STRTAB, "flags": 0, "data": bytes(strings),
                         "size": len(strings), "link": 0, "info": 0, "align": 1, "entsize": 0})
    write_elf(data, new_sections, output)
    pools = {"pools": [{"symbol": row["symbol"], "section": row["pool"]["section"], "start": row["pool"]["start"],
                        "end": row["pool"]["end"], "compiled": sections[index]["size"] - offset}
                       for index, (offset, row) in sorted(cut.items())]} if cut else {}
    return {**pools, "dropped": dropped, "discarded": gone,
            "discarded_globals": sorted(owner[index]["name"] for index, kind in place.items()
                                        if kind[0] == "discarded" and owner[index]["bind"] != STB_LOCAL),
            "folded": sorted(folded),
            "globals": {owner[index]["name"]: kind[1] for index, kind in place.items()
                        if kind[0] == "holdout" and owner[index]["bind"] == STB_GLOBAL},
            "linked": dict(linked)}


def shstrndx(data):
    return struct.unpack_from(">H", data, 50)[0]


def write_elf(original, sections, output):
    """Write a relocatable ELF with the ELF header of `original` and the given sections (index 0 is
    the null section); a section-name string table is appended."""
    names = bytearray(b"\0")
    offsets = []
    for section in sections[1:]:
        offsets.append(len(names))
        names += section["name"].encode("ascii") + b"\0"
    shstr_name = len(names)
    names += b".shstrtab\0"
    body = bytearray(original[:52])
    headers = [(0,) * 10]
    for name, section in zip(offsets, sections[1:]):
        body += bytes(-len(body) % max(4, min(section["align"] or 1, 16)))
        offset = len(body)
        if section["type"] != SHT_NOBITS:
            body += section["data"]
        headers.append((name, section["type"], section["flags"], 0, offset, section["size"], section["link"],
                        section["info"], section["align"], section["entsize"]))
    body += bytes(-len(body) % 4)
    headers.append((shstr_name, SHT_STRTAB, 0, 0, len(body), len(names), 0, 0, 1, 0))
    body += names + bytes(-len(names) % 4)
    struct.pack_into(">I", body, 32, len(body))
    struct.pack_into(">HHH", body, 46, 40, len(headers), len(headers) - 1)
    for header in headers:
        body += struct.pack(">IIIIIIIIII", *header)
    Path(output).write_bytes(bytes(body))


def evidence_rows(root, kind):
    """Bounded rows of one kind in the target's evidence table, as (start, end, subject, edges)."""
    path = Path(root) / "config/GN7E69-rev0/evidence.tsv"
    if not path.exists():
        return []
    with path.open() as file:
        return [(int(row["start"], 16), int(row["end"], 16), row["subject"],
                 (row["start_boundary"], row["end_boundary"]))
                for row in csv.DictReader(file, delimiter="\t")
                if row["kind"] == kind and row["start"] != "-" and row["end"] != "-"]


def function_extents(root):
    """Bounded function extents recorded in the target's evidence table."""
    return [(start, end, subject) for start, end, subject, _ in evidence_rows(root, "function")]


def data_extents(root):
    """Data extents whose both edges the evidence table records as exact."""
    return {(start, end) for start, end, _, edges in evidence_rows(root, "data") if edges == ("exact", "exact")}


def check_data_in_code(spans, functions, data=None):
    """Reject data placed in a code section that is not an exact evidence data block, or that
    overlaps any known function extent.

    `spans` are (start, end, owner) data ranges, `functions` are (start, end, name) extents and
    `data`, when given, the (start, end) extents of exact evidence `data` rows. Data after code
    may only claim a recorded constant block that no function analysis or evidence treats as code."""
    for start, end, owner in spans:
        if data is not None and (start, end) not in data:
            raise ValueError(f"{owner}: data 0x{start:08X}-0x{end:08X} placed after code does not equal "
                             "an evidence data row with exact edges")
        for left, right, name in functions:
            if left < end and start < right:
                raise ValueError(f"{owner}: data 0x{start:08X}-0x{end:08X} placed after code overlaps "
                                 f"function {name} 0x{left:08X}-0x{right:08X}")


def source_root(root):
    """Validate a library-level source root; return (directory, file prefix, build depth).

    Units under `directory` are compiled as `file_prefix/<path below directory>` from a
    staging directory `depth` levels below a `<name>` link to the repository directory,
    so __FILE__ carries the original build's relative spelling."""
    if not isinstance(root, dict) or set(root) != {"directory", "file_prefix", "evidence"} \
            or not isinstance(root["evidence"], str) or not root["evidence"].strip():
        raise ValueError("source_root needs exactly directory, file_prefix and evidence")
    repository_path(root["directory"])
    prefix = root["file_prefix"]
    parts = prefix.split("/") if isinstance(prefix, str) else []
    depth = len(parts) - 1
    if depth < 1 or any(part != ".." for part in parts[:-1]) \
            or not re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.+-]*", parts[-1]):
        raise ValueError("source_root file_prefix must be '../' repeated, then one directory name")
    return Path(root["directory"]), prefix, depth


def repository_path(text):
    if not isinstance(text, str) or not SAFE_PATH.fullmatch(text) or Path(text).is_absolute() \
            or ".." in Path(text).parts:
        raise ValueError(f"Expected a relative repository path: {text!r}")
    return ROOT / text


# Placement plan ---------------------------------------------------------------------------

def plan(sections, units, objects, externals, known=()):
    """Resolve placements and symbols. `objects` maps unit source to (sections, symbols)."""
    defined = {}
    weak_statics = {}
    for unit in units:
        elf_sections, symbols = objects[unit["source"]]
        # A unit with holdouts links each code run from its own section of the derived object.
        mapped = {entry.get("input", entry["section"]): entry for entry in unit["sections"]}
        # A section whose file statics the storage map places (common_object) has no range of its own.
        for name, compiled in (unit.get("statics") or {}).items():
            if compiled in mapped:
                raise ValueError(f"{unit['source']}: {compiled} is placed by the storage map (file static "
                                 f"{name}) and cannot also have a configured range")
        for section in elf_sections:
            if not section["flags"] & SHF_ALLOC or (not section["size"] and section["name"] not in mapped):
                continue
            entry = mapped.get(section["name"])
            if entry is None:
                raise ValueError(f"{unit['source']}: compiled section {section['name']} "
                                 f"({section['size']} bytes) has no configured range")
            entry["index"] = section["index"]
            entry["compiled"] = section["size"]
            entry["align"] = max(section["align"], 1)
            expected = {"code": SHT_PROGBITS, "data": SHT_PROGBITS, "bss": SHT_NOBITS}[entry["kind"]]
            executable = bool(section["flags"] & SHF_EXECINSTR)
            entry["executable"] = executable
            # Only read-only initialized data configured to follow the unit's own code may sit
            # inside a code section; everything else keeps the section-kind rule.
            read_only_after_code = entry["kind"] == "code" and entry.get("follows") is not None \
                and not executable and not section["flags"] & SHF_WRITE
            # A unit's own uninitialized .bss may sit inside an initialized-data section, as the
            # original link placed some objects' .bss between their neighbours' .data (r18bs: SN's
            # FSasync.o and sndvd.o). The linker allocates it there as zero bytes, so the target
            # range must hold only zeros; the complete executable is verified as for any range.
            bss_in_data = entry["kind"] == "data" and section["type"] == SHT_NOBITS \
                and (section["name"] == ".bss" or section["name"].startswith(".bss.")) \
                and not executable and bool(section["flags"] & SHF_WRITE) and entry.get("follows") is None
            if (section["type"] != expected and not bss_in_data) or (executable != (entry["kind"] == "code")
                                                                      and not read_only_after_code) \
                    or (entry.get("follows") is not None and not read_only_after_code):
                raise ValueError(f"{unit['source']}: {section['name']} cannot be placed in "
                                 f"{entry['kind']} section {entry['placement']}")
            if bss_in_data:
                holder = next(s for s in sections if s["name"] == entry["placement"])
                if any(holder["contents"][entry["start"] - holder["start"]:entry["end"] - holder["start"]]):
                    raise ValueError(f"{unit['source']}: {section['name']} placed in {entry['placement']} needs "
                                     f"zero target bytes at 0x{entry['start']:08X}-0x{entry['end']:08X}")
                entry["uninitialized"] = True
            if section["size"] != entry["end"] - entry["start"]:
                raise ValueError(f"{unit['source']}: compiled {section['name']} is {section['size']:#x} "
                                 f"bytes; configured range 0x{entry['start']:08X}-0x{entry['end']:08X} "
                                 f"is {entry['end'] - entry['start']:#x} bytes")
            if entry["start"] % entry["align"]:
                raise ValueError(f"{unit['source']}: {section['name']} alignment {entry['align']} "
                                 f"does not fit 0x{entry['start']:08X}")
        for entry in unit["sections"]:
            if "index" not in entry:
                raise ValueError(f"{unit['source']}: configured section {entry['section']} was not produced")
        check_asset_symbols(unit, symbols)
        for entry in unit["sections"]:
            if entry.get("follows") is None:
                continue
            code = followed_code(unit["sections"], entry)
            if not code["executable"]:
                raise ValueError(f"{unit['source']}: {entry['section']} must follow the unit's own code")
            # The data starts at the first boundary of its own alignment after the code; the
            # linker supplies that padding, which the target must hold as zero bytes.
            aligned = -(-code["end"] // entry["align"]) * entry["align"]
            if entry["start"] != aligned:
                raise ValueError(f"{unit['source']}: {entry['section']} must start at 0x{aligned:08X}, its "
                                 f"{entry['align']}-byte alignment after {code['section']} ends at "
                                 f"0x{code['end']:08X}")
            section = next(s for s in sections if s["name"] == entry["placement"])
            padding = section["contents"][code["end"] - section["start"]:entry["start"] - section["start"]]
            if any(padding):
                raise ValueError(f"{unit['source']}: target padding 0x{code['end']:08X}-0x{entry['start']:08X} "
                                 f"before {entry['section']} is not zero")
        by_index = {entry["index"]: entry for entry in unit["sections"]}
        # Mapped COMMON symbols are undefined references in the link object (common_object), and
        # the unit defines them at their storage addresses; a mapped file static's references name
        # `__storage_<start>` instead, which stays private to the unit. A file static lies in a
        # target section of its compiled section's uninitialized kind and name (.sbss in .sbss).
        for name, (start, end) in (unit.get("storage") or {}).items():
            compiled = (unit.get("statics") or {}).get(name)
            if compiled is not None:
                holder = next((s for s in sections if s["start"] <= start < end <= s["end"]), None)
                if holder is None or holder["kind"] != "bss" or holder["name"] != compiled:
                    where = holder["name"] if holder else "outside every target section"
                    raise ValueError(f"{unit['source']}: file static {name} of {compiled} must lie in the "
                                     f"uninitialized target section {compiled}, not {where}")
                name = storage_reference(start)
            if name in defined or name in externals:
                raise ValueError(f"{unit['source']}: symbol {name} is already defined elsewhere")
            defined[name] = (start, unit["source"])
        for symbol in symbols:
            if symbol["shndx"] == SHN_COMMON:
                raise ValueError(f"{unit['source']}: common symbol {symbol['name']} has no placement")
            if symbol["bind"] == STB_LOCAL or symbol["shndx"] == SHN_UNDEF:
                continue
            if symbol["shndx"] not in by_index:
                raise ValueError(f"{unit['source']}: {symbol['name']} is defined outside a placed section")
            final = by_index[symbol["shndx"]]["start"] + symbol["value"]
            name = symbol["name"]
            # A weak inline static: every including object keeps its own copy in its own data
            # section, and the linker resolves the name to one of them. The copies are collected
            # and checked below; each one's bytes are its unit's section bytes, which the complete
            # output verifies.
            if symbol["bind"] == STB_WEAK and WEAK_INLINE_STATIC.fullmatch(name) \
                    and by_index[symbol["shndx"]]["kind"] != "code":
                weak_statics.setdefault(name, []).append((final, unit["source"], symbol["size"]))
                continue
            if name in defined or name in externals or (name in LINKER_SYMBOLS and name != ENTRY_SYMBOL):
                raise ValueError(f"{unit['source']}: symbol {name} is already defined elsewhere")
            match = NEUTRAL.fullmatch(name)
            if match and int(match[1], 16) != final:
                raise ValueError(f"{unit['source']}: neutral label {name} would be placed at 0x{final:08X}")
            defined[name] = (final, unit["source"])
        for name, value in (unit.get("kept_locals") or {}).items():
            if defined.get(name) != (value, unit["source"]):
                raise ValueError(f"{unit['source']}: kept local {name} is not placed at 0x{value:08X}")
    # Weak inline statics take no checked address: no other definition, external or linker symbol
    # may share the name, every copy has one size, and no unit may reference the name without
    # defining it. A defining unit's own reference resolves wherever the linker puts the name, and
    # the complete-output comparison verifies the bytes that reference produces.
    for name, copies in weak_statics.items():
        if name in defined or name in externals or name in LINKER_SYMBOLS:
            raise ValueError(f"{copies[0][1]}: weak inline static {name} is also defined elsewhere")
        if len({size for _, _, size in copies}) != 1:
            raise ValueError(f"{copies[0][1]}: weak inline static {name} has copies of different sizes")
        for unit in units:
            if any(s["name"] == name and s["shndx"] == SHN_UNDEF for s in objects[unit["source"]][1]):
                raise ValueError(f"{unit['source']}: references weak inline static {name} it does not define")
    ranges = sorted((entry["start"], entry["end"], unit["source"], entry)
                    for unit in units for entry in unit["sections"])
    pieces = {section["name"]: [] for section in sections}
    # The linker's alignment padding before a unit's data range (padding_extents) is not an
    # original-bytes piece: the linker pads to the range's compiled alignment, as the original did.
    padding = padding_extents(sections, units, known)
    for section in sections:
        cursor = section["start"]
        for start, end, source, entry in ranges:
            if entry["placement"] != section["name"]:
                continue
            # Padding before data that follows its unit's code comes from that data's alignment, and
            # the original bytes before a credited padding gap end where the gap starts.
            stop = padding[(source, start)][0] if (source, start) in padding else start
            if stop > cursor and entry.get("follows") is None:
                pieces[section["name"]].append({"start": cursor, "end": stop, "symbols": []})
            pieces[section["name"]].append({"start": start, "end": end, "unit": source, "entry": entry})
            cursor = end
        if cursor < section["end"]:
            pieces[section["name"]].append({"start": cursor, "end": section["end"], "symbols": []})
    # A mapped COMMON symbol is defined at its storage address by the original-bytes piece that
    # holds it; the unit's COMMON then resolves to that definition, so the linker allocates nothing.
    for unit in units:
        for name, (start, end) in sorted((unit.get("storage") or {}).items(), key=lambda item: item[1]):
            owner = next((piece for section in sections for piece in pieces[section["name"]]
                         if "unit" not in piece and piece["start"] <= start < end <= piece["end"]), None)
            if owner is None:
                raise ValueError(f"{unit['source']}: storage {name} lies inside a source unit's range")
            if name in (unit.get("statics") or {}):
                name = storage_reference(start)
            owner["symbols"].append({"name": name, "value": start - owner["start"]})
    # A global holdout's name resolves to its target address for every unit, as its definition
    # in the original bytes there; references inside its own unit name `__holdout_<start>`.
    held = {}
    for unit in units:
        for name, value in ((unit.get("held") or {}).get("globals") or {}).items():
            if name in defined or name in held or (name in externals and externals[name] != value):
                raise ValueError(f"{unit['source']}: holdout {name} is already defined elsewhere")
            held[name] = value
    # A global function a holdouts unit discards has no target code, so the target's linker could
    # have dropped it only if no file referenced it: no other unit may reference it, and it is
    # neither an external (a target address) nor defined anywhere else.
    for unit in units:
        for name in (unit.get("held") or {}).get("discarded_globals") or ():
            if name in externals or name in defined or name in held:
                raise ValueError(f"{unit['source']}: discarded global function {name} has a definition "
                                 "or an address elsewhere")
            for other in units:
                if other is not unit and any(symbol["name"] == name and symbol["shndx"] == SHN_UNDEF
                                             for symbol in objects[other["source"]][1]):
                    raise ValueError(f"{unit['source']}: discarded global function {name} is referenced "
                                     f"by {other['source']}")
    resolved = {}
    for unit in units:
        folds = {folded_reference(name): value for name, value in (unit.get("folded") or {}).items()}
        folds.update({holdout_reference(row["start"]): row["start"] for row in unit.get("holdouts") or []})
        global_folds = unit.get("global_folds") or {}
        # A folded global duplicate resolves to the definition the original linker kept: another
        # linked unit's global definition, else a holdout's original bytes or an external, at the
        # configured address and nowhere else. Every configured fold is checked, whether or not a
        # retained reference to it survives.
        linked_folds = {name: global_fold_target(units, unit, name, value, defined, held, externals)
                        for name, value in global_folds.items()}
        for symbol in objects[unit["source"]][1]:
            name = symbol["name"]
            if symbol["shndx"] != SHN_UNDEF or symbol["bind"] == STB_LOCAL or not name:
                continue
            if name in global_folds:
                if linked_folds[name]:
                    continue
                value = global_folds[name]
            elif name in folds:
                value = folds[name]
                if kept_fold(units, unit, name, value, defined, externals):
                    # The copy folded into is another linked unit's kept local; that unit's
                    # object defines the folded reference (keep_object), so the link resolves it.
                    continue
                if name in defined or name in externals or resolved.get(name, value) != value:
                    raise ValueError(f"{unit['source']}: folded reference {name} is ambiguous")
            elif name in defined:
                continue
            elif name in LINKER_SYMBOLS and name != ENTRY_SYMBOL:
                # _SDA_BASE_ and _SDA2_BASE_ are defined by the link script (link_script).
                continue
            elif name in held:
                value = held[name]
            elif name in externals:
                value = externals[name]
            elif NEUTRAL.fullmatch(name):
                value = int(NEUTRAL.fullmatch(name)[1], 16)
            else:
                raise ValueError(f"{unit['source']}: unresolved symbol {name}")
            resolved[name] = value
    for name, value in sorted(resolved.items()):
        if linker_absolute(name, value, sections, externals):
            continue
        owner = None
        for section in sections:
            items = pieces[section["name"]]
            for index, piece in enumerate(items):
                inside = piece["start"] <= value < piece["end"] or (
                    index == len(items) - 1 and value == piece["end"])
                if inside:
                    owner = piece
                    break
            if owner:
                break
        if owner is None:
            if name in externals and outside_image(sections, value):
                # Configured linker-defined addresses before or past the loaded image (e.g. the SDK's
                # _stack_addr) are given to the linker as absolute symbols; see link_script.
                continue
            raise ValueError(f"External {name} at 0x{value:08X} is outside the executable sections")
        if "unit" in owner:
            raise ValueError(f"External {name} at 0x{value:08X} lies inside source unit {owner['unit']}; "
                             "reference that unit's symbol instead")
        owner["symbols"].append({"name": name, "value": value - owner["start"]})
    return pieces, defined, resolved


def global_fold_target(units, unit, name, value, defined, held, externals):
    """Check folded global `name` of `unit` against the definition it folds into; return True when
    that is another linked unit's global definition (the link resolves the name to it), False when
    it is a holdout's or an external's address (plan() resolves the name to `value`)."""
    owner = defined.get(name)
    if owner is not None:
        other = next((other for other in units if other["source"] == owner[1]), None)
        # A kept local's global copy (keep_object) is a file-local the original linker could not
        # have resolved another file's global duplicate to.
        if other is None or other is unit or owner[0] != value or name in held or name in externals \
                or name in (other.get("kept_locals") or {}):
            raise ValueError(f"{unit['source']}: folded global {name} does not resolve to 0x{value:08X}")
        return True
    # plan() has already refused a holdout whose external names another address.
    if held.get(name, externals.get(name)) != value:
        raise ValueError(f"{unit['source']}: folded global {name} does not resolve to 0x{value:08X}")
    return False


def kept_fold(units, unit, name, value, defined, externals):
    """Whether folded reference `name` of `unit` resolves to another unit's kept local at `value`."""
    owner = defined.get(name)
    if owner is None or owner[0] != value or owner[1] == unit["source"] or name in externals:
        return False
    other = next(other for other in units if other["source"] == owner[1])
    return (other.get("kept_locals") or {}).get(name[len(folded_reference("")):]) == value


def linker_bound(name, value, sections):
    """Whether `name` at `value` is an SN section bound: _f_<s> at the start of target section .<s>,
    _e_<s> after that start and at most at its end. A name of that form anywhere else is refused."""
    match = LINKER_BOUNDARY.fullmatch(name)
    if not match:
        return False
    section = next((s for s in sections if s["name"] == "." + match[2]), None)
    if section is None or not (value == section["start"] if match[1] == "f"
                               else section["start"] < value <= section["end"]):
        raise ValueError(f"External {name} at 0x{value:08X} is not a bound of a target section .{match[2]}")
    return True


def linker_absolute(name, value, sections, externals):
    """Whether external `name` is given to the linker as an absolute symbol (see link_script)."""
    if name not in externals:
        return False
    return linker_bound(name, value, sections) if LINKER_BOUNDARY.fullmatch(name) else outside_image(sections, value)


def check_entry(defined, target):
    """A unit that defines the entry symbol must place it at the target's entry address."""
    entry = defined.get(ENTRY_SYMBOL)
    if entry is not None and entry[0] != address(target["entry"]):
        raise ValueError(f"{entry[1]}: {ENTRY_SYMBOL} is placed at 0x{entry[0]:08X}, not at the entry {target['entry']}")
    return entry is not None


def outside_image(sections, value):
    """Whether an address lies before or after every target section (not in a gap between them)."""
    return value < min(s["start"] for s in sections) or value > max(s["end"] for s in sections)


def link_script(target, sections, pieces, absolute=None, entry_defined=False):
    lines = ["ENTRY(__start)", "SECTIONS {"] + ([] if entry_defined else [f"__start = {target['entry']};"]) + [
             f"_SDA_BASE_ = {target['sda_base']};", f"_SDA2_BASE_ = {target['sda2_base']};"]
    lines += [f"{name} = 0x{value:08X};" for name, value in sorted((absolute or {}).items())]
    for section in sections:
        inputs = " ".join(f"*{piece['object'].name}({piece['input']})" for piece in pieces[section["name"]])
        lines.append(f"{section['output']} 0x{section['start']:08X} : {{ {inputs} }}")
    return "\n".join(lines + ["}"]) + "\n"


def check_basenames(paths):
    names = [path.name for path in paths]
    for name in names:
        if not re.fullmatch(r"[A-Za-z0-9_.+-]+", name):
            raise ValueError(f"Object name {name} is not safe for linker patterns")
        if any(other != name and other.endswith(name) for other in names):
            raise ValueError(f"Object name {name} is ambiguous in linker patterns")


def stage(unit):
    """Create the build directory for a source-root unit; return it after checking the mapping."""
    directory, prefix, depth = source_root(unit["source_root"])
    staging = BUILD / "stage" / re.sub(r"[^A-Za-z0-9]+", "_", unit["profile"])
    link = staging / prefix.split("/")[-1]
    workdir = staging.joinpath(*[f"level{index}" for index in range(1, depth + 1)])
    if not link.is_symlink():
        staging.mkdir(parents=True, exist_ok=True)
        link.symlink_to(ROOT / directory, target_is_directory=True)
    workdir.mkdir(parents=True, exist_ok=True)
    if (workdir / unit["compile_path"]).resolve() != unit["path"].resolve():
        raise RuntimeError(f"Compile path {unit['compile_path']} does not reach {unit['source']}")
    return workdir


def dependencies(depfile, base):
    """Map preprocessor dependencies (relative to the compile directory) to repository files."""
    text = depfile.read_text().replace("\\\n", " ")
    items = re.split(r"(?<!\\)\s+", text.split(":", 1)[1].strip()) if ":" in text else []
    result = {}
    for item in filter(None, items):
        path = Path(item.replace("\\ ", " "))
        path = (path if path.is_absolute() else base / path).resolve()
        if not path.is_relative_to(ROOT.resolve()):
            raise ValueError(f"Dependency outside the repository: {path}")
        result[path.relative_to(ROOT.resolve()).as_posix()] = sha256(path)
    return dict(sorted(result.items()))


class CompileCache:
    """Compiler outputs reused by content; only main writes and audits them.

    A unit's lookup key binds its compiler, flags, include path, compile directory,
    source bytes and the pinned compiler and driver files. An entry is used only while
    every dependency the compiler read still has its recorded bytes and no repository
    file with the same name (ignoring case) appeared or vanished, so a new header cannot
    shadow a cached include. In 'use' mode a hit restores the object and depfile; in
    'audit' mode every unit compiles fresh, a cached entry valid for the same inputs must
    hold identical bytes, and the fresh set replaces the cache."""
    TOOLS = ("tools/compiler-tools.json", "tools/prodg_cc.py", "tools/sdk_cc.py", "tools/setup_compiler.py",
             "tools/source_build.py")

    def __init__(self, directory, mode):
        if mode not in ("use", "audit"):
            raise ValueError("Compile cache mode is use or audit")
        self.directory, self.mode = Path(directory), mode
        self.fresh = self.directory.with_name(self.directory.name + ".fresh")
        self.hits = self.misses = self.audited = 0
        self.lock = threading.Lock()
        self.tools = {path: sha256(ROOT / path) for path in self.TOOLS}
        self.digests = {}
        self.names, self.links = {}, []
        for directory_path, directories, files in os.walk(ROOT):
            if Path(directory_path) == ROOT:
                directories[:] = [d for d in directories if d not in (".git", "build")]
            for name in files + directories:
                path = Path(directory_path) / name
                relative = path.relative_to(ROOT).as_posix()
                if path.is_symlink():
                    # A link can make files reachable under new names; any change misses.
                    self.links.append((relative, os.readlink(path)))
                elif name in files:
                    self.names.setdefault(name.lower(), []).append(relative)
        self.links.sort()
        if mode == "audit":
            if self.fresh.exists():
                shutil.rmtree(self.fresh)
            self.fresh.mkdir(parents=True)

    def key(self, unit, includes, workdir, source, comparison):
        material = {"schema": 1, "tools": self.tools, "links": self.links, "comparison": comparison,
                    "source": unit["source"],
                    "source_sha256": sha256(unit["path"]), "compiler": unit["compiler"],
                    "compiler_version": unit.get("compiler_version"), "flags": unit["flags"],
                    "includes": [Path(d).resolve().relative_to(ROOT.resolve()).as_posix() for d in includes],
                    "workdir": Path(workdir).resolve().relative_to(ROOT.resolve()).as_posix(),
                    "compile_source": str(Path(source).relative_to(ROOT)) if Path(source).is_absolute() else source}
        return hashlib.sha256(json.dumps(material, sort_keys=True).encode()).hexdigest()

    def shadows(self, dependencies):
        return {name: sorted(self.names.get(name, []))
                for name in sorted({Path(path).name.lower() for path in dependencies})}

    def valid(self, entry):
        meta = json.loads((entry / "meta.json").read_text())
        return meta if all(self.digest(path) == digest for path, digest in meta["dependencies"].items()) \
            and self.shadows(meta["dependencies"]) == meta["names"] else None

    def digest(self, path):
        if path not in self.digests:
            self.digests[path] = sha256(ROOT / path) if (ROOT / path).is_file() else None
        return self.digests[path]

    def restore(self, key, unit):
        entry = self.directory / key
        if self.mode != "use" or not (entry / "meta.json").is_file() or self.valid(entry) is None:
            with self.lock:
                self.misses += 1
            return False
        shutil.copyfile(entry / "object.o", unit["object"])
        shutil.copyfile(entry / "depfile.d", unit["depfile"])
        with self.lock:
            self.hits += 1
        return True

    def record(self, key, unit):
        if self.mode != "audit":
            return
        meta = {"dependencies": unit["dependencies"], "names": self.shadows(unit["dependencies"])}
        files = {"object.o": unit["object"].read_bytes(), "depfile.d": unit["depfile"].read_bytes()}
        previous = self.directory / key
        if (previous / "meta.json").is_file() and self.valid(previous) is not None:
            if any((previous / name).read_bytes() != data for name, data in files.items()):
                raise ValueError(f"Compile cache disagrees with a fresh compile of {unit['source']}")
            with self.lock:
                self.audited += 1
        entry = self.fresh / key
        entry.mkdir(parents=True, exist_ok=True)
        for name, data in files.items():
            (entry / name).write_bytes(data)
        (entry / "meta.json").write_text(json.dumps(meta, sort_keys=True) + "\n")

    def finish(self):
        if self.mode == "audit":
            if self.directory.exists():
                shutil.rmtree(self.directory)
            self.fresh.rename(self.directory)
        return {"mode": self.mode, "hits": self.hits, "misses": self.misses, "audited": self.audited}


def run(label, command, log):
    """Run a stage; any non-zero exit or warning/error diagnostic fails the build."""
    with log.open("w") as output:
        result = subprocess.run(command, cwd=ROOT, stdout=output, stderr=subprocess.STDOUT,
                                stdin=subprocess.DEVNULL, timeout=LINK_TIMEOUT)
    text = log.read_text(errors="replace")
    if result.returncode or re.search(r"warning|error", text, re.IGNORECASE):
        raise RuntimeError(f"{label} failed or reported diagnostics; see {log}")


def sn_bss_container_size(native, linked, symbols):
    """Recognize SN's word-aligned relocatable BSS tag without source allocation."""
    expected = (native["size"] + 3) & ~3
    if native["name"] != ".bss" or linked["name"] != ".bss" \
            or native["type"] != SHT_NOBITS or linked["type"] != SHT_NOBITS \
            or linked["flags"] != native["flags"] or linked["align"] != native["align"] \
            or linked["size"] != expected or expected == native["size"]:
        raise ValueError("Unrecognized SN BSS container extent")
    owned = [symbol for symbol in symbols if symbol["shndx"] == linked["index"]]
    tags = [symbol for symbol in owned if symbol["name"] == "__sn__bss__tag__"]
    if len(tags) != 1 or tags[0]["value"] != expected or tags[0]["size"] != 0 \
            or tags[0]["type"] != 0 or tags[0]["bind"] != STB_GLOBAL:
        raise ValueError("Unrecognized SN BSS end tag")
    for symbol in owned:
        if symbol is tags[0]:
            continue
        if symbol["value"] > native["size"] \
                or symbol["value"] + symbol["size"] > native["size"]:
            raise ValueError("Retained BSS symbol extends beyond native allocation")
    return expected


def check_retention(unit, native, retained):
    """Check which of the native code functions the retention link kept.

    A folded function's references resolve to the copy it folds into, so its body must go; the
    other functions the linker drops must be exactly the unit's listed discarded ones, if any. A
    folded global's body carries its renamed definition (fold_object) in the retention link."""
    folded = set(unit.get("folded") or ()) | {folded_copy(name) for name in unit.get("global_folds") or ()}
    if folded & retained:
        raise ValueError(f"{unit['source']}: the linker retained a folded function")
    discarded = unit["link_roots"].get("discarded")
    if discarded is not None and native - retained - folded != set(discarded):
        raise ValueError(f"{unit['source']}: discarded functions differ from link_roots discarded")


def retention_roots(unit):
    """The unit's link_roots symbols, or None: none at all, or a holdouts unit, whose link_roots
    only list discarded functions (holdout_object drops them; its run markers are the roots).
    The list is empty for a unit whose every function the linker discards (only its data links)."""
    if not unit["link_roots"] or unit.get("holdouts"):
        return None
    return unit["link_roots"]["symbols"]


def link_object(unit, aliases=()):
    """Set the object the unit links: the native object, or its holdouts, folded and/or kept derivative."""
    unit["link_object"], unit["folds"] = unit["object"], {}
    unit["folded_object"], unit["global_folds"] = None, {}
    if unit.get("holdouts"):
        native = unit["object"].read_bytes()
        if unit["folded"]:
            # Fold first, so every reference to a folded name names __folded_<name>; holdout_object
            # then drops the folded functions' bodies, which no run may keep.
            unit["folded_object"] = unit["object"].with_suffix(".folded.o")
            unit["folds"] = fold_object(native, unit["folded"], unit["folded_object"])
            if any(symbol["bind"] == STB_GLOBAL for symbol, _ in unit["folds"].values()):
                raise ValueError(f"{unit['source']}: a holdouts unit may fold only local duplicates")
            native = unit["folded_object"].read_bytes()
        unit["link_object"] = unit["object"].with_suffix(".holdouts.o")
        unit["held"] = holdout_object(native, unit, unit["link_object"])
    elif unit["folded"]:
        unit["link_object"] = unit["object"].with_suffix(".folded.o")
        unit["folds"] = fold_object(unit["object"].read_bytes(), unit["folded"], unit["link_object"])
        unit["folded_object"] = unit["link_object"]
        unit["global_folds"] = {name: unit["folded"][name] for name, (symbol, _) in unit["folds"].items()
                                if symbol["bind"] == STB_GLOBAL}
        if not unit["link_roots"] and any(symbol["type"] == STT_FUNC for symbol, _ in unit["folds"].values()):
            raise ValueError(f"{unit['source']}: a folded function needs link_roots so the linker drops its body")
    if unit.get("storage"):
        derived = unit["object"].with_suffix(".common.o")
        unit["statics"] = common_object(unit["link_object"].read_bytes(), unit["storage"], derived, unit["source"])
        unit["link_object"] = derived
    if unit.get("kept_locals"):
        derived = unit["link_object"].with_suffix(".kept.o")
        keep_object(unit["link_object"].read_bytes(), unit["kept_locals"], derived, aliases,
                    runs=bool(unit.get("holdouts")))
        unit["link_object"] = derived
    unit["link_object_sha256"] = sha256(unit["link_object"])
    unit["folded_object_sha256"] = sha256(unit["folded_object"]) if unit["folded_object"] else None


def retained_layout(unit, compiler, wrapper):
    """Inspect SN's retained layout; final linking still consumes the untouched compiler object.

    Static sections retain their native identity and offsets. SN's generated BSS tag
    is linker metadata, absent from the compiler input and excluded from source ownership.
    """
    native = unit["object"]
    sections, symbols = read_elf(native.read_bytes())
    allocated = [section for section in sections if section["flags"] & SHF_ALLOC and section["size"]]
    # Code may sit in .text and, for the SDK's startup routines, in .init; each is laid out
    # by the same strip-unused link and checked the same way.
    code = {".text", ".init"}
    allowed = code | {".rodata", ".data", ".bss", ".sdata", ".sdata2", ".sbss", ".sbss2", ".ctors", ".dtors"}
    native_sections = {section["name"]: section for section in allocated}
    native_text = native_sections.get(".text")
    if native_text is None or not native_text["flags"] & SHF_EXECINSTR \
            or len(native_sections) != len(allocated) or set(native_sections) - allowed:
        raise ValueError(f"{unit['source']}: unsupported native sections for link_roots")
    for section in allocated:
        expected_type = SHT_NOBITS if section["name"] in {".bss", ".sbss", ".sbss2"} else SHT_PROGBITS
        if section["type"] != expected_type \
                or bool(section["flags"] & SHF_EXECINSTR) != (section["name"] in code):
            raise ValueError(f"{unit['source']}: unsupported native section type for link_roots")
    native_code = {section["index"]: section["name"] for section in allocated if section["name"] in code}
    functions = {symbol["name"]: symbol for symbol in symbols if symbol["type"] == 2}
    roots = unit["link_roots"]["symbols"]
    # SDK files define some entry points weak (e.g. OSReport) so a game can replace them;
    # the target kept the SDK copy, so a weak definition is a valid root too.
    if any(name not in functions or functions[name]["bind"] not in (STB_GLOBAL, STB_WEAK)
           or functions[name]["shndx"] not in native_code for name in roots):
        raise ValueError(f"{unit['source']}: retention root is not a defined global function")
    keep = native.with_suffix(".keep")
    keep.write_text("\n".join(roots) + "\n")
    partial = native.with_suffix(".layout.o")
    partial.unlink(missing_ok=True)
    script = native.with_suffix(".layout.ld")
    # A zero SDA anchor underflows SN's range check. These addresses are only for
    # relocatable layout inspection; the final native-object link uses target bases.
    script.write_text("SECTIONS {\n_SDA_BASE_ = 0x8000;\n_SDA2_BASE_ = 0x8000;\n" +
                      "\n".join(f"{name} 0 : {{ *({name}) }}" for name in sorted(allowed)) + "\n}\n")
    before = sha256(native)
    run("Retained-layout link", [str(wrapper), str(compiler / "ngcld.exe"), "-r",
        "-T", str(script), "-strip-unused", "-keep", str(keep), "-o", str(partial), str(native)],
        native.with_suffix(".layout.log"))
    if sha256(native) != before or not partial.is_file() or not partial.stat().st_size:
        raise RuntimeError("Retained-layout linker changed its compiler input or produced no fresh object")
    linked_sections, linked_symbols = read_elf(partial.read_bytes())
    linked_code = {section["name"]: section for section in linked_sections
                   if section["name"] in code and section["flags"] & SHF_ALLOC and section["size"]}
    text = linked_code.get(".text")
    retained = [symbol for symbol in linked_symbols if symbol["type"] == 2]
    # With no roots (a unit whose every function the linker discards) nothing may be retained.
    if ((text is None or not retained) if roots else (text is not None or bool(retained))) \
            or not set(roots) <= {symbol["name"] for symbol in retained}:
        raise ValueError("Retained-layout linker omitted required functions" if roots else
                         "Retained-layout linker kept code of a unit without retention roots")
    for symbol in retained:
        original = functions.get(symbol["name"])
        if original is None or symbol["size"] != original["size"] \
                or original["shndx"] not in native_code \
                or linked_code.get(native_code[original["shndx"]], {}).get("index") != symbol["shndx"]:
            raise ValueError("Retained-layout linker changed a function's identity or size")
    check_retention(unit, {symbol["name"] for symbol in symbols if symbol["type"] == 2
                           and symbol["shndx"] in native_code and symbol["size"] > 0},
                    {symbol["name"] for symbol in retained})
    if set(linked_code) - set(native_sections):
        raise ValueError("Unexpected allocated section from retained-layout linker")
    mapped = list(linked_code.values())
    by_index = {section["index"]: section for section in allocated}
    tag = next((symbol for symbol in linked_symbols
                if symbol["name"] == "__sn__bss__tag__address__"), None)
    for section in linked_sections:
        if not section["flags"] & SHF_ALLOC or not section["size"] or section["name"] in code:
            continue
        original = native_sections.get(section["name"])
        native_size = original["size"] if original else 0
        expected_size = native_size
        if original and section["name"] == ".bss" and section["size"] != native_size:
            expected_size = sn_bss_container_size(original, section, linked_symbols)
        if section["name"] == ".data":
            if tag is None or tag["shndx"] != section["index"] \
                    or tag["value"] != ((native_size + 3) & ~3):
                raise ValueError("Unrecognized generated SN BSS tag")
            expected_size = tag["value"] + 4
        if section["size"] != expected_size or (original is None and section["name"] != ".data"):
            raise ValueError("Unexpected allocated section from retained-layout linker")
        if original:
            if section["type"] != original["type"] or section["flags"] != original["flags"]:
                raise ValueError("Retained-layout linker changed a static section's type or flags")
            section["size"] = native_size
            if "data" in section:
                section["data"] = section["data"][:native_size]
            mapped.append(section)
    if {section["name"] for section in mapped} != set(native_sections) - (set() if roots else code):
        raise ValueError("Retained-layout linker omitted a native static section")
    mapped_indices = {section["index"] for section in mapped}
    linked_by_name = {section["name"]: section for section in mapped}
    for symbol in symbols:
        original = by_index.get(symbol["shndx"])
        if original is None or original["name"] in code or symbol["type"] not in {1, 2}:
            continue
        retained_symbol = next((other for other in linked_symbols
                                if other["name"] == symbol["name"]), None)
        if retained_symbol is None or retained_symbol["size"] != symbol["size"] \
                or retained_symbol["value"] != symbol["value"] \
                or retained_symbol["shndx"] != linked_by_name[original["name"]]["index"]:
            raise ValueError("Retained-layout linker changed a static symbol's identity or offset")
    referenced = set()
    linked_bytes = partial.read_bytes()
    for section in linked_sections:
        if section["type"] == 4 and section["info"] in mapped_indices:
            for offset in range(section["offset"], section["offset"] + section["size"], 12):
                at, info = struct.unpack_from(">II", linked_bytes, offset)
                owned = next(entry for entry in mapped if entry["index"] == section["info"])
                if at >= owned["size"]:
                    continue
                index = info >> 8
                if index == 0 or index > len(linked_symbols):
                    raise ValueError("Invalid retained-layout relocation symbol")
                referenced.add(linked_symbols[index - 1]["name"])
    # SN preserves some unused undefined symbol-table entries after removing their relocations.
    generated = {"__sn__bss__tag__address__", "__sn__bss__tag__"}
    used_symbols = [symbol for symbol in linked_symbols if symbol["name"] not in generated
                    and (symbol["shndx"] in mapped_indices or symbol["shndx"] == SHN_COMMON
                         or (symbol["shndx"] == SHN_UNDEF and symbol["name"] in referenced))]
    # The relocatable layout link turns weak definitions global; the final link consumes the
    # native object, where a weak inline static (plan()) stays weak.
    native_weak = {symbol["name"] for symbol in symbols
                   if symbol["bind"] == STB_WEAK and WEAK_INLINE_STATIC.fullmatch(symbol["name"])}
    used_symbols = [dict(symbol, bind=STB_WEAK) if symbol["name"] in native_weak and symbol["shndx"] != SHN_UNDEF
                    else symbol for symbol in used_symbols]
    unit["native_object_sha256"] = before
    return mapped, used_symbols


# Build ------------------------------------------------------------------------------------

def compile_unit(unit, compiler, wrapper, sdk_directory, include_dirs, comparison=False, cache=None):
    if any("DECOMP_COMPARE" in flag for flag in unit["flags"]):
        raise ValueError("DECOMP_COMPARE is a reserved global build mode")
    workdir, source = ROOT, str(unit["path"])
    if unit["compile_path"]:
        workdir, source = stage(unit), unit["compile_path"]
    includes = [ROOT / directory for directory in include_dirs + unit["include_dirs"]]
    if unit.get("assets"):
        missing = [row["file"] for row in unit["assets"] if not (ASSETS / row["file"]).is_file()]
        if missing:
            raise RuntimeError(f"{unit['source']}: extracted assets {missing} are missing; run python3 build.py")
        includes.append(ASSETS)
    key = cache.key(unit, includes, workdir, source, comparison) if cache is not None else None
    if cache is not None and cache.restore(key, unit):
        unit["dependencies"] = dependencies(unit["depfile"], workdir)
        return
    if unit["compiler"] == "mwcc":
        # sdk_directory is setup_compiler.setup_sdks(): one directory per pinned SDK version.
        sdk_cc.compile(sdk_directory[unit["compiler_version"]], wrapper, source, unit["object"], unit["depfile"],
                       unit["flags"], includes, workdir, comparison=comparison)
    else:
        command = [sys.executable, str(ROOT / "tools/prodg_cc.py"), "--dir", str(compiler),
                   "--wrapper", str(wrapper), "--depfile", str(unit["depfile"])]
        for directory in includes:
            command += ["-I", str(directory)]
        if comparison:
            command += ["-DDECOMP_COMPARE=1"]
        command += unit["flags"] + ["-c", source, "-o", str(unit["object"])]
        result = subprocess.run(command, cwd=workdir, stdin=subprocess.DEVNULL)
        if result.returncode or not unit["object"].is_file():
            raise RuntimeError(f"Compilation failed for {unit['source']}")
    unit["dependencies"] = dependencies(unit["depfile"], workdir)
    if cache is not None:
        cache.record(key, unit)


def build(original, manifest_path, report_path, cache=None):
    report_path.unlink(missing_ok=True)
    target = json.loads((ROOT / "config/GN7E69-rev0/baseline.json").read_text())
    binary = original.read_bytes()
    if len(binary) != target["size"] or hashlib.sha1(binary).hexdigest() != target["sha1"]:
        raise RuntimeError("Original executable does not match the configured target")
    small_data = json.loads((ROOT / "config/GN7E69-rev0/analysis.json").read_text())["output_sections"]
    sections = target_sections(binary, target, small_data)
    compiler_lock = json.loads((ROOT / "tools/compiler-tools.json").read_text())
    manifest_bytes = manifest_path.read_bytes()
    units, externals, include_dirs = load_manifest(json.loads(manifest_bytes), sections,
                                                   compiler_lock["compiler_version"])
    check_data_in_code([(entry["start"], entry["end"], unit["source"]) for unit in units
                        for entry in unit["sections"] if entry["follows"] is not None],
                       function_extents(ROOT), data_extents(ROOT))
    check_storage(units, data_extents(ROOT), sections)
    check_assets(units, data_extents(ROOT))
    write_assets(units, sections)
    if BUILD.exists():
        shutil.rmtree(BUILD)
    (BUILD / "obj").mkdir(parents=True)
    (BUILD / "original").mkdir()
    compiler, wrapper = setup_compiler.setup()
    system = baseline_system()
    dtk = baseline.get_tool("dtk", json.loads((ROOT / "tools/baseline-tools.json").read_text()), system)
    objects = {}
    strip_unused = any(unit["link_roots"] is not None for unit in units)
    original_roots = []
    sdk_directory = setup_compiler.setup_sdks(u["compiler_version"] for u in units if u["compiler"] == "mwcc")
    for index, unit in enumerate(units):
        stem = re.sub(r"[^A-Za-z0-9]+", "_", unit["source"]).strip("_")
        unit["object"] = BUILD / "obj" / f"unit{index:03d}_{stem}.o"
        unit["depfile"] = unit["object"].with_suffix(".d")
    # Each compile writes only its own object, depfile and temporary folder, and the shared
    # staging links exist once staged, so compiles run together. Their failures are raised in
    # manifest order, each just before that unit would link, as one compile at a time would.
    failures = {}
    for unit in units:
        if unit["compile_path"]:
            try:
                stage(unit)
            except Exception as error:
                failures[unit["source"]] = error

    def attempt(unit):
        if unit["source"] in failures:
            return
        try:
            compile_unit(unit, compiler, wrapper, sdk_directory, include_dirs, cache=cache)
        except Exception as error:
            failures[unit["source"]] = error
    with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 1) as pool:
        list(pool.map(attempt, units))
    folded_names = {name for unit in units for name in (unit.get("folded") or ())}
    for unit in units:
        if unit["source"] in failures:
            raise failures[unit["source"]]
        unit["native_object_sha256"] = sha256(unit["object"])
        link_object(unit, folded_names & set(unit.get("kept_locals") or ()))
        # A holdouts unit's discarded functions are already gone from its derived object.
        objects[unit["source"]] = (retained_layout(dict(unit, object=unit["link_object"]), compiler, wrapper)
                                   if retention_roots(unit) is not None
                                   else read_elf(unit["link_object"].read_bytes()))
    pieces, defined, resolved = plan(sections, units, objects, externals, padding_known(ROOT))
    references = {**externals, **resolved, **{name: value for name, (value, _) in defined.items()}}
    for unit in units:
        check_folded_functions(unit, target, sections, binary, references, compiler, wrapper)
        check_holdouts(unit, target, sections, binary, references, compiler, wrapper)
    for section in sections:
        for piece in pieces[section["name"]]:
            if "unit" in piece:
                unit = next(u for u in units if u["source"] == piece["unit"])
                piece["object"] = unit["link_object"]
                piece["input"] = piece["entry"].get("input", piece["entry"]["section"])
                continue
            piece["object"] = BUILD / "original" / f"orig_{section['name'].strip('.')}_{piece['start']:08X}.o"
            piece["input"] = section["output"]
            size = piece["end"] - piece["start"]
            flags = SHF_ALLOC | (SHF_EXECINSTR if section["kind"] == "code" else SHF_WRITE)
            entry = {"name": section["output"], "flags": flags, "size": size, "align": 1,
                     "type": SHT_NOBITS if section["kind"] == "bss" else SHT_PROGBITS}
            if section["kind"] != "bss":
                offset = piece["start"] - section["start"]
                entry["data"] = section["contents"][offset:offset + size]
            symbols = [{"name": s["name"], "value": s["value"], "shndx": 1} for s in piece["symbols"]]
            if strip_unused:
                marker = "__original_" + piece["object"].stem
                original_roots.append(marker)
                symbols.append({"name": marker, "value": 0, "size": size, "shndx": 1})
            write_object(piece["object"], [entry], symbols)
    inputs = [piece["object"] for section in sections for piece in pieces[section["name"]]]
    inputs = list(dict.fromkeys(inputs))
    check_basenames(inputs)
    script = BUILD / "link.ld"
    absolute = {name: value for name, value in resolved.items()
                if linker_absolute(name, value, sections, externals)}
    script.write_text(link_script(target, sections, pieces, absolute, entry_defined=check_entry(defined, target)))
    elf, output = BUILD / "main.elf", BUILD / "main.dol"
    linker_flags = []
    if strip_unused:
        keep = BUILD / "keep.txt"
        keep.write_text("\n".join(sorted(keep_roots(original_roots, units, objects))) + "\n")
        linker_flags = ["-strip-unused", "-keep", str(keep)]
    arguments = [*linker_flags, "-T", str(script), "-o", str(elf)] + [str(path) for path in inputs]
    response = BUILD / "link.rsp"
    if any(any(character in argument for character in '\0\n\r"') for argument in arguments):
        raise ValueError("Linker argument cannot be represented safely in a response file")
    response.write_text("\n".join('"' + argument + '"' for argument in arguments) + "\n")
    run("ngcld", [str(wrapper), str(compiler / "ngcld.exe"), "@" + str(response)], BUILD / "link.log")
    if not elf.is_file() or not elf.stat().st_size:
        raise RuntimeError("Linker did not produce a fresh ELF")
    if any(sha256(unit["object"]) != unit["native_object_sha256"]
           or sha256(unit["link_object"]) != unit["link_object_sha256"]
           or (unit.get("folded_object") and sha256(unit["folded_object"]) != unit["folded_object_sha256"])
           for unit in units):
        raise RuntimeError("Final linker input no longer equals the native compiler object "
                           "or its derived link object")
    final = {s["name"]: s["value"] for s in read_elf(elf.read_bytes())[1] if s["bind"] != STB_LOCAL}
    for name, (value, source) in defined.items():
        if final.get(name) != value:
            raise RuntimeError(f"{source}: {name} was not linked at its configured address 0x{value:08X}")
    run("elf2dol", [str(dtk), "elf2dol", str(elf), str(output)], BUILD / "convert.log")
    if not output.is_file() or not output.stat().st_size:
        raise RuntimeError("Converter did not produce a fresh DOL")
    result = output.read_bytes()
    for unit in units:
        check_folded_objects(unit, binary, result)
    identical = result == binary and hashlib.sha1(result).hexdigest() == target["sha1"]
    report = measure(target, sections, units, manifest_bytes, result, identical, resolved, objects)
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, indent=2) + "\n")
    if not identical:
        raise RuntimeError(f"Source build differs from the complete target; see {report_path}")
    return report


def check_folded_functions(unit, target, sections, binary, references, compiler, wrapper):
    """A folded function has no code of its own in the target. Linked alone at the address it
    folds into, its compiled body must reproduce the target bytes there."""
    import diagnostic_object
    if not any(symbol["type"] == STT_FUNC for symbol, _ in unit["folds"].values()):
        return
    # A holdouts unit maps .text once per run, and its folded bodies are gone from the link object:
    # the body is read from the folded object (fold_object's output), and a call from it to another
    # function of the file resolves to where that function is linked, or to a holdout's target.
    held = unit.get("holdouts")
    placements = {entry["section"]: entry for entry in unit["sections"] if not entry.get("input")}
    folded_object = (unit["folded_object"] if held else unit["link_object"]).read_bytes()
    functions, targets, storage = {}, {}, None
    if held:
        elf_sections, symbols = read_elf(folded_object)
        functions = {s["name"]: s for s in symbols if s["type"] == STT_FUNC and s["shndx"] != SHN_UNDEF and s["size"]}
        storage = fragment_storage(unit, elf_sections, symbols, placements)
        targets = {name: (at, at + functions[name]["size"]) for name, at in unit["held"]["linked"].items()}
        targets.update({row["symbol"]: (row["start"], row["end"]) for row in held})
    for name, (symbol, section) in unit["folds"].items():
        if symbol["type"] != STT_FUNC:
            continue
        start, size = unit["folded"][name], symbol["size"]
        if held:
            # Its own -ffunction-sections section, linked as .text as a lone holdout is.
            section = dict(section, name=".text")
        directory = BUILD / "folded" / re.sub(r"[^A-Za-z0-9]+", "_", f"{unit['source']}_{name}").strip("_")
        directory.mkdir(parents=True)
        fragment = directory / "fragment.o"
        label, objects, script = diagnostic_object.fragment(
            folded_object, section, symbol["value"], size, start, functions, targets, placements,
            references, fragment, sections, storage)
        (directory / "link.ld").write_text(
            f"SECTIONS {{\n_SDA_BASE_ = {target['sda_base']};\n_SDA2_BASE_ = {target['sda2_base']};\n"
            f"{section['name']} 0x{start:08X} : {{ *({section['name']}) }}\n" + "\n".join(script) + "\n}\n")
        output = directory / "linked.elf"
        run("Folded function link", [str(wrapper), str(compiler / "ngcld.exe"), "-T", str(directory / "link.ld"),
            "-o", str(output), str(fragment), *map(str, objects)], directory / "link.log")
        linked_sections, linked_symbols = read_elf(output.read_bytes())
        found = [s for s in linked_symbols if s["name"] == label and s["type"] == STT_FUNC]
        placed = next((s for s in linked_sections if found and s["index"] == found[0]["shndx"]), None)
        actual = placed["data"][start - placed["addr"]:start - placed["addr"] + size] \
            if placed and len(found) == 1 and found[0]["value"] == start else None
        if actual is None or actual != dol_bytes(binary, start, start + size):
            raise ValueError(f"{unit['source']}: folded function {name} differs from the target "
                             f"bytes at 0x{start:08X}")


def check_folded_objects(unit, binary, result):
    """A folded object keeps its bytes in place, unreferenced; as linked they must equal the
    target bytes of the object it folds into."""
    placements = {entry["section"]: entry for entry in unit["sections"]}
    for name, (symbol, section) in unit["folds"].items():
        if symbol["type"] != STT_OBJECT:
            continue
        here = placements[section["name"]]["start"] + symbol["value"]
        there = unit["folded"][name]
        copy = dol_bytes(result, here, here + symbol["size"])
        if copy is None or copy != dol_bytes(binary, there, there + symbol["size"]):
            raise ValueError(f"{unit['source']}: folded object {name} at 0x{here:08X} differs from the "
                             f"target bytes at 0x{there:08X}")


def check_holdouts(unit, target, sections, binary, references, compiler, wrapper):
    """A holdout must not be exact. Linked alone at its target start, as the comparisons measure
    it, a holdout of the target's size must differ from the original bytes there; a holdout of
    another size differs already. An exact function is linked, not held out."""
    if not unit.get("holdouts"):
        return
    # With folds, a holdout's references to a folded name go where the target's do (__folded_<name>),
    # not to this unit's own copy: link it from the folded object, as check_folded_functions does.
    native = (unit.get("folded_object") or unit["object"]).read_bytes()
    elf_sections, symbols = read_elf(native)
    functions = {symbol["name"]: symbol for symbol in symbols
                 if symbol["type"] == STT_FUNC and symbol["shndx"] != SHN_UNDEF and symbol["size"]}
    for row in unit["holdouts"]:
        if functions[row["symbol"]]["size"] != row["end"] - row["start"]:
            continue
        actual = link_holdout(unit, row, native, elf_sections, symbols, functions, target, sections, references,
                              compiler, wrapper)
        if actual == dol_bytes(binary, row["start"], row["end"]):
            raise ValueError(f"{unit['source']}: holdout {row['symbol']} 0x{row['start']:08X} is exact; link it "
                             "instead of holding it out")


def fragment_storage(unit, elf_sections, symbols, placements):
    """The storage map a lone link of a holdouts unit's function passes to diagnostic_object.fragment,
    or None: mapped COMMON symbols and file statics, and then each uninitialized object, resolve one
    by one."""
    if not (any(symbol["shndx"] == SHN_COMMON for symbol in symbols) or unit.get("statics")):
        return None
    nobits = {s["index"]: s["name"] for s in elf_sections if s["type"] == SHT_NOBITS and s["flags"] & SHF_ALLOC}
    storage = {}
    for index, symbol in enumerate(symbols):
        mapped = symbol["shndx"] == SHN_COMMON or (symbol["shndx"] in nobits and symbol["bind"] == STB_LOCAL
                                                  and symbol["name"] in (unit.get("statics") or {}))
        if mapped and symbol["name"] in (unit.get("storage") or {}):
            storage[index] = unit["storage"][symbol["name"]][0]
        elif symbol["shndx"] in nobits and symbol["size"] and nobits[symbol["shndx"]] in placements:
            storage[index] = placements[nobits[symbol["shndx"]]]["start"] + symbol["value"]
    return storage


def link_holdout(unit, row, native, elf_sections, symbols, functions, target, sections, references, compiler, wrapper):
    """Link one holdout's compiled body alone at its target start; return the linked bytes."""
    import diagnostic_object
    targets = {name: (at, at + functions[name]["size"]) for name, at in unit["held"]["linked"].items()}
    targets.update({row["symbol"]: (row["start"], row["end"]) for row in unit["holdouts"]})
    placements = {entry["section"]: entry for entry in unit["sections"] if not entry.get("input")}
    storage = fragment_storage(unit, elf_sections, symbols, placements)
    symbol = functions[row["symbol"]]
    section = next(s for s in elf_sections if s["index"] == symbol["shndx"])
    directory = BUILD / "holdouts" / re.sub(r"[^A-Za-z0-9]+", "_", f"{unit['source']}_{row['symbol']}").strip("_")
    directory.mkdir(parents=True)
    fragment = directory / "fragment.o"
    label, objects, script = diagnostic_object.fragment(
        native, dict(section, name=".text"), symbol["value"], symbol["size"], row["start"], functions, targets,
        placements, references, fragment, sections, storage)
    (directory / "link.ld").write_text(
        f"SECTIONS {{\n_SDA_BASE_ = {target['sda_base']};\n_SDA2_BASE_ = {target['sda2_base']};\n"
        f".text 0x{row['start']:08X} : {{ *(.text) }}\n" + "\n".join(script) + "\n}\n")
    output = directory / "linked.elf"
    run("Holdout link", [str(wrapper), str(compiler / "ngcld.exe"), "-T", str(directory / "link.ld"),
        "-o", str(output), str(fragment), *map(str, objects)], directory / "link.log")
    linked_sections, linked_symbols = read_elf(output.read_bytes())
    found = [s for s in linked_symbols if s["name"] == label and s["type"] == STT_FUNC]
    placed = next((s for s in linked_sections if found and s["index"] == found[0]["shndx"]), None)
    if not placed or len(found) != 1 or found[0]["value"] != row["start"]:
        raise ValueError(f"{unit['source']}: holdout {row['symbol']} could not be linked alone at 0x{row['start']:08X}")
    return placed["data"][row["start"] - placed["addr"]:row["start"] - placed["addr"] + symbol["size"]]


def baseline_system():
    system = f"{platform.system().lower()}-{platform.machine().lower()}"
    return {"darwin-arm64": "macos-arm64", "linux-amd64": "linux-x86_64"}.get(system, system)


def dol_bytes(binary, start, end):
    """Bytes of a loaded address range in a DOL, or None if it is not loaded contiguously."""
    for index in range(18):
        offset, base, size = (struct.unpack_from(">I", binary, b + index * 4)[0] for b in (0, 0x48, 0x90))
        if size and base <= start and end <= base + size:
            return binary[offset + start - base:offset + end - base]
    return None


def compiled_functions(unit, obj):
    """Inventory retained compiler functions, including local and generated symbols."""
    placements = {entry["index"]: entry for entry in unit["sections"]}
    functions, seen = [], set()
    for symbol in obj[1]:
        # holdout_object leaves a holdouts unit's local functions untyped (sized) so the link keeps them.
        # Only code placements hold them: ProDG also emits file-static storage (.lcomm in .sbss/.bss)
        # as untyped sized locals, and those are data, not functions.
        placed = placements.get(symbol["shndx"])
        function = symbol["type"] == STT_FUNC or (unit.get("holdouts") and symbol["bind"] == STB_LOCAL
                                                  and symbol["type"] == 0 and placed is not None
                                                  and placed["kind"] == "code"
                                                  and placed.get("executable") is not False)
        if not function or symbol["shndx"] == SHN_UNDEF or symbol["size"] <= 0:
            continue
        # A kept local's global copy (keep_object) names the same function once more, and its
        # alias for another unit's folded references (`__folded_<name>`) once again.
        identity = (symbol["name"], symbol["shndx"], symbol["value"], symbol["size"])
        if identity in seen or symbol["name"].startswith(folded_reference("")):
            continue
        seen.add(identity)
        entry = placements.get(symbol["shndx"])
        if entry is None or entry["kind"] != "code" or entry.get("executable") is False:
            raise ValueError(f"{unit['source']}: compiler function {symbol['name']} has no code placement")
        if not symbol["name"] or symbol["value"] < 0 or symbol["value"] + symbol["size"] > entry["compiled"]:
            raise ValueError(f"{unit['source']}: compiler function {symbol['name']} exceeds its section")
        functions.append({"symbol": symbol["name"],
                          "address": f"0x{entry['start'] + symbol['value']:08X}",
                          "size": symbol["size"]})
    return sorted(functions, key=lambda function: (function["address"], function["symbol"]))


def padding_known(root):
    """The (start, end) extents of every bounded evidence data row: objects a padding gap must not hold."""
    return [(start, end) for start, end, _, _ in evidence_rows(root, "data")]


def keep_roots(original_roots, units, objects):
    """The final link's keep list: the original pieces' roots, plus each unit's link_roots symbols or,
    for a unit without link_roots, every global it defines. A codeless unit's empty list roots
    nothing, so the linker discards its code and keeps only its data."""
    roots = set(original_roots)
    for unit in units:
        listed = retention_roots(unit)
        roots.update(listed if listed is not None else
                     [symbol["name"] for symbol in objects[unit["source"]][1]
                      if symbol["bind"] == STB_GLOBAL and symbol["shndx"] != SHN_UNDEF])
    return roots


def padding_extents(sections, units, known=()):
    """The linker's alignment padding before each unit's data ranges: {(source, start): (start, end, align)}.

    The linker pads an output section up to the alignment of the next input section it places. A
    gap before one of a unit's initialized or uninitialized data ranges (one that does not follow
    its own code) is that padding when the object just before it ends inside the gap's alignment
    step: the range starts at the first boundary of its compiled alignment after that object, the
    gap is shorter than the alignment and its target bytes are zero. The object before it is another
    unit's range, a storage extent or a holdout pool, all of which the source build verifies. `known`
    holds the (start, end) extents of the evidence table's data rows: a gap that any of them overlaps
    holds a recorded object and is not padding. Such a gap is credited to the unit whose alignment
    produced it (owner ruling of 2026-12-03). plan() places no original-bytes piece in such a gap, so
    the linker itself pads it, and the verified executable shows the padding is the original's."""
    objects = []
    for unit in units:
        objects += [(entry["start"], entry["end"], entry["placement"]) for entry in unit["sections"]]
        for start, end in (unit.get("storage") or {}).values():
            holder = next(s for s in sections if s["start"] <= start < end <= s["end"])
            objects.append((start, end, holder["name"]))
        for row in unit.get("holdouts") or ():
            if "pool" in row:
                holder = next(s for s in sections if s["start"] <= row["pool"]["start"] < row["pool"]["end"] <= s["end"])
                objects.append((row["pool"]["start"], row["pool"]["end"], holder["name"]))
    found = {}
    for unit in units:
        for entry in unit["sections"]:
            if entry["kind"] == "code" or entry.get("follows") is not None:
                continue
            before = max((end for start, end, placement in objects
                          if placement == entry["placement"] and end <= entry["start"]), default=None)
            align = entry.get("align", 1)
            if before is None or before == entry["start"] or align <= 1 \
                    or entry["start"] != -(-before // align) * align:
                continue
            section = next(s for s in sections if s["name"] == entry["placement"])
            if section["kind"] != "bss" and any(section["contents"][before - section["start"]:
                                                                    entry["start"] - section["start"]]):
                continue
            if any(left < entry["start"] and before < right for left, right in known):
                continue
            found[(unit["source"], entry["start"])] = (before, entry["start"], align)
    return found


# The 8-byte boundary that the zero fill before many data ranges ends on (fill_extents).
FILL_ALIGNMENT = 8


def fill_extents(sections, units, known=()):
    """Zero fill before a unit's data range that ends at an 8-byte boundary: {(source, start): (start, end)}.

    Most of the target's small zero gaps between two linked units' data end exactly where 8-byte
    alignment of the next unit's range would put it, although that range compiles with alignment 4
    (r18v, 2026-12-05: 177 of the 196 zero gaps between linked units; NASCAR 2005's symbol table
    shows the same holes before its 8-aligned small data). The pinned linker does not reproduce
    that alignment from the compiled objects, so plan() keeps the gap as original bytes; this
    function only reports it, for the unit whose range it precedes. A gap qualifies when the
    range is initialized or uninitialized data (not data that follows its own code), compiles
    with an alignment below 8 and starts at a multiple of 8; the object just before it is another
    unit's range, a storage extent or a holdout pool (the objects padding_extents uses), ending
    less than 8 bytes before the range; the gap's target bytes are zero; it is not linker padding
    (padding_extents); and no bounded evidence.tsv `data` row overlaps it, so a recorded object is
    never counted as fill. Owner ruling of 2026-12-05 (it extends the 2026-12-03 padding rule to the
    target's 8-byte section alignment)."""
    padding = padding_extents(sections, units, known)
    objects = []
    for unit in units:
        objects += [(entry["start"], entry["end"], entry["placement"]) for entry in unit["sections"]]
        for start, end in (unit.get("storage") or {}).values():
            holder = next(s for s in sections if s["start"] <= start < end <= s["end"])
            objects.append((start, end, holder["name"]))
        for row in unit.get("holdouts") or ():
            if "pool" in row:
                holder = next(s for s in sections if s["start"] <= row["pool"]["start"] < row["pool"]["end"] <= s["end"])
                objects.append((row["pool"]["start"], row["pool"]["end"], holder["name"]))
    found = {}
    for unit in units:
        for entry in unit["sections"]:
            if entry["kind"] == "code" or entry.get("follows") is not None \
                    or (unit["source"], entry["start"]) in padding:
                continue
            before = max((end for start, end, placement in objects
                          if placement == entry["placement"] and end <= entry["start"]), default=None)
            if before is None or entry.get("align", 1) >= FILL_ALIGNMENT or entry["start"] % FILL_ALIGNMENT \
                    or not 0 < entry["start"] - before < FILL_ALIGNMENT:
                continue
            section = next(s for s in sections if s["name"] == entry["placement"])
            if section["kind"] != "bss" and any(section["contents"][before - section["start"]:
                                                                    entry["start"] - section["start"]]):
                continue
            if any(left < entry["start"] and before < right for left, right in known):
                continue
            found[(unit["source"], entry["start"])] = (before, entry["start"])
    return found


def measure(target, sections, units, manifest_bytes, result, identical, resolved, objects):
    totals = {kind: {"linked": 0, "matched": 0} for kind in ("code", "data")}
    padding = padding_extents(sections, units, padding_known(ROOT))
    fill = fill_extents(sections, units, padding_known(ROOT))
    measured = []
    lock = json.loads((ROOT / "tools/compiler-tools.json").read_text())
    compilers, profile_compilers = {}, {}
    for unit in units:
        family = unit["compiler"]
        pinned = lock["sdk_compiler_version"] if family == "mwcc" else lock["compiler_version"]
        # A unit's own version is its profile's (an SDK profile may select another pinned one).
        version = unit.get("compiler_version") or pinned
        compilers[family] = pinned
        if version != pinned:
            profile_compilers[unit["profile"]] = version
        entries = []
        for entry in unit["sections"]:
            size = entry["end"] - entry["start"]
            if entry["kind"] == "bss":
                same = identical
            else:
                section = next(s for s in sections if s["name"] == entry["placement"])
                offset = entry["start"] - section["start"]
                expected = section["contents"][offset:offset + size]
                same = dol_bytes(result, entry["start"], entry["end"]) == expected
            status = "matched" if identical else ("range-identical" if same else "differs")
            kind = "code" if entry["kind"] == "code" else "data"
            totals[kind]["linked"] += size
            totals[kind]["matched"] += size if identical else 0
            entries.append({"section": entry["section"], "placement": entry["placement"], "kind": kind,
                            "start": f"0x{entry['start']:08X}", "end": f"0x{entry['end']:08X}",
                            "compiled": entry["compiled"], "linked": size,
                            "matched": size if identical else 0, "status": status})
            if entry.get("follows") is not None:
                entries[-1]["follows"] = entry["follows"]
        # A storage row places one of the unit's compiled symbols (COMMON or a file static) at its
        # evidenced extent outside the unit's contiguous ranges; plan() and the final link put it
        # there and the complete executable is verified, so the extent is linked data of the unit,
        # credited as its own .bss is (owner ruling of 2026-11-23). The extents are listed apart
        # from `sections`, whose placements other tools resolve compiled sections by name.
        stored = []
        for name, (start, end) in sorted((unit.get("storage") or {}).items(), key=lambda item: item[1]):
            section = next(s for s in sections if s["kind"] != "code" and s["start"] <= start < end <= s["end"])
            size = end - start
            totals["data"]["linked"] += size
            totals["data"]["matched"] += size if identical else 0
            stored.append({"symbol": name, "placement": section["name"], "kind": "data",
                           "start": f"0x{start:08X}", "end": f"0x{end:08X}",
                           "linked": size, "matched": size if identical else 0,
                           "status": "matched" if identical else "unverified"})
        # The linker's alignment padding before the unit's data ranges (padding_extents) is linked
        # data of the unit whose alignment produced it; the complete executable is verified.
        padded = []
        for entry in unit["sections"]:
            if (unit["source"], entry["start"]) not in padding:
                continue
            start, end, align = padding[(unit["source"], entry["start"])]
            size = end - start
            totals["data"]["linked"] += size
            totals["data"]["matched"] += size if identical else 0
            padded.append({"before": entry["section"], "placement": entry["placement"], "kind": "data",
                           "start": f"0x{start:08X}", "end": f"0x{end:08X}", "align": align,
                           "linked": size, "matched": size if identical else 0,
                           "status": "matched" if identical else "unverified"})
        # Zero fill that ends at the 8-byte boundary where the unit's data range starts (fill_extents)
        # is reported as data of that unit; it stays original bytes, and the executable is verified.
        filled = []
        for entry in unit["sections"]:
            if (unit["source"], entry["start"]) not in fill:
                continue
            start, end = fill[(unit["source"], entry["start"])]
            size = end - start
            totals["data"]["linked"] += size
            totals["data"]["matched"] += size if identical else 0
            filled.append({"before": entry["section"], "placement": entry["placement"], "kind": "data",
                           "start": f"0x{start:08X}", "end": f"0x{end:08X}", "align": FILL_ALIGNMENT,
                           "linked": size, "matched": size if identical else 0,
                           "status": "matched" if identical else "unverified"})
        measured.append({"source": unit["source"], "compile_path": unit["compile_path"],
                         "source_sha256": sha256(unit["path"]),
                         "profile": unit["profile"], "flags": unit["flags"],
                         "compiler": {"family": family, "version": version},
                         "dependencies": unit["dependencies"],
                         "link_roots": unit.get("link_roots"),
                         "folded": {name: f"0x{value:08X}" for name, value in unit["folded"].items()}
                         if unit.get("folded") else None,
                         "storage": {name: f"0x{start:08X}" for name, (start, _) in unit["storage"].items()}
                         if unit.get("storage") else None,
                         "kept_locals": {name: f"0x{value:08X}" for name, value in unit["kept_locals"].items()}
                         if unit.get("kept_locals") else None,
                         # What the derived object dropped: each holdout's target range keeps the
                         # original bytes, and its compiled size and HOLDOUT: row are recorded.
                         "holdouts": [{"symbol": row["symbol"], "start": f"0x{row['start']:08X}",
                                       "end": f"0x{row['end']:08X}", "compiled": row["compiled"],
                                       "evidence": row["evidence"],
                                       # A holdout pool (holdout_pool): the kept target words and the
                                       # compiled tail size the derived object cut.
                                       **({"pool": {"section": row["pool"]["section"],
                                                    "start": f"0x{row['pool']['start']:08X}",
                                                    "end": f"0x{row['pool']['end']:08X}",
                                                    "compiled": next(p["compiled"] for p in unit["held"]["pools"]
                                                                     if p["symbol"] == row["symbol"])}}
                                          if "pool" in row else {})}
                                      for row in unit["held"]["dropped"]] if unit.get("holdouts") else None,
                         "native_object_sha256": unit.get("native_object_sha256"),
                         "link_object_sha256": unit.get("link_object_sha256"),
                         # A holdouts unit with folds links from a derivative of this folded object.
                         **({"folded_object_sha256": unit["folded_object_sha256"]}
                            if unit.get("holdouts") and unit.get("folded_object") else {}),
                         "status": "matched" if identical else "unverified", "sections": entries,
                         "storage_extents": stored,
                         "padding_extents": padded,
                         "fill_extents": filled,
                         "assets": [{"symbol": row["symbol"], "start": f"0x{row['start']:08X}",
                                     "end": f"0x{row['end']:08X}", "file": row["file"]}
                                    for row in unit["assets"]] if unit.get("assets") else None,
                         "functions": compiled_functions(unit, objects[unit["source"]])})
    return {"schema": 1, "target": "GN7E69-rev0", "target_sha1": target["sha1"],
            "manifest_sha256": hashlib.sha256(manifest_bytes).hexdigest(),
            "compilers": dict(sorted(compilers.items())),
            "profile_compilers": dict(sorted(profile_compilers.items())),
            "linker": "ngcld (ProDG) via wibo", "complete": "identical" if identical else "mismatch",
            "output_sha1": hashlib.sha1(result).hexdigest(),
            "tools": {path: sha256(ROOT / path) if (ROOT / path).is_file() else None
                      for path in TRUSTED_TOOLS},
            "externals": {name: f"0x{value:08X}" for name, value in sorted(resolved.items())},
            "units": measured, "totals": totals}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--original", type=Path, required=True)
    parser.add_argument("--manifest", type=Path, default=ROOT / "config/GN7E69-rev0/units.json")
    parser.add_argument("--report", type=Path, default=BUILD / "report.json")
    parser.add_argument("--compile-cache", type=Path, help="Compiler output cache directory (written only by main)")
    parser.add_argument("--cache-mode", choices=("use", "audit"),
                        help="use: reuse cached objects; audit: compile fresh, verify and replace the cache")
    args = parser.parse_args()
    if (args.compile_cache is None) != (args.cache_mode is None):
        parser.error("--compile-cache and --cache-mode go together")
    cache = CompileCache(args.compile_cache.resolve(), args.cache_mode) if args.cache_mode else None
    report = build(args.original.resolve(), args.manifest.resolve(), args.report.resolve(), cache)
    if cache is not None:
        stats = cache.finish()
        (BUILD / "compile-cache.json").write_text(json.dumps(stats) + "\n")
        print(f"Compile cache ({stats['mode']}): {stats['hits']} reused, {stats['misses']} compiled, "
              f"{stats['audited']} audited against fresh objects")
    code, data = report["totals"]["code"], report["totals"]["data"]
    for unit in report["units"]:
        if unit.get("holdouts"):
            held = sum(int(row["end"], 16) - int(row["start"], 16) for row in unit["holdouts"])
            print(f"Holdouts: {unit['source']} links {sum(s['kind'] == 'code' and not s.get('follows') for s in unit['sections'])} code run(s); "
                  f"{len(unit['holdouts'])} function(s), {held} bytes, keep the original bytes: "
                  + ", ".join(row["symbol"] for row in unit["holdouts"]))
    print(f"Source build verified: {len(report['units'])} unit(s), output SHA-1 {report['output_sha1']}")
    print(f"Source code bytes linked/matched: {code['linked']}/{code['matched']}; "
          f"data: {data['linked']}/{data['matched']}")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, RuntimeError) as error:
        sys.exit(f"source_build: {error}")
