"""Check source-unit placement, symbol resolution and fail-closed verification on synthetic data."""

import copy
import hashlib
import json
import shutil
import struct
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import source_build as sb
import toolchain


def synthetic_dol():
    """A tiny DOL: one code section, one data section and an uninitialized extent."""
    binary = bytearray(0x100)
    struct.pack_into(">I", binary, 0x00, 0x100)
    struct.pack_into(">I", binary, 0x48, 0x80003100)
    struct.pack_into(">I", binary, 0x90, 0x40)
    struct.pack_into(">I", binary, 0x1C, 0x140)
    struct.pack_into(">I", binary, 0x64, 0x80004000)
    struct.pack_into(">I", binary, 0xAC, 0x20)
    struct.pack_into(">II", binary, 0xD8, 0x80005000, 0x40)
    struct.pack_into(">I", binary, 0xE0, 0x80003100)
    binary += bytes(range(0x40)) + bytes(range(0x80, 0xA0))
    return bytes(binary)


TARGET = {"entry": "0x80003100", "sda_base": "0x80008000", "sda2_base": "0x80010000",
          "sections": {".init": "0x80003100", ".data2": "0x80004000", ".bss": "0x80005000"}}


def compiled(sections, symbols):
    """Read back a synthetic relocatable object built with the tool's own writer."""
    with tempfile.TemporaryDirectory() as temporary:
        path = Path(temporary) / "unit.o"
        sb.write_object(path, sections, symbols)
        return sb.read_elf(path.read_bytes())


def text(size, align=4):
    return {"name": ".text", "type": sb.SHT_PROGBITS, "flags": sb.SHF_ALLOC | sb.SHF_EXECINSTR,
            "size": size, "align": align, "data": bytes(size)}


def rodata(size, align=4):
    return {"name": ".rodata", "type": sb.SHT_PROGBITS, "flags": sb.SHF_ALLOC, "size": size,
            "align": align, "data": bytes(size)}


class Fixture(unittest.TestCase):
    def setUp(self):
        self.binary = synthetic_dol()
        self.sections = sb.target_sections(self.binary, TARGET, {})
        self.manifest = {
            "schema": 1, "target": "GN7E69-rev0", "compiler": "3.9.3", "include_dirs": [],
            "profiles": {"library": {"flags": ["-O2"], "evidence": "library-level locator"}},
            "externals": {},
            "units": [{"source": "src/unit.c", "profile": "library", "evidence": "unit locator",
                       "sections": [{"section": ".text", "placement": ".init",
                                     "start": "0x80003110", "end": "0x80003118"},
                                    {"section": ".rodata", "placement": ".data2",
                                     "start": "0x80004008", "end": "0x8000400C"}]}]}

    def load(self, manifest=None):
        return sb.load_manifest(manifest or self.manifest, self.sections, "3.9.3")

    def plan(self, objects, manifest=None):
        units, externals, _ = self.load(manifest)
        return sb.plan(self.sections, units, objects, externals)


class TargetAndManifest(Fixture):
    def test_target_sections_follow_the_executable_header(self):
        names = [(s["name"], s["kind"], hex(s["start"]), hex(s["end"])) for s in self.sections]
        self.assertEqual(names, [(".init", "code", "0x80003100", "0x80003140"),
                                 (".data2", "data", "0x80004000", "0x80004020"),
                                 (".bss", "bss", "0x80005000", "0x80005040")])
        with self.assertRaisesRegex(ValueError, "missing"):
            sb.target_sections(self.binary, {"sections": {".init": "0x80003100", ".bss": "0x80005000"}}, {})

    def test_valid_manifest(self):
        units, externals, includes = self.load()
        self.assertEqual(units[0]["flags"], ["-O2"])
        self.assertEqual(externals, {})

    def test_flags_belong_to_an_evidenced_profile(self):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["flags"] = ["-O1"]
        with self.assertRaisesRegex(ValueError, "profile"):
            self.load(manifest)
        manifest = copy.deepcopy(self.manifest)
        manifest["profiles"]["library"]["evidence"] = " "
        with self.assertRaisesRegex(ValueError, "evidence"):
            self.load(manifest)
        for flags in (["-o", "x.o"], ["-Iinclude"], ["--wrapper", "x"]):
            manifest = copy.deepcopy(self.manifest)
            manifest["profiles"]["library"]["flags"] = flags
            with self.subTest(flags=flags), self.assertRaises(ValueError):
                self.load(manifest)

    def test_profile_language_sets_the_front_end(self):
        manifest = copy.deepcopy(self.manifest)
        manifest["profiles"]["library"]["language"] = "c++"
        units, _, _ = self.load(manifest)
        self.assertEqual(units[0]["flags"], ["-x", "c++", "-O2"])
        for profile in ({"language": "c++ "}, {"language": "objc"}, {"language": "c", "compiler": "mwcc"}):
            manifest = copy.deepcopy(self.manifest)
            manifest["profiles"]["library"].update(profile)
            with self.subTest(profile=profile), self.assertRaisesRegex(ValueError, "language"):
                self.load(manifest)
        manifest = copy.deepcopy(self.manifest)
        manifest["profiles"]["library"]["flags"] = ["-x", "c++", "-O2"]
        with self.assertRaisesRegex(ValueError, "wrapper options"):
            self.load(manifest)

    def test_ranges_must_fit_and_not_overlap(self):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["sections"][0]["end"] = "0x80003148"
        with self.assertRaisesRegex(ValueError, "outside"):
            self.load(manifest)
        manifest = copy.deepcopy(self.manifest)
        other = copy.deepcopy(manifest["units"][0])
        other["source"] = "src/other.c"
        other["sections"] = [{"section": ".text", "placement": ".init",
                              "start": "0x80003114", "end": "0x80003120"}]
        manifest["units"].append(other)
        with self.assertRaisesRegex(ValueError, "overlap"):
            self.load(manifest)
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["sections"][0]["start"] = "0x8000311a"
        with self.assertRaisesRegex(ValueError, "0xXXXXXXXX"):
            self.load(manifest)

    def test_source_root_maps_units_to_relative_compile_paths(self):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["source"] = "src/Common/Lib/unit.c"
        manifest["profiles"]["library"]["source_root"] = {
            "directory": "src", "file_prefix": "../../../Source", "evidence": "target path strings"}
        units, _, _ = self.load(manifest)
        self.assertEqual(units[0]["compile_path"], "../../../Source/Common/Lib/unit.c")
        for prefix in ("Source", "../Source/Extra", "../../x/Source", "/abs/Source", "../../"):
            bad = copy.deepcopy(manifest)
            bad["profiles"]["library"]["source_root"]["file_prefix"] = prefix
            with self.subTest(prefix=prefix), self.assertRaisesRegex(ValueError, "file_prefix"):
                self.load(bad)
        bad = copy.deepcopy(manifest)
        bad["units"][0]["source"] = "other/unit.c"
        with self.assertRaisesRegex(ValueError, "outside its profile's source root"):
            self.load(bad)
        bad = copy.deepcopy(manifest)
        del bad["profiles"]["library"]["source_root"]["evidence"]
        with self.assertRaisesRegex(ValueError, "evidence"):
            self.load(bad)

    def test_staged_compile_directory_reaches_repository_source(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            (root / "src/Common").mkdir(parents=True)
            (root / "src/Common/unit.c").write_text("int unit;\n")
            (root / "include").mkdir()
            (root / "include/unit.h").write_text("extern int unit;\n")
            unit = {"profile": "library", "path": root / "src/Common/unit.c",
                    "source": "src/Common/unit.c", "compile_path": "../../../Source/Common/unit.c",
                    "source_root": {"directory": "src", "file_prefix": "../../../Source",
                                    "evidence": "x"}}
            with patch.object(sb, "ROOT", root), patch.object(sb, "BUILD", root / "build/source"):
                workdir = sb.stage(unit)
                self.assertEqual(workdir.relative_to(root / "build/source/stage/library"),
                                 Path("level1/level2/level3"))
                depfile = root / "unit.d"
                depfile.write_text(f"unit.o: ../../../Source/Common/unit.c \\\n {root}/include/unit.h\n")
                self.assertEqual(sorted(sb.dependencies(depfile, workdir)),
                                 ["include/unit.h", "src/Common/unit.c"])
                unit["compile_path"] = "../../../Source/Common/other.c"
                with self.assertRaisesRegex(RuntimeError, "does not reach"):
                    sb.stage(unit)

    def test_manifest_identity_and_paths(self):
        with self.assertRaisesRegex(ValueError, "pinned compiler"):
            sb.load_manifest(self.manifest, self.sections, "3.9.4")
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["source"] = "../outside.c"
        with self.assertRaisesRegex(ValueError, "relative repository path"):
            self.load(manifest)
        manifest = copy.deepcopy(self.manifest)
        manifest["externals"] = {"fn_80003104": {"address": "0x80003104", "evidence": "x"}}
        with self.assertRaisesRegex(ValueError, "non-neutral"):
            self.load(manifest)


class Placement(Fixture):
    def objects(self, text_size=8, rodata_size=4, symbols=None, extra=()):
        symbols = symbols if symbols is not None else [
            {"name": "Unit_Function", "value": 0, "shndx": 1, "type": 2},
            {"name": "fn_80003104", "value": 0, "shndx": 0},
            {"name": "lbl_80005010", "value": 0, "shndx": 0}]
        return {"src/unit.c": compiled([text(text_size), rodata(rodata_size), *extra], symbols)}

    def test_original_pieces_surround_units_and_define_externals(self):
        pieces, defined, resolved = self.plan(self.objects())
        layout = [(hex(p["start"]), hex(p["end"]), p.get("unit")) for p in pieces[".init"]]
        self.assertEqual(layout, [("0x80003100", "0x80003110", None),
                                  ("0x80003110", "0x80003118", "src/unit.c"),
                                  ("0x80003118", "0x80003140", None)])
        self.assertEqual(pieces[".init"][0]["symbols"], [{"name": "fn_80003104", "value": 4}])
        self.assertEqual(pieces[".bss"][0]["symbols"], [{"name": "lbl_80005010", "value": 0x10}])
        self.assertEqual(defined, {"Unit_Function": (0x80003110, "src/unit.c")})
        self.assertEqual(resolved, {"fn_80003104": 0x80003104, "lbl_80005010": 0x80005010})

    def test_alignment_padding_gets_no_original_bytes_piece(self):
        # The linker pads before a unit's aligned data range, so plan() leaves the gap empty; a gap
        # that holds a recorded object keeps its original-bytes piece.
        manifest = copy.deepcopy(self.manifest)
        manifest["units"] += [
            {"source": "src/a.c", "profile": "library", "evidence": "unit locator",
             "sections": [{"section": ".bss", "placement": ".bss", "start": "0x80005000", "end": "0x80005006"}]},
            {"source": "src/b.c", "profile": "library", "evidence": "unit locator",
             "sections": [{"section": ".bss", "placement": ".bss", "start": "0x80005008", "end": "0x80005010"}]}]
        objects = dict(self.objects(), **{"src/a.c": compiled([bss(6)], []), "src/b.c": compiled([bss(8, 8)], [])})
        units, externals, _ = self.load(manifest)
        pieces, _, _ = sb.plan(self.sections, units, objects, externals)
        self.assertEqual([(hex(p["start"]), p.get("unit")) for p in pieces[".bss"]],
                         [("0x80005000", "src/a.c"), ("0x80005008", "src/b.c"), ("0x80005010", None)])
        # A storage extent before the gap keeps its original-bytes piece, which ends at the gap.
        stored = copy.deepcopy(manifest)
        stored["units"][1]["sections"][0]["end"] = "0x80005004"
        stored["units"][1]["storage"] = [{"symbol": "gFlag", "start": "0x80005004", "end": "0x80005006"}]
        # The link object common_object derives no longer holds the COMMON symbol.
        storage_objects = dict(objects, **{"src/a.c": compiled([bss(4)], [])})
        units, externals, _ = self.load(stored)
        pieces, _, _ = sb.plan(self.sections, units, storage_objects, externals)
        self.assertEqual([(hex(p["start"]), hex(p["end"]), p.get("unit")) for p in pieces[".bss"]],
                         [("0x80005000", "0x80005004", "src/a.c"), ("0x80005004", "0x80005006", None),
                          ("0x80005008", "0x80005010", "src/b.c"), ("0x80005010", "0x80005040", None)])
        units, externals, _ = self.load(manifest)
        pieces, _, _ = sb.plan(self.sections, units, objects, externals, [(0x80005006, 0x80005008)])
        self.assertEqual([(hex(p["start"]), p.get("unit")) for p in pieces[".bss"]],
                         [("0x80005000", "src/a.c"), ("0x80005006", None), ("0x80005008", "src/b.c"),
                          ("0x80005010", None)])

    def test_compiled_sizes_must_equal_configured_ranges(self):
        with self.assertRaisesRegex(ValueError, "compiled .text is 0xc bytes"):
            self.plan(self.objects(text_size=12))
        with self.assertRaisesRegex(ValueError, "compiled .rodata"):
            self.plan(self.objects(rodata_size=8))

    def test_every_allocated_section_needs_a_range(self):
        data = {"name": ".data", "type": sb.SHT_PROGBITS, "flags": sb.SHF_ALLOC | sb.SHF_WRITE,
                "size": 4, "align": 4, "data": bytes(4)}
        with self.assertRaisesRegex(ValueError, "no configured range"):
            self.plan(self.objects(extra=[data]))
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["sections"].append(
            {"section": ".sdata", "placement": ".data2", "start": "0x80004010", "end": "0x80004014"})
        with self.assertRaisesRegex(ValueError, "was not produced"):
            self.plan(self.objects(), manifest)

    def test_section_kind_and_alignment(self):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["sections"][0].update(placement=".data2", start="0x80004000", end="0x80004008")
        with self.assertRaisesRegex(ValueError, "cannot be placed"):
            self.plan(self.objects(), manifest)
        with self.assertRaisesRegex(ValueError, "alignment"):
            self.plan({"src/unit.c": compiled([text(8, align=32), rodata(4)], [])})

    def test_bss_inside_initialized_data_needs_zero_target_bytes(self):
        # A unit's own .bss placed in an initialized-data section: the linker allocates it there as
        # zero bytes, so it is accepted only over zero target bytes, and placed as the unit's piece.
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["sections"].append(
            {"section": ".bss", "placement": ".data2", "start": "0x80004010", "end": "0x80004018"})
        objects = {"src/unit.c": compiled([text(8), rodata(4), bss(8, 8)], [])}
        with self.assertRaisesRegex(ValueError, "needs zero target bytes"):
            self.plan(objects, manifest)
        binary = bytearray(self.binary)
        binary[0x150:0x158] = bytes(8)  # .data2 0x80004010-0x80004018
        self.sections = sb.target_sections(bytes(binary), TARGET, {})
        pieces, _, _ = self.plan(objects, manifest)
        self.assertEqual([(hex(p["start"]), hex(p["end"]), p.get("unit")) for p in pieces[".data2"]],
                         [("0x80004000", "0x80004008", None), ("0x80004008", "0x8000400c", "src/unit.c"),
                          ("0x8000400c", "0x80004010", None), ("0x80004010", "0x80004018", "src/unit.c"),
                          ("0x80004018", "0x80004020", None)])
        self.assertTrue(pieces[".data2"][3]["entry"]["uninitialized"])
        # Only an uninitialized .bss (or .bss.<name>) qualifies, never small data or code.
        for section in (bss(8, 8, ".sbss"), dict(bss(8, 8), flags=sb.SHF_ALLOC)):
            renamed = copy.deepcopy(manifest)
            renamed["units"][0]["sections"][-1]["section"] = section["name"]
            with self.subTest(section=section), self.assertRaisesRegex(ValueError, "cannot be placed"):
                self.plan({"src/unit.c": compiled([text(8), rodata(4), section], [])}, renamed)
        named = copy.deepcopy(manifest)
        named["units"][0]["sections"][-1]["section"] = ".bss.gState"
        self.plan({"src/unit.c": compiled([text(8), rodata(4), bss(8, 8, ".bss.gState")], [])}, named)
        # Initialized data still cannot go to an uninitialized section.
        data = {"name": ".data", "type": sb.SHT_PROGBITS, "flags": sb.SHF_ALLOC | sb.SHF_WRITE,
                "size": 8, "align": 8, "data": bytes(8)}
        placed = copy.deepcopy(self.manifest)
        placed["units"][0]["sections"].append(
            {"section": ".data", "placement": ".bss", "start": "0x80005010", "end": "0x80005018"})
        with self.assertRaisesRegex(ValueError, "cannot be placed"):
            self.plan({"src/unit.c": compiled([text(8), rodata(4), data], [])}, placed)

    def test_symbols_must_resolve_explicitly(self):
        with self.assertRaisesRegex(ValueError, "unresolved symbol Helper"):
            self.plan(self.objects(symbols=[{"name": "Helper", "value": 0, "shndx": 0}]))
        manifest = copy.deepcopy(self.manifest)
        manifest["externals"] = {"Helper": {"address": "0x80004004", "evidence": "name evidence"}}
        pieces, _, resolved = self.plan(
            self.objects(symbols=[{"name": "Helper", "value": 0, "shndx": 0}]), manifest)
        self.assertEqual(resolved, {"Helper": 0x80004004})
        self.assertEqual(pieces[".data2"][0]["symbols"], [{"name": "Helper", "value": 4}])

    def test_weak_inline_statics_may_repeat_across_units(self):
        # CodeWarrior emits a weak copy of an extern inline function's local static in every
        # including object; each copy stays in its own unit's data and takes no checked address.
        manifest = copy.deepcopy(self.manifest)
        manifest["units"].append({"source": "src/other.c", "profile": "library", "evidence": "unit locator",
                                  "sections": [{"section": ".rodata", "placement": ".data2",
                                                "start": "0x80004010", "end": "0x80004018"}]})
        name = "_half$localstatic0$sqrtf__Ff"

        def weak(shndx, size=4, bind=sb.STB_WEAK):
            return {"name": name, "value": 0, "size": size, "shndx": shndx, "type": 1, "bind": bind}
        own = [{"name": "Unit_Function", "value": 0, "shndx": 1, "type": 2}]
        objects = {"src/unit.c": compiled([text(8), rodata(4)], own + [weak(2)]),
                   "src/other.c": compiled([rodata(8)], [weak(1)])}
        _, defined, _ = self.plan(objects, manifest)
        self.assertEqual(defined, {"Unit_Function": (0x80003110, "src/unit.c")})
        cases = [({"src/other.c": compiled([rodata(8)], [weak(1, size=8)])}, "copies of different sizes"),
                 ({"src/other.c": compiled([rodata(8)], [weak(1, bind=sb.STB_GLOBAL)])}, "also defined elsewhere"),
                 ({"src/unit.c": compiled([text(8), rodata(4)], own + [dict(weak(0), size=0, type=0)])},
                  "references weak inline static"),
                 ({"src/unit.c": compiled([text(8), rodata(4)], own + [weak(2, bind=sb.STB_GLOBAL)]),
                   "src/other.c": compiled([rodata(8)], [weak(1, bind=sb.STB_GLOBAL)])}, "already defined elsewhere")]
        for change, message in cases:
            with self.subTest(message=message), self.assertRaisesRegex(ValueError, message):
                self.plan(dict(objects, **change), manifest)
        # Only CodeWarrior's local-static names qualify: another weak object still has one address.
        other = "gSharedTable"
        objects = {"src/unit.c": compiled([text(8), rodata(4)], own + [dict(weak(2), name=other)]),
                   "src/other.c": compiled([rodata(8)], [dict(weak(1), name=other)])}
        with self.assertRaisesRegex(ValueError, "already defined elsewhere"):
            self.plan(objects, manifest)

    def test_references_cannot_bypass_a_source_unit(self):
        with self.assertRaisesRegex(ValueError, "inside source unit"):
            self.plan(self.objects(symbols=[{"name": "fn_80003114", "value": 0, "shndx": 0}]))
        with self.assertRaisesRegex(ValueError, "outside the executable"):
            self.plan(self.objects(symbols=[{"name": "lbl_80004800", "value": 0, "shndx": 0}]))
        # Only a configured external before or past the whole image may be linker-defined (absolute).
        manifest = copy.deepcopy(self.manifest)
        manifest["externals"] = {"_stack_addr": {"address": "0x80006000", "evidence": "x"},
                                 "_low": {"address": "0x80000010", "evidence": "x"},
                                 "Gap": {"address": "0x80004800", "evidence": "x"}}
        _, _, resolved = self.plan(self.objects(symbols=[{"name": "_stack_addr", "value": 0, "shndx": 0}]),
                                   manifest)
        self.assertEqual(resolved["_stack_addr"], 0x80006000)
        _, _, resolved = self.plan(self.objects(symbols=[{"name": "_low", "value": 0, "shndx": 0}]), manifest)
        self.assertEqual(resolved["_low"], 0x80000010)
        self.assertIn("_stack_addr = 0x80006000;",
                      sb.link_script(TARGET, self.sections, {s["name"]: [] for s in self.sections},
                                     {"_stack_addr": 0x80006000}))
        for name in ("Gap", "lbl_80006000"):
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, "outside the executable"):
                self.plan(self.objects(symbols=[{"name": name, "value": 0, "shndx": 0}]), manifest)
        # A section's end address is still attributable to its final original piece.
        pieces, _, _ = self.plan(self.objects(symbols=[{"name": "lbl_80004020", "value": 0, "shndx": 0}]))
        self.assertEqual(pieces[".data2"][-1]["symbols"], [{"name": "lbl_80004020", "value": 0x14}])

    def test_linker_section_bounds_are_absolute_even_at_a_source_unit(self):
        # SN's _f_<section>/_e_<section> bounds own no bytes, so one may equal a unit's first byte;
        # any other external there still has to name that unit's own symbol.
        manifest = copy.deepcopy(self.manifest)
        manifest["externals"] = {"_e_init": {"address": "0x80003110", "evidence": "x"},
                                 "_f_init": {"address": "0x80003100", "evidence": "x"},
                                 "Inside": {"address": "0x80003110", "evidence": "x"}}
        pieces, _, resolved = self.plan(self.objects(symbols=[{"name": "_e_init", "value": 0, "shndx": 0},
                                                              {"name": "_f_init", "value": 0, "shndx": 0}]),
                                        manifest)
        self.assertEqual((resolved["_e_init"], resolved["_f_init"]), (0x80003110, 0x80003100))
        self.assertFalse(any(s["name"] in ("_e_init", "_f_init")
                             for p in pieces[".init"] for s in p.get("symbols", ())))
        with self.assertRaisesRegex(ValueError, "inside source unit"):
            self.plan(self.objects(symbols=[{"name": "Inside", "value": 0, "shndx": 0}]), manifest)

    def test_only_real_section_bounds_are_linker_absolute(self):
        # A bound must name a target section: _f_ exactly at its start, _e_ after it and at most at its end.
        for name, value in (("_e_anything", "0x80003114"), ("_f_bogus", "0x80004010"),
                            ("_f_init", "0x80003110"), ("_e_bss", "0x80005000"), ("_e_bss", "0x80005044"),
                            ("_f_data2", "0x80004004")):
            manifest = copy.deepcopy(self.manifest)
            manifest["externals"] = {name: {"address": value, "evidence": "x"}}
            with self.subTest(name=name, value=value), \
                    self.assertRaisesRegex(ValueError, "not a bound of a target section"):
                self.plan(self.objects(symbols=[{"name": name, "value": 0, "shndx": 0}]), manifest)
        self.assertTrue(sb.linker_bound("_e_bss", 0x80005040, self.sections))
        self.assertFalse(sb.linker_bound("Helper", 0x80005000, self.sections))

    def test_start_up_code_may_define_the_entry_symbol(self):
        symbols = [{"name": "__start", "value": 0, "shndx": 1, "type": 2},
                   {"name": "_SDA_BASE_", "value": 0, "shndx": 0}]
        _, defined, resolved = self.plan(self.objects(symbols=symbols))
        self.assertEqual(defined["__start"], (0x80003110, "src/unit.c"))
        self.assertNotIn("_SDA_BASE_", resolved)
        script = sb.link_script(TARGET, self.sections, {s["name"]: [] for s in self.sections},
                                entry_defined=True)
        self.assertNotIn("__start =", script)
        self.assertIn("ENTRY(__start)", script)
        self.assertIn("_SDA_BASE_ = 0x80008000;", script)
        with self.assertRaisesRegex(ValueError, "already defined"):
            self.plan(self.objects(symbols=[{"name": "_SDA_BASE_", "value": 0, "shndx": 1, "type": 2}]))
        # A unit-defined entry symbol must sit at the target's entry address.
        self.assertTrue(sb.check_entry({"__start": (0x80003100, "src/unit.c")}, TARGET))
        self.assertFalse(sb.check_entry({}, TARGET))
        with self.assertRaisesRegex(ValueError, "not at the entry"):
            sb.check_entry(defined, TARGET)

    def test_definitions_cannot_collide_or_misstate_addresses(self):
        with self.assertRaisesRegex(ValueError, "neutral label fn_80003100"):
            self.plan(self.objects(symbols=[{"name": "fn_80003100", "value": 0, "shndx": 1}]))
        manifest = copy.deepcopy(self.manifest)
        manifest["externals"] = {"Unit_Function": {"address": "0x80003104", "evidence": "x"}}
        with self.assertRaisesRegex(ValueError, "already defined"):
            self.plan(self.objects(), manifest)
        with self.assertRaisesRegex(ValueError, "already defined"):
            self.plan(self.objects(symbols=[{"name": "_SDA_BASE_", "value": 0, "shndx": 1}]))
        with self.assertRaisesRegex(ValueError, "common symbol"):
            self.plan(self.objects(symbols=[{"name": "shared", "value": 4, "shndx": sb.SHN_COMMON}]))

    def test_link_script_and_object_names(self):
        pieces, _, _ = self.plan(self.objects())
        for name, items in pieces.items():
            for index, piece in enumerate(items):
                piece["object"] = Path(f"/build/{name.strip('.')}_{index}.o")
                piece["input"] = name
        script = sb.link_script(TARGET, self.sections, pieces)
        self.assertIn(".init 0x80003100 : { *init_0.o(.init) *init_1.o(.init) *init_2.o(.init) }", script)
        with self.assertRaisesRegex(ValueError, "ambiguous"):
            sb.check_basenames([Path("a/unit.o"), Path("b/myunit.o")])
        with self.assertRaisesRegex(ValueError, "not safe"):
            sb.check_basenames([Path("a/unit (1).o")])


def with_relocations(path, target, entries):
    """Append one SHT_RELA section for section `target` to an object from sb.write_object;
    entries are (offset, symbol index, type, addend)."""
    data = bytearray(Path(path).read_bytes())
    shoff = struct.unpack_from(">I", data, 32)[0]
    count = struct.unpack_from(">H", data, 48)[0]
    headers = [bytes(data[shoff + index * 40:shoff + index * 40 + 40]) for index in range(count)]
    data = data[:shoff]
    symtab = next(index for index, header in enumerate(headers) if struct.unpack_from(">I", header, 4)[0] == 2)
    offset = len(data)
    data += b"".join(struct.pack(">IIi", at, index << 8 | kind, addend) for at, index, kind, addend in entries)
    headers.append(struct.pack(">IIIIIIIIII", 0, 4, 0, 0, offset, len(entries) * 12, symtab, target, 4, 12))
    struct.pack_into(">I", data, 32, len(data))
    struct.pack_into(">H", data, 48, len(headers))
    Path(path).write_bytes(bytes(data) + b"".join(headers))


def relocations(data):
    sections, symbols = sb.read_elf(data)
    return [(at, symbols[(info >> 8) - 1]["name"], info & 255, addend)
            for section in sections if section["type"] == 4
            for at, info, addend in struct.iter_unpack(">IIi", data[section["offset"]:
                                                                     section["offset"] + section["size"]])]


class FoldedDuplicates(Fixture):
    """Local duplicates the original linker folded into another file's identical copies."""

    # Object symbol indices: 0 null, 1 file, 2 and 3 the .text and .rodata section symbols.
    SYMBOLS = [{"name": "Unit_Function", "value": 0, "size": 4, "shndx": 1, "type": sb.STT_FUNC},
               {"name": "Destroy", "value": 4, "size": 4, "shndx": 1, "type": sb.STT_FUNC, "bind": sb.STB_LOCAL},
               {"name": "Table", "value": 0, "size": 4, "shndx": 2, "type": sb.STT_OBJECT, "bind": sb.STB_LOCAL}]

    def native(self, symbols=None, text_relocations=((0, 6, 6, 0),), rodata_relocations=((0, 5, 1, 0),)):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        path = Path(temporary.name) / "unit.o"
        sb.write_object(path, [dict(text(8), data=bytes(range(8))), rodata(4)],
                        self.SYMBOLS if symbols is None else symbols)
        with_relocations(path, 1, text_relocations)
        with_relocations(path, 2, rodata_relocations)
        return path.read_bytes(), Path(temporary.name) / "folded.o"

    def folded_manifest(self, symbols=None, evidence="linker evidence"):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["folded"] = {"symbols": {"Destroy": "0x80003124", "Table": "0x80004010"}
                                          if symbols is None else symbols,
                                          "evidence": evidence}
        return manifest

    def test_manifest_folds_need_evidence_and_foreign_addresses(self):
        units, _, _ = self.load(self.folded_manifest())
        self.assertEqual(units[0]["folded"], {"Destroy": 0x80003124, "Table": 0x80004010})
        self.assertIsNone(self.load()[0][0]["folded"])
        with self.assertRaisesRegex(ValueError, "symbols map and evidence"):
            self.load(self.folded_manifest(evidence=" "))
        with self.assertRaisesRegex(ValueError, "symbols map and evidence"):
            self.load(self.folded_manifest(symbols={}))
        with self.assertRaisesRegex(ValueError, "descriptive name"):
            self.load(self.folded_manifest(symbols={"fn_80003124": "0x80003124"}))
        with self.assertRaisesRegex(ValueError, "the unit's own range"):
            self.load(self.folded_manifest(symbols={"Destroy": "0x80003114"}))
        with self.assertRaisesRegex(ValueError, "uppercase hexadecimal"):
            self.load(self.folded_manifest(symbols={"Destroy": "0x80003124a"}))

    def test_folding_unit_may_discard_nothing_else(self):
        # Roots that only make the linker drop folded bodies may list no other discarded function.
        roots = {"symbols": ["Unit_Function"], "discarded": [], "evidence": "linker evidence"}
        manifest = self.folded_manifest()
        manifest["units"][0]["link_roots"] = roots
        units, _, _ = self.load(manifest)
        self.assertEqual(units[0]["link_roots"]["discarded"], [])
        # Without folds an empty list is still refused.
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["link_roots"] = roots
        with self.assertRaisesRegex(ValueError, "a list of the discarded functions"):
            self.load(manifest)

    def test_only_relocations_to_folded_symbols_change(self):
        native, output = self.native()
        folds = sb.fold_object(native, {"Destroy": 0x80003124, "Table": 0x80004010}, output)
        self.assertEqual({name: (symbol["value"], section["name"]) for name, (symbol, section) in folds.items()},
                         {"Destroy": (4, ".text"), "Table": (0, ".rodata")})
        derived = output.read_bytes()
        self.assertEqual(relocations(derived), [(0, "__folded_Table", 6, 0), (0, "__folded_Destroy", 1, 0)])
        sections, symbols = sb.read_elf(derived)
        before_sections, before_symbols = sb.read_elf(native)
        self.assertEqual([s.get("data") for s in sections], [s.get("data") for s in before_sections])
        self.assertEqual(symbols[:len(before_symbols)], before_symbols)
        self.assertEqual([(s["name"], s["bind"], s["shndx"]) for s in symbols[len(before_symbols):]],
                         [("__folded_Destroy", sb.STB_GLOBAL, sb.SHN_UNDEF),
                          ("__folded_Table", sb.STB_GLOBAL, sb.SHN_UNDEF)])

    def test_folded_names_must_be_unique_definitions(self):
        native, output = self.native()
        with self.assertRaisesRegex(ValueError, "not one local or global function or object"):
            sb.fold_object(native, {"Missing": 0x80003124}, output)
        twice = self.SYMBOLS + [dict(self.SYMBOLS[1], value=0)]
        with self.assertRaisesRegex(ValueError, "not one local or global function or object"):
            sb.fold_object(self.native(twice)[0], {"Destroy": 0x80003124}, output)
        # A function must be code and an object must be data.
        swapped = [self.SYMBOLS[0], dict(self.SYMBOLS[1], type=sb.STT_OBJECT), self.SYMBOLS[2]]
        with self.assertRaisesRegex(ValueError, "not one local or global function or object"):
            sb.fold_object(self.native(swapped)[0], {"Destroy": 0x80003124}, output)
        # A weak definition is neither a local nor a global duplicate.
        weak = [dict(self.SYMBOLS[0], bind=sb.STB_WEAK)] + self.SYMBOLS[1:]
        with self.assertRaisesRegex(ValueError, "not one local or global function or object"):
            sb.fold_object(self.native(weak)[0], {"Unit_Function": 0x80003124}, output)
        for name in ("__folded_Destroy", "__folded_copy_Destroy"):
            clash = self.SYMBOLS + [{"name": name, "value": 0, "shndx": 0}]
            with self.assertRaisesRegex(ValueError, "already a symbol"):
                sb.fold_object(self.native(clash)[0], {"Destroy": 0x80003124}, output)
        self.assertFalse(output.exists())

    def test_a_global_duplicate_is_renamed_and_its_references_name_the_global(self):
        # The .rodata word points to the global Unit_Function (symbol 4) and .text to Table.
        native, output = self.native(rodata_relocations=((0, 4, 1, 0),))
        folds = sb.fold_object(native, {"Unit_Function": 0x80003124, "Table": 0x80004010}, output)
        self.assertEqual({name: (symbol["name"], symbol["bind"]) for name, (symbol, _) in folds.items()},
                         {"Unit_Function": ("Unit_Function", sb.STB_GLOBAL), "Table": ("Table", sb.STB_LOCAL)})
        derived = output.read_bytes()
        self.assertEqual(relocations(derived), [(0, "__folded_Table", 6, 0), (0, "Unit_Function", 1, 0)])
        sections, symbols = sb.read_elf(derived)
        before_sections, before_symbols = sb.read_elf(native)
        self.assertEqual([s.get("data") for s in sections], [s.get("data") for s in before_sections])
        # Only the global definition's name changes; value, size, binding and section stay.
        self.assertEqual(symbols[3], dict(before_symbols[3], name="__folded_copy_Unit_Function"))
        self.assertEqual(symbols[:3] + symbols[4:len(before_symbols)], before_symbols[:3] + before_symbols[4:])
        self.assertEqual([(s["name"], s["bind"], s["shndx"]) for s in symbols[len(before_symbols):]],
                         [("Unit_Function", sb.STB_GLOBAL, sb.SHN_UNDEF),
                          ("__folded_Table", sb.STB_GLOBAL, sb.SHN_UNDEF)])

    def test_a_global_fold_records_its_renamed_body_for_retention(self):
        native, output = self.native(rodata_relocations=((0, 4, 1, 0),))
        path = output.with_name("native.o")
        path.write_bytes(native)
        unit = {"source": "src/unit.c", "object": path, "folded": {"Unit_Function": 0x80003124},
                "link_roots": {"symbols": ["Other"], "discarded": []}}
        sb.link_object(unit)
        self.assertEqual(unit["global_folds"], {"Unit_Function": 0x80003124})
        sb.check_retention(unit, {"Other", "Destroy", "__folded_copy_Unit_Function"}, {"Other", "Destroy"})
        with self.assertRaisesRegex(ValueError, "retained a folded function"):
            sb.check_retention(unit, {"Other", "__folded_copy_Unit_Function"},
                               {"Other", "__folded_copy_Unit_Function"})
        # A holdouts unit folds only local duplicates.
        held = dict(unit, holdouts=[{"symbol": "x", "start": 0, "end": 4}])
        with self.assertRaisesRegex(ValueError, "may fold only local duplicates"):
            sb.link_object(held)

    def test_references_by_section_or_alias_are_ambiguous(self):
        native, output = self.native(rodata_relocations=((0, 2, 1, 4),))
        with self.assertRaisesRegex(ValueError, "through another symbol"):
            sb.fold_object(native, {"Destroy": 0x80003124}, output)
        # So does a named symbol whose addend reaches into the folded extent.
        with self.assertRaisesRegex(ValueError, "through another symbol"):
            sb.fold_object(self.native(rodata_relocations=((0, 4, 1, 6),))[0], {"Destroy": 0x80003124}, output)
        sb.fold_object(self.native(rodata_relocations=((0, 4, 1, 0),))[0], {"Destroy": 0x80003124}, output)
        # The same section relocation outside the folded extent is unaffected.
        sb.fold_object(self.native(rodata_relocations=((0, 2, 1, 0),))[0], {"Destroy": 0x80003124}, output)
        # A branch inside the folded function to its own body goes with the body; the same
        # section reference from another function still fails.
        sb.fold_object(self.native(text_relocations=((4, 2, 11, 6),))[0], {"Destroy": 0x80003124}, output)
        with self.assertRaisesRegex(ValueError, "through another symbol"):
            sb.fold_object(self.native(text_relocations=((0, 2, 11, 6),))[0], {"Destroy": 0x80003124}, output)
        alias = self.SYMBOLS + [{"name": "Alias", "value": 6, "size": 0, "shndx": 1, "bind": sb.STB_LOCAL}]
        with self.assertRaisesRegex(ValueError, "aliases a folded symbol"):
            sb.fold_object(self.native(alias)[0], {"Destroy": 0x80003124}, output)

    def test_folded_functions_must_leave_the_retained_layout(self):
        unit = {"source": "src/unit.c", "folded": {"Destroy": 0x80003124},
                "link_roots": {"symbols": ["Unit_Function"], "discarded": ["Unused"]}}
        native = {"Unit_Function", "Destroy", "Unused"}
        sb.check_retention(unit, native, {"Unit_Function"})
        with self.assertRaisesRegex(ValueError, "retained a folded function"):
            sb.check_retention(unit, native, {"Unit_Function", "Destroy"})
        # A folded function is not a discarded one, and every other dropped function is listed.
        for discarded in (["Unused", "Destroy"], ["Destroy"]):
            with self.assertRaisesRegex(ValueError, "discarded functions differ"):
                sb.check_retention(dict(unit, link_roots={"symbols": [], "discarded": discarded}),
                                   native, {"Unit_Function"})
        with self.assertRaisesRegex(ValueError, "discarded functions differ"):
            sb.check_retention(unit, native, {"Unit_Function", "Unused"})

    def test_folded_function_needs_link_roots(self):
        native, output = self.native()
        path = output.with_name("native.o")
        path.write_bytes(native)
        unit = {"source": "src/unit.c", "object": path, "link_roots": None,
                "folded": {"Destroy": 0x80003124, "Table": 0x80004010}}
        with self.assertRaisesRegex(ValueError, "folded function needs link_roots"):
            sb.link_object(unit)
        # Folding only an object needs no retention link; the native object stays untouched.
        unit["folded"] = {"Table": 0x80004010}
        sb.link_object(unit)
        self.assertEqual(unit["link_object"], path.with_suffix(".folded.o"))
        self.assertEqual(unit["link_object_sha256"], sb.sha256(unit["link_object"]))
        self.assertEqual(path.read_bytes(), native)
        unit["folded"] = None
        sb.link_object(unit)
        self.assertEqual((unit["link_object"], unit["folds"]), (path, {}))

    def test_folded_references_resolve_to_their_configured_address(self):
        symbols = [{"name": "Unit_Function", "value": 0, "shndx": 1, "type": 2},
                   {"name": "__folded_Table", "value": 0, "shndx": 0}]
        objects = {"src/unit.c": compiled([text(8), rodata(4)], symbols)}
        pieces, _, resolved = self.plan(objects, self.folded_manifest())
        self.assertEqual(resolved, {"__folded_Table": 0x80004010})
        self.assertEqual(pieces[".data2"][-1]["symbols"], [{"name": "__folded_Table", "value": 4}])
        # Without the fold the name is unknown; a definition elsewhere makes it ambiguous.
        with self.assertRaisesRegex(ValueError, "unresolved symbol __folded_Table"):
            self.plan(objects)
        manifest = self.folded_manifest()
        manifest["externals"] = {"__folded_Table": {"address": "0x80004010", "evidence": "x"}}
        with self.assertRaisesRegex(ValueError, "folded reference __folded_Table is ambiguous"):
            self.plan(objects, manifest)

    def test_folded_object_copy_must_equal_the_target_bytes(self):
        units, _, _ = self.load(self.folded_manifest(symbols={"Table": "0x80003120"}))
        unit = units[0]
        unit["folds"] = {"Table": ({"type": sb.STT_OBJECT, "value": 0, "size": 4}, {"name": ".rodata"})}
        # The copy at 0x80004008 holds 0x88-0x8B; the target holds 0x20-0x23 at 0x80003120.
        with self.assertRaisesRegex(ValueError, "folded object Table at 0x80004008 differs"):
            sb.check_folded_objects(unit, self.binary, self.binary)
        binary = bytearray(self.binary)
        binary[0x120:0x124] = bytes(range(0x88, 0x8C))
        sb.check_folded_objects(unit, bytes(binary), bytes(binary))


class CommonStorage(Fixture):
    """COMMON symbols that an evidenced storage map places at their target addresses."""

    COMMON = [{"name": "Unit_Function", "value": 0, "shndx": 1, "type": sb.STT_FUNC, "size": 8},
              {"name": "g_Shared", "value": 4, "size": 8, "shndx": sb.SHN_COMMON},
              {"name": "g_Flag", "value": 4, "size": 4, "shndx": sb.SHN_COMMON}]

    def storage_manifest(self, rows=None):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["storage"] = rows if rows is not None else [
            {"symbol": "g_Shared", "start": "0x80005010", "end": "0x80005018"},
            {"symbol": "g_Flag", "start": "0x80005020", "end": "0x80005024"}]
        return manifest

    def objects(self, symbols=None):
        return {"src/unit.c": compiled([text(8), rodata(4)], symbols if symbols is not None else self.COMMON)}

    def storage(self, manifest=None):
        return self.load(manifest or self.storage_manifest())[0][0]["storage"]

    def common_object(self, storage, symbols=None):
        """Derive the link object of a synthetic native object; return (native, derived) symbols."""
        with tempfile.TemporaryDirectory() as temporary:
            native = Path(temporary) / "unit.o"
            sb.write_object(native, [text(8), rodata(4)], symbols if symbols is not None else self.COMMON)
            derived = Path(temporary) / "unit.common.o"
            sb.common_object(native.read_bytes(), storage, derived, "src/unit.c")
            return sb.read_elf(native.read_bytes())[1], sb.read_elf(derived.read_bytes())[1], \
                native.read_bytes(), derived.read_bytes()

    def test_without_a_map_a_common_symbol_fails(self):
        units, _, _ = self.load()
        self.assertIsNone(units[0]["storage"])
        with self.assertRaisesRegex(ValueError, "common symbol g_Shared has no placement"):
            self.plan(self.objects())
        # A map that leaves one COMMON symbol out still fails for that symbol.
        storage = self.storage(self.storage_manifest([{"symbol": "g_Shared", "start": "0x80005010",
                                                       "end": "0x80005018"}]))
        with self.assertRaisesRegex(ValueError, "common symbol g_Flag has no placement"):
            self.common_object(storage)

    def test_mapped_common_symbols_become_undefined_references_only(self):
        native, derived, native_bytes, derived_bytes = self.common_object(self.storage())
        self.assertEqual([(s["name"], s["shndx"], s["value"], s["size"]) for s in derived if s["name"].startswith("g_")],
                         [("g_Shared", sb.SHN_UNDEF, 0, 0), ("g_Flag", sb.SHN_UNDEF, 0, 0)])
        self.assertEqual([s for s in native if not s["name"].startswith("g_")],
                         [s for s in derived if not s["name"].startswith("g_")])
        # Only the two symbol table entries differ; section headers and contents are the same bytes.
        self.assertEqual(sb.read_elf(native_bytes)[0], sb.read_elf(derived_bytes)[0])
        table = next(s for s in sb.read_elf(native_bytes)[0] if s["type"] == sb.SHT_SYMTAB)
        changed = {(at - table["offset"]) // 16 for at, (a, b) in enumerate(zip(native_bytes, derived_bytes)) if a != b}
        self.assertEqual(len(native_bytes), len(derived_bytes))
        self.assertEqual(changed, {index for index, s in enumerate(native, 1) if s["name"].startswith("g_")})

    def test_map_must_agree_with_the_compiled_common_symbols(self):
        cases = [
            ("differs from its compiled COMMON size", [{"symbol": "g_Shared", "start": "0x80005010", "end": "0x80005014"},
                                                      {"symbol": "g_Flag", "start": "0x80005020", "end": "0x80005024"}]),
            ("differs from its compiled COMMON size", [{"symbol": "g_Shared", "start": "0x80005012", "end": "0x8000501A"},
                                                      {"symbol": "g_Flag", "start": "0x80005020", "end": "0x80005024"}]),
            ("not a compiled COMMON symbol", [{"symbol": "g_Shared", "start": "0x80005010", "end": "0x80005018"},
                                             {"symbol": "g_Flag", "start": "0x80005020", "end": "0x80005024"},
                                             {"symbol": "g_Other", "start": "0x80005030", "end": "0x80005034"}]),
        ]
        for message, rows in cases:
            with self.subTest(message=message), self.assertRaisesRegex(ValueError, message):
                self.common_object(self.storage(self.storage_manifest(rows)))

    def test_mapped_symbols_are_defined_by_the_original_piece_that_holds_them(self):
        undefined = [self.COMMON[0], {"name": "g_Shared", "value": 0, "shndx": 0}, {"name": "g_Flag", "value": 0, "shndx": 0}]
        pieces, defined, resolved = self.plan(self.objects(undefined), self.storage_manifest())
        self.assertEqual(defined["g_Shared"], (0x80005010, "src/unit.c"))
        self.assertEqual(defined["g_Flag"], (0x80005020, "src/unit.c"))
        self.assertEqual(pieces[".bss"], [{"start": 0x80005000, "end": 0x80005040, "symbols": [
            {"name": "g_Shared", "value": 0x10}, {"name": "g_Flag", "value": 0x20}]}])
        self.assertEqual(resolved, {})
        # Without the map the same references are unresolved.
        with self.assertRaisesRegex(ValueError, "unresolved symbol g_Shared"):
            self.plan(self.objects(undefined))
        # Another unit's reference resolves to the definition, not to an external.
        manifest = self.storage_manifest()
        manifest["units"].append({"source": "src/other.c", "profile": "library", "evidence": "x", "sections": [
            {"section": ".text", "placement": ".init", "start": "0x80003120", "end": "0x80003128"}]})
        objects = self.objects(undefined)
        objects["src/other.c"] = compiled([text(8)], [{"name": "g_Flag", "value": 0, "shndx": 0}])
        _, _, resolved = self.plan(objects, manifest)
        self.assertNotIn("g_Flag", resolved)
        # A mapped name cannot also be an external or another definition.
        manifest = self.storage_manifest()
        manifest["externals"] = {"g_Flag": {"address": "0x80005020", "evidence": "x"}}
        with self.assertRaisesRegex(ValueError, "already defined"):
            self.plan(self.objects(undefined), manifest)
        clash = undefined[:2] + [{"name": "g_Flag", "value": 0, "shndx": 2}]
        with self.assertRaisesRegex(ValueError, "already defined"):
            self.plan(self.objects(clash), self.storage_manifest())

    def test_map_rows_are_checked_when_the_manifest_loads(self):
        cases = [
            ("rows need symbol, start and end",[{"symbol": "g_Shared", "start": "0x80005010"}]),
            ("compiled COMMON or file-static name", [{"symbol": "lbl_80005010", "start": "0x80005010", "end": "0x80005018"}]),
            ("duplicate storage symbol", [{"symbol": "g_Shared", "start": "0x80005010", "end": "0x80005018"},
                                          {"symbol": "g_Shared", "start": "0x80005020", "end": "0x80005028"}]),
            ("not inside one data section", [{"symbol": "g_Shared", "start": "0x80003120", "end": "0x80003128"}]),
            ("overlap", [{"symbol": "g_Shared", "start": "0x80004008", "end": "0x80004010"}]),
            ("overlap", [{"symbol": "g_Shared", "start": "0x80005010", "end": "0x80005018"},
                         {"symbol": "g_Flag", "start": "0x80005014", "end": "0x80005018"}]),
            ("must list", []),
        ]
        for message, rows in cases:
            with self.subTest(rows=rows), self.assertRaisesRegex(ValueError, message):
                self.load(self.storage_manifest(rows))

    def test_storage_needs_exact_evidence_and_zero_target_bytes(self):
        units, _, _ = self.load(self.storage_manifest())
        evidence = {(0x80005010, 0x80005018), (0x80005020, 0x80005024)}
        sb.check_storage(units, evidence, self.sections)
        with self.assertRaisesRegex(ValueError, "storage g_Flag 0x80005020-0x80005024 does not equal an evidence"):
            sb.check_storage(units, {(0x80005010, 0x80005018)}, self.sections)
        # Storage in a loaded data section must hold zeros there in the target.
        units, _, _ = self.load(self.storage_manifest([{"symbol": "g_Flag", "start": "0x80004010", "end": "0x80004014"}]))
        with self.assertRaisesRegex(ValueError, "is not zero in the target"):
            sb.check_storage(units, {(0x80004010, 0x80004014)}, self.sections)
        binary = bytearray(self.binary)
        binary[0x150:0x154] = bytes(4)  # .data2 0x80004010-0x80004014
        sb.check_storage(units, {(0x80004010, 0x80004014)}, sb.target_sections(bytes(binary), TARGET, {}))


def bss(size, align=4, name=".bss"):
    return {"name": name, "type": sb.SHT_NOBITS, "flags": sb.SHF_ALLOC | sb.SHF_WRITE, "size": size, "align": align}


class FileStaticStorage(Fixture):
    """File statics of an uninitialized section that the storage map places one by one, where the
    target interleaves them with other storage (owner ruling of 2026-11-20 on #1368, q1 and q5)."""

    # write_object's symbol indices: 1 the file, 2-4 the section symbols of .text, .rodata and
    # .bss (section indices 1-3), then these from 5.
    STATICS = [{"name": "Unit_Function", "value": 0, "shndx": 1, "type": sb.STT_FUNC, "size": 8},
               {"name": "s_First", "value": 0, "size": 4, "shndx": 3, "bind": sb.STB_LOCAL},
               {"name": "s_Second", "value": 4, "size": 4, "shndx": 3, "bind": sb.STB_LOCAL,
                "type": sb.STT_OBJECT}]
    ROWS = [{"symbol": "s_First", "start": "0x80005010", "end": "0x80005014"},
            {"symbol": "s_Second", "start": "0x80005024", "end": "0x80005028"}]
    # SDA21 references: s_First, s_Second + 2 and the section symbol + 4 (inside s_Second).
    RELOCATIONS = [(0, 6, 109, 0), (4, 7, 109, 2), (6, 4, 109, 4)]

    def storage_manifest(self, rows=None):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["storage"] = copy.deepcopy(rows if rows is not None else self.ROWS)
        return manifest

    def storage(self, rows=None):
        return self.load(self.storage_manifest(rows))[0][0]["storage"]

    def derive(self, storage=None, symbols=None, relocations=None, section=None, relocation_type=4):
        """Derive the link object; return (native bytes, derived bytes, statics map)."""
        with tempfile.TemporaryDirectory() as temporary:
            native = Path(temporary) / "unit.o"
            sb.write_object(native, [text(8), rodata(4), section or bss(8)],
                            symbols if symbols is not None else self.STATICS)
            with_relocations(native, 1, relocations if relocations is not None else self.RELOCATIONS)
            if relocation_type != 4:
                data = bytearray(native.read_bytes())
                shoff, count = struct.unpack_from(">I", data, 32)[0], struct.unpack_from(">H", data, 48)[0]
                struct.pack_into(">I", data, shoff + (count - 1) * 40 + 4, relocation_type)
                native.write_bytes(bytes(data))
            derived = Path(temporary) / "unit.common.o"
            statics = sb.common_object(native.read_bytes(), storage or self.storage(), derived, "src/unit.c")
            return native.read_bytes(), derived.read_bytes(), statics

    def test_mapped_statics_are_redirected_and_the_section_allocates_nothing(self):
        native, derived, statics = self.derive()
        self.assertEqual(statics, {"s_First": ".bss", "s_Second": ".bss"})
        self.assertEqual(relocations(derived), [(0, "__storage_80005010", 109, 0), (4, "__storage_80005024", 109, 2),
                                                (6, "__storage_80005024", 109, 0)])
        native_sections, native_symbols = sb.read_elf(native)
        sections, symbols = sb.read_elf(derived)
        self.assertEqual([(s["size"], s["align"]) for s in sections if s["name"] == ".bss"], [(0, 1)])
        self.assertEqual([(s["name"], s["data"]) for s in sections if s["type"] == sb.SHT_PROGBITS],
                         [(s["name"], s["data"]) for s in native_sections if s["type"] == sb.SHT_PROGBITS])
        mapped = {s["name"]: s for s in symbols if s["name"].startswith(("s_", "__storage_"))}
        self.assertEqual({name: (s["shndx"], s["value"], s["size"], s["bind"]) for name, s in mapped.items()},
                         {"s_First": (sb.SHN_ABS, 0x80005010, 4, sb.STB_LOCAL),
                          "s_Second": (sb.SHN_ABS, 0x80005024, 4, sb.STB_LOCAL),
                          "__storage_80005010": (sb.SHN_UNDEF, 0, 0, sb.STB_GLOBAL),
                          "__storage_80005024": (sb.SHN_UNDEF, 0, 0, sb.STB_GLOBAL)})
        self.assertEqual([s for s in symbols if s["name"] not in mapped],
                         [s for s in native_symbols if s["name"] not in mapped])
        # The map defines each static's reference at its target start in the original bytes;
        # the static's own name stays private to the unit.
        units, externals, _ = self.load(self.storage_manifest())
        units[0]["statics"] = statics
        pieces, defined, resolved = sb.plan(self.sections, units, {"src/unit.c": (sections, symbols)}, externals)
        self.assertEqual({name: value for name, value in defined.items() if name.startswith("__storage_")},
                         {"__storage_80005010": (0x80005010, "src/unit.c"),
                          "__storage_80005024": (0x80005024, "src/unit.c")})
        self.assertNotIn("s_First", defined)
        self.assertEqual(pieces[".bss"], [{"start": 0x80005000, "end": 0x80005040, "symbols": [
            {"name": "__storage_80005010", "value": 0x10}, {"name": "__storage_80005024", "value": 0x24}]}])
        self.assertEqual(resolved, {})
        # Storage stays out of the unit's configured sections; the build reports it as storage_extents,
        # which count as the unit's linked data (owner ruling of 2026-11-23, see the config README).
        self.assertEqual([entry["section"] for entry in units[0]["sections"]], [".text", ".rodata"])

    def test_statics_and_common_symbols_share_one_map(self):
        symbols = self.STATICS + [{"name": "g_Shared", "value": 4, "size": 8, "shndx": sb.SHN_COMMON}]
        rows = self.ROWS + [{"symbol": "g_Shared", "start": "0x80005018", "end": "0x80005020"}]
        _, derived, statics = self.derive(self.storage(rows), symbols)
        self.assertEqual(sorted(statics), ["s_First", "s_Second"])
        shared = next(s for s in sb.read_elf(derived)[1] if s["name"] == "g_Shared")
        self.assertEqual((shared["shndx"], shared["value"], shared["size"]), (sb.SHN_UNDEF, 0, 0))

    def test_a_map_without_statics_keeps_the_common_only_object(self):
        native, derived, statics = self.derive(
            self.storage([{"symbol": "g_Shared", "start": "0x80005018", "end": "0x80005020"}]),
            [{"name": "g_Shared", "value": 4, "size": 8, "shndx": sb.SHN_COMMON}], relocations=[])
        self.assertEqual(statics, {})
        self.assertEqual(len(native), len(derived))

    def test_static_rows_must_agree_with_the_compiled_object(self):
        moved = copy.deepcopy(self.ROWS)
        cases = [
            # Its compiled size, and its compiled alignment (offset 4 in the section: 4 bytes).
            ("differs from its compiled size or alignment", [self.ROWS[0], dict(self.ROWS[1], end="0x80005030")]),
            ("differs from its compiled size or alignment", [self.ROWS[0], dict(self.ROWS[1], start="0x80005022",
                                                                                end="0x80005026")]),
            # Every other symbol of the section must be mapped too.
            ("file static s_Second in .bss has no placement", [self.ROWS[0]]),
            # A name that is neither COMMON nor a file static of an uninitialized section.
            ("not a compiled COMMON symbol or file static: Unit_Function",
             moved + [{"symbol": "Unit_Function", "start": "0x80005030", "end": "0x80005038"}]),
            ("not a compiled COMMON symbol or file static: s_Missing",
             moved + [{"symbol": "s_Missing", "start": "0x80005030", "end": "0x80005034"}]),
        ]
        for message, rows in cases:
            with self.subTest(message=message), self.assertRaisesRegex(ValueError, message):
                self.derive(self.storage(rows))
        # A global object, a local in initialized data, and a name defined twice are not file statics;
        # nor are a sized symbol of another type (a function) in .bss, a size-0 label in .bss, and an
        # object that runs past the end of its section.
        for symbols in ([dict(self.STATICS[1], bind=sb.STB_GLOBAL), self.STATICS[2]],
                        [dict(self.STATICS[1], shndx=2), self.STATICS[2]],
                        [self.STATICS[1], self.STATICS[2], dict(self.STATICS[2], value=0)],
                        [dict(self.STATICS[1], type=sb.STT_FUNC), self.STATICS[2]],
                        [dict(self.STATICS[1], size=0), self.STATICS[2]],
                        [self.STATICS[1], dict(self.STATICS[2], value=6)]):
            with self.subTest(symbols=symbols), self.assertRaisesRegex(ValueError, "not a compiled COMMON symbol"):
                self.derive(symbols=symbols, relocations=[])
        # The alignment rule uses the section's alignment at offset 0.
        aligned = [dict(self.ROWS[0], start="0x80005008", end="0x8000500C"), self.ROWS[1]]
        self.derive(self.storage(aligned), section=bss(8, align=8))
        with self.assertRaisesRegex(ValueError, "differs from its compiled size or alignment"):
            self.derive(self.storage([dict(self.ROWS[0], start="0x80005014", end="0x80005018"), self.ROWS[1]]),
                        section=bss(8, align=8))

    def test_every_reference_resolves_through_the_map(self):
        for relocations in ([(0, 6, 109, 4)],      # past the end of s_First
                            [(0, 7, 109, -2)],     # before s_Second, through its symbol
                            [(0, 4, 109, 8)]):     # the section symbol past the last static
            with self.subTest(relocations=relocations), \
                    self.assertRaisesRegex(ValueError, "a relocation reaches .bss outside its mapped file statics"):
                self.derive(relocations=relocations)
        with self.assertRaisesRegex(ValueError, "explicit-addend relocations"):
            self.derive(relocation_type=9)

    def test_plan_checks_where_a_static_is_placed(self):
        _, derived, statics = self.derive()
        objects = {"src/unit.c": sb.read_elf(derived)}
        # The mapped section has no configured range of its own.
        manifest = self.storage_manifest()
        manifest["units"][0]["sections"].append(
            {"section": ".bss", "placement": ".bss", "start": "0x80005030", "end": "0x80005038"})
        units, externals, _ = self.load(manifest)
        units[0]["statics"] = statics
        with self.assertRaisesRegex(ValueError, "placed by the storage map .file static s_First. and cannot also"):
            sb.plan(self.sections, units, objects, externals)
        # A static lies in the uninitialized target section of its compiled section's name.
        units, externals, _ = self.load(self.storage_manifest(
            [dict(self.ROWS[0], start="0x80004010", end="0x80004014"), self.ROWS[1]]))
        units[0]["statics"] = statics
        with self.assertRaisesRegex(ValueError, "must lie in the uninitialized target section .bss, not .data2"):
            sb.plan(self.sections, units, objects, externals)
        units, externals, _ = self.load(self.storage_manifest())
        units[0]["statics"] = statics
        units[0]["storage"]["s_First"] = (0x90000000, 0x90000004)  # past load_manifest: in no target section
        with self.assertRaisesRegex(ValueError, "uninitialized target section .bss, not outside every target"):
            sb.plan(self.sections, units, objects, externals)
        units, externals, _ = self.load(self.storage_manifest())
        units[0]["statics"] = {"s_First": ".sbss", "s_Second": ".bss"}
        with self.assertRaisesRegex(ValueError, "must lie in the uninitialized target section .sbss, not .bss"):
            sb.plan(self.sections, units, objects, externals)
        # A reference name is unique: another unit's definition of it is refused.
        manifest = self.storage_manifest()
        manifest["externals"] = {"__storage_80005010": {"address": "0x80005010", "evidence": "x"}}
        units, externals, _ = self.load(manifest)
        units[0]["statics"] = statics
        with self.assertRaisesRegex(ValueError, "__storage_80005010 is already defined"):
            sb.plan(self.sections, units, objects, externals)

    def test_manifest_and_evidence_checks_cover_statics(self):
        with self.assertRaisesRegex(ValueError, "compiled COMMON or file-static name"):
            self.load(self.storage_manifest([{"symbol": "__storage_80005010", "start": "0x80005010",
                                              "end": "0x80005014"}]))
        with self.assertRaisesRegex(ValueError, "overlap"):
            self.load(self.storage_manifest([self.ROWS[0], dict(self.ROWS[1], start="0x80005010", end="0x80005014",
                                                                symbol="s_Second")]))
        units, _, _ = self.load(self.storage_manifest())
        sb.check_storage(units, {(0x80005010, 0x80005014), (0x80005024, 0x80005028)}, self.sections)
        with self.assertRaisesRegex(ValueError, "storage s_Second 0x80005024-0x80005028 does not equal an evidence"):
            sb.check_storage(units, {(0x80005010, 0x80005014)}, self.sections)


class KeptLocals(Fixture):
    """A local copy the original linker kept for other files' same-named references."""

    SYMBOLS = [{"name": "Unit_Function", "value": 0, "size": 4, "shndx": 1, "type": sb.STT_FUNC},
               {"name": "Inline", "value": 4, "size": 4, "shndx": 1, "type": sb.STT_FUNC, "bind": sb.STB_LOCAL},
               {"name": "Table", "value": 0, "size": 4, "shndx": 2, "type": sb.STT_OBJECT, "bind": sb.STB_LOCAL}]

    def setUp(self):
        super().setUp()
        self.manifest["units"].append(
            {"source": "src/other.c", "profile": "library", "evidence": "other locator",
             "sections": [{"section": ".text", "placement": ".init", "start": "0x80003120", "end": "0x80003124"}]})

    def kept_manifest(self, symbols=None, evidence="linker evidence"):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["kept_locals"] = {"symbols": {"Inline": "0x80003114"} if symbols is None else symbols,
                                               "evidence": evidence}
        return manifest

    def native(self, symbols=None):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        path = Path(temporary.name) / "unit.o"
        sb.write_object(path, [dict(text(8), data=bytes(range(8))), rodata(4)],
                        self.SYMBOLS if symbols is None else symbols)
        with_relocations(path, 2, ((0, 4, 1, 0),))
        return path.read_bytes(), Path(temporary.name) / "kept.o"

    def test_manifest_kept_locals_need_evidence_and_own_code(self):
        units, _, _ = self.load(self.kept_manifest())
        self.assertEqual(units[0]["kept_locals"], {"Inline": 0x80003114})
        self.assertIsNone(self.load()[0][0]["kept_locals"])
        with self.assertRaisesRegex(ValueError, "symbols map and evidence"):
            self.load(self.kept_manifest(evidence=" "))
        with self.assertRaisesRegex(ValueError, "symbols map and evidence"):
            self.load(self.kept_manifest(symbols={}))
        with self.assertRaisesRegex(ValueError, "descriptive name"):
            self.load(self.kept_manifest(symbols={"fn_80003114": "0x80003114"}))
        # Another file's code is not a kept copy; the unit's own data may hold a kept table.
        with self.assertRaisesRegex(ValueError, "outside the unit's sections"):
            self.load(self.kept_manifest(symbols={"Inline": "0x80003120"}))
        units, _, _ = self.load(self.kept_manifest(symbols={"Table": "0x80004008"}))
        self.assertEqual(units[0]["kept_locals"], {"Table": 0x80004008})
        manifest = self.kept_manifest()
        manifest["units"][0]["folded"] = {"symbols": {"Inline": "0x80003124"}, "evidence": "x"}
        with self.assertRaisesRegex(ValueError, "both folded and kept"):
            self.load(manifest)

    def test_only_a_global_copy_of_the_kept_symbol_is_added(self):
        native, output = self.native()
        kept = sb.keep_object(native, {"Inline": 0x80003114}, output)
        self.assertEqual({name: (symbol["value"], section["name"]) for name, (symbol, section) in kept.items()},
                         {"Inline": (4, ".text")})
        derived = output.read_bytes()
        self.assertEqual(relocations(derived), relocations(native))
        sections, symbols = sb.read_elf(derived)
        before_sections, before_symbols = sb.read_elf(native)
        self.assertEqual([s.get("data") for s in sections], [s.get("data") for s in before_sections])
        self.assertEqual(symbols[:len(before_symbols)], before_symbols)
        self.assertEqual(symbols[len(before_symbols):],
                         [{"name": "Inline", "value": 4, "size": 4, "bind": sb.STB_GLOBAL,
                           "type": sb.STT_FUNC, "shndx": 1}])

    def test_kept_names_must_be_unique_local_functions(self):
        native, output = self.native()
        for name in ("Missing", "Unit_Function"):
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, "not one local function"):
                sb.keep_object(native, {name: 0x80003114}, output)
        twice = self.SYMBOLS + [dict(self.SYMBOLS[1], value=0)]
        with self.assertRaisesRegex(ValueError, "not one local function"):
            sb.keep_object(self.native(twice)[0], {"Inline": 0x80003114}, output)
        # A function must be code and a table must be data.
        swapped = [self.SYMBOLS[0], self.SYMBOLS[1], dict(self.SYMBOLS[2], type=sb.STT_FUNC)]
        with self.assertRaisesRegex(ValueError, "not one local function or object"):
            sb.keep_object(self.native(swapped)[0], {"Table": 0x80004008}, output)
        self.assertFalse(output.exists())

    def test_a_kept_table_and_a_folded_alias_are_added(self):
        native, output = self.native()
        sb.keep_object(native, {"Inline": 0x80003114, "Table": 0x80004008}, output, aliases={"Table"})
        _, symbols = sb.read_elf(output.read_bytes())
        self.assertEqual([(s["name"], s["type"], s["shndx"], s["value"]) for s in symbols[-3:]],
                         [("Inline", sb.STT_FUNC, 1, 4), ("Table", sb.STT_OBJECT, 2, 0),
                          ("__folded_Table", sb.STT_OBJECT, 2, 0)])
        # The inventory lists a kept function once, not again under its folded alias.
        sb.keep_object(native, {"Inline": 0x80003114}, output, aliases={"Inline"})
        units, _, _ = self.load(self.kept_manifest())
        units[0]["sections"][0].update(index=1, compiled=8, executable=True)
        units[0]["sections"][1].update(index=2, compiled=4, executable=False)
        functions = sb.compiled_functions(units[0], sb.read_elf(output.read_bytes()))
        self.assertEqual([f["symbol"] for f in functions], ["Unit_Function", "Inline"])

    def test_a_fold_into_another_units_kept_copy_resolves_to_it(self):
        native, output = self.native()
        sb.keep_object(native, {"Inline": 0x80003114}, output, aliases={"Inline"})
        other = compiled([text(4)], [{"name": "__folded_Inline", "value": 0, "shndx": 0}])
        objects = {"src/unit.c": sb.read_elf(output.read_bytes()), "src/other.c": other}
        manifest = self.kept_manifest()
        manifest["units"][1]["folded"] = {"symbols": {"Inline": "0x80003114"}, "evidence": "x"}
        _, defined, resolved = self.plan(objects, manifest)
        self.assertEqual(defined["__folded_Inline"], (0x80003114, "src/unit.c"))
        self.assertNotIn("__folded_Inline", resolved)
        # Without kept_locals the copy is not published, and a fold elsewhere is still refused.
        plain = dict(objects, **{"src/unit.c": sb.read_elf(native)})
        manifest["units"][0].pop("kept_locals")
        with self.assertRaisesRegex(ValueError, "inside source unit"):
            self.plan(plain, manifest)
        manifest = self.kept_manifest()
        manifest["units"][1]["folded"] = {"symbols": {"Inline": "0x80003110"}, "evidence": "x"}
        with self.assertRaisesRegex(ValueError, "ambiguous|inside source unit"):
            self.plan(objects, manifest)

    def test_a_folded_global_resolves_to_the_other_units_definition_at_its_address(self):
        # src/unit.c defines the global Unit_Function at 0x80003110; src/other.c folds its own
        # duplicate (renamed by fold_object) into it and references the global by name.
        unit = compiled([text(8), rodata(4)], [{"name": "Unit_Function", "value": 0, "size": 4,
                                                "shndx": 1, "type": sb.STT_FUNC}])
        other = compiled([text(4)], [{"name": "__folded_copy_Unit_Function", "value": 0, "size": 4,
                                      "shndx": 1, "type": sb.STT_FUNC},
                                     {"name": "Unit_Function", "value": 0, "shndx": 0}])
        objects = {"src/unit.c": unit, "src/other.c": other}

        def plan(address, manifest=None):
            units, externals, _ = self.load(manifest)
            units[1]["global_folds"] = {"Unit_Function": address}
            return sb.plan(self.sections, units, objects, externals)
        _, defined, resolved = plan(0x80003110)
        self.assertEqual(defined["Unit_Function"], (0x80003110, "src/unit.c"))
        self.assertNotIn("Unit_Function", resolved)
        with self.assertRaisesRegex(ValueError, "folded global Unit_Function does not resolve to 0x80003114"):
            plan(0x80003114)
        # Without another unit's definition, an external at exactly the address resolves it.
        lone = {"src/unit.c": compiled([text(8), rodata(4)], []), "src/other.c": other}
        manifest = copy.deepcopy(self.manifest)
        manifest["externals"] = {"Unit_Function": {"address": "0x80003130", "evidence": "x"}}
        units, externals, _ = self.load(manifest)
        units[1]["global_folds"] = {"Unit_Function": 0x80003130}
        _, _, resolved = sb.plan(self.sections, units, lone, externals)
        self.assertEqual(resolved["Unit_Function"], 0x80003130)
        units[1]["global_folds"] = {"Unit_Function": 0x80003134}
        with self.assertRaisesRegex(ValueError, "does not resolve to 0x80003134"):
            sb.plan(self.sections, units, lone, externals)
        # So does a holdout's original bytes, at exactly the address.
        units, externals, _ = self.load()
        units[0]["held"] = {"globals": {"Unit_Function": 0x80003130}}
        units[1]["global_folds"] = {"Unit_Function": 0x80003130}
        _, _, resolved = sb.plan(self.sections, units, lone, externals)
        self.assertEqual(resolved["Unit_Function"], 0x80003130)
        units[1]["global_folds"] = {"Unit_Function": 0x80003134}
        with self.assertRaisesRegex(ValueError, "does not resolve to 0x80003134"):
            sb.plan(self.sections, units, lone, externals)
        # A definition and an external together are refused before any fold is resolved.
        with self.assertRaisesRegex(ValueError, "already defined"):
            plan(0x80003110, manifest)

    def test_every_global_fold_is_checked_even_without_a_surviving_reference(self):
        # src/other.c keeps only its renamed copy: no reference to Unit_Function survives.
        unit = compiled([text(8), rodata(4)], [{"name": "Unit_Function", "value": 0, "size": 4,
                                                "shndx": 1, "type": sb.STT_FUNC}])
        other = compiled([text(4)], [{"name": "__folded_copy_Unit_Function", "value": 0, "size": 4,
                                      "shndx": 1, "type": sb.STT_FUNC}])
        for objects in ({"src/unit.c": unit, "src/other.c": other},
                        {"src/unit.c": compiled([text(8), rodata(4)], []), "src/other.c": other}):
            units, externals, _ = self.load()
            units[1]["global_folds"] = {"Unit_Function": 0xDEADBEEC}
            with self.assertRaisesRegex(ValueError, "folded global Unit_Function does not resolve to 0xDEADBEEC"):
                sb.plan(self.sections, units, objects, externals)
        units, externals, _ = self.load()
        units[1]["global_folds"] = {"Unit_Function": 0x80003110}
        sb.plan(self.sections, units, {"src/unit.c": unit, "src/other.c": other}, externals)

    def test_a_global_fold_never_resolves_to_a_kept_local(self):
        # keep_object publishes the local Inline as a global; a global duplicate cannot fold into it.
        native, output = self.native()
        sb.keep_object(native, {"Inline": 0x80003114}, output)
        other = compiled([text(4)], [{"name": "__folded_copy_Inline", "value": 0, "size": 4,
                                      "shndx": 1, "type": sb.STT_FUNC},
                                     {"name": "Inline", "value": 0, "shndx": 0}])
        units, externals, _ = self.load(self.kept_manifest())
        units[1]["global_folds"] = {"Inline": 0x80003114}
        with self.assertRaisesRegex(ValueError, "folded global Inline does not resolve to 0x80003114"):
            sb.plan(self.sections, units, {"src/unit.c": sb.read_elf(output.read_bytes()), "src/other.c": other},
                    externals)

    def test_other_units_resolve_to_the_kept_copy_only_with_kept_locals(self):
        native, output = self.native()
        sb.keep_object(native, {"Inline": 0x80003114}, output)
        other = compiled([text(4)], [{"name": "Inline", "value": 0, "shndx": 0}])
        objects = {"src/unit.c": sb.read_elf(output.read_bytes()), "src/other.c": other}
        _, defined, resolved = self.plan(objects, self.kept_manifest())
        self.assertEqual(defined["Inline"], (0x80003114, "src/unit.c"))
        self.assertNotIn("Inline", resolved)
        # Without the kept copy the local cannot be reached: by name it is unresolved, and an
        # external at its address lies inside the source unit.
        plain = {"src/unit.c": sb.read_elf(native), "src/other.c": other}
        with self.assertRaisesRegex(ValueError, "unresolved symbol Inline"):
            self.plan(plain)
        manifest = copy.deepcopy(self.manifest)
        manifest["externals"] = {"Inline": {"address": "0x80003114", "evidence": "x"}}
        with self.assertRaisesRegex(ValueError, "inside source unit"):
            self.plan(plain, manifest)
        # The configured address must be where the copy is placed.
        with self.assertRaisesRegex(ValueError, "kept local Inline is not placed at 0x80003110"):
            self.plan(objects, self.kept_manifest(symbols={"Inline": "0x80003110"}))

    def test_kept_link_object_and_inventory(self):
        native, output = self.native()
        path = output.with_name("native.o")
        path.write_bytes(native)
        unit = {"source": "src/unit.c", "object": path, "link_roots": None, "folded": None,
                "kept_locals": {"Inline": 0x80003114}}
        sb.link_object(unit)
        self.assertEqual(unit["link_object"], path.with_suffix(".kept.o"))
        self.assertEqual(unit["link_object_sha256"], sb.sha256(unit["link_object"]))
        self.assertEqual(path.read_bytes(), native)
        # The inventory lists the kept function once.
        units, _, _ = self.load(self.kept_manifest())
        units[0]["sections"][0].update(index=1, compiled=8, executable=True)
        units[0]["sections"][1].update(index=2, compiled=4, executable=False)
        functions = sb.compiled_functions(units[0], sb.read_elf(unit["link_object"].read_bytes()))
        self.assertEqual(functions, [{"symbol": "Unit_Function", "address": "0x80003110", "size": 4},
                                     {"symbol": "Inline", "address": "0x80003114", "size": 4}])


class Holdouts(Fixture):
    """A file links whole except its non-exact functions, each tracked by a HOLDOUT: evidence row
    (owner rulings 2026-11-19 and 2026-11-20: any file, after real attempts)."""

    # Object sections: 1 .text.a, 2 .text.b (the holdout), 3 .text.c, 4 .rodata; symbol indices:
    # 0 null, 1 file, 2 to 5 the section symbols, then these.
    SYMBOLS = [{"name": "a", "value": 0, "size": 8, "shndx": 1, "type": sb.STT_FUNC},
               {"name": "b", "value": 0, "size": 12, "shndx": 2, "type": sb.STT_FUNC},
               {"name": "c", "value": 0, "size": 8, "shndx": 3, "type": sb.STT_FUNC, "bind": sb.STB_LOCAL},
               {"name": "Label", "value": 4, "size": 0, "shndx": 2, "bind": sb.STB_LOCAL},
               {"name": "Other", "value": 0, "size": 0, "shndx": 0}]
    COMPARISONS = {"schema": 2, "units": [{"source": "src/unit.c", "functions": [
        {"symbol": "a", "start": "0x80003110", "end": "0x80003118"},
        {"symbol": "b", "start": "0x80003118", "end": "0x80003120"},
        {"symbol": "c", "start": "0x80003120", "end": "0x80003128"}]},
        {"source": "src/other.c", "functions": [{"symbol": "d", "start": "0x80003130", "end": "0x80003138"}]}]}
    # evidence.tsv's source-form rows (sb.holdout_evidence): one HOLDOUT: row per registered function.
    EVIDENCE = {(0x80003110, 0x80003118): ["HOLDOUT: a. Tried: x. Cause: y."],
                (0x80003118, 0x80003120): ["Draft notes, not the holdout record.", "HOLDOUT: b. Tried: x. Cause: y."],
                (0x80003120, 0x80003128): ["HOLDOUT: c. Tried: x. Cause: y."]}
    LOCATORS = {"a": "evidence.tsv source-form 0x80003110-0x80003118",
                "b": "evidence.tsv source-form 0x80003118-0x80003120",
                "c": "evidence.tsv source-form 0x80003120-0x80003128"}
    B = {"symbol": "b", "start": 0x80003118, "end": 0x80003120, "evidence": LOCATORS["b"]}

    def held_manifest(self, functions=("b",), runs=(("0x80003110", "0x80003118"), ("0x80003120", "0x80003128"))):
        """`functions` are names or starts, each given its HOLDOUT: row's locator, or whole entries."""
        manifest = copy.deepcopy(self.manifest)
        manifest["profiles"]["library_holdouts"] = {"flags": ["-O2", "-ffunction-sections"],
                                                    "evidence": "library plus -ffunction-sections"}
        unit = manifest["units"][0]
        unit["profile"] = "library_holdouts"
        unit["sections"] = [{"section": ".text", "placement": ".init", "start": start, "end": end}
                            for start, end in runs]
        unit["sections"].append({"section": ".rodata", "placement": ".data2",
                                 "start": "0x80004008", "end": "0x80004010"})
        by_start = {"0x80003110": "a", "0x80003118": "b", "0x80003120": "c"}
        unit["holdouts"] = {"functions": [item if isinstance(item, dict) else
                                          {"function": item, "evidence": self.LOCATORS.get(by_start.get(item, item),
                                                                                           "evidence.tsv source-form "
                                                                                           "0x80003130-0x80003138")}
                                          for item in functions],
                            "evidence": "the file's merge notes"}
        return manifest

    def held(self, manifest=None, comparisons=None, evidence=None):
        return sb.load_manifest(manifest or self.held_manifest(), self.sections, "3.9.3",
                                comparisons or self.COMPARISONS, self.EVIDENCE if evidence is None else evidence)

    def native(self, symbols=None, b_size=12, c_align=4, a_relocations=((0, 7, 10, 0), (4, 4, 10, 0)),
               b_relocations=((0, 6, 10, 0),), rodata_size=8, rodata_relocations=((0, 3, 1, 4), (4, 9, 1, 0))):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        path = Path(temporary.name) / "unit.o"
        code = [dict(text(8), name=".text.a", data=bytes(range(8))),
                dict(text(b_size), name=".text.b", data=bytes(range(0x40, 0x40 + b_size))),
                dict(text(8, c_align), name=".text.c", data=bytes(range(8, 16)))]
        symbols = copy.deepcopy(self.SYMBOLS if symbols is None else symbols)
        for symbol in symbols:
            if symbol["name"] == "b":
                symbol["size"] = b_size
        sb.write_object(path, code + [rodata(rodata_size)], symbols)
        with_relocations(path, 1, a_relocations)  # a, by default: call b; branch to c's section
        with_relocations(path, 2, b_relocations)  # b, by default: call a (dropped with b)
        with_relocations(path, 3, ((0, 5, 6, 0), (4, 10, 10, 0)))  # c: .rodata; call Other
        with_relocations(path, 4, rodata_relocations)  # .rodata, by default: into b's section; Label
        return path

    def test_a_holdout_pool_keeps_the_tail_of_its_data_section(self):
        # b's constant pool is the 4-byte tail of .rodata (offset 8): the unit links .rodata
        # 0x80004008-0x80004010 and the pool word 0x80004010-0x80004014 keeps the original bytes.
        pool = {"section": ".rodata", "start": "0x80004010", "end": "0x80004014"}
        manifest = self.held_manifest(functions=({"function": "b", "evidence": self.LOCATORS["b"], "pool": pool},))
        units, _, _ = self.held(manifest)
        self.assertEqual(units[0]["holdouts"][0]["pool"],
                         {"section": ".rodata", "start": 0x80004010, "end": 0x80004014, "offset": 8})
        # b loads its pool word (.rodata + 8); the pool word itself names Other.
        tail = ((0, 3, 1, 4), (4, 9, 1, 0), (8, 10, 1, 0))
        unit = dict(units[0], object=self.native(b_relocations=((0, 6, 10, 0), (4, 5, 6, 8)), rodata_size=12,
                                                 rodata_relocations=tail))
        sb.link_object(unit)
        derived = unit["link_object"].read_bytes()
        sections, _ = sb.read_elf(derived)
        self.assertEqual(next(s["size"] for s in sections if s["name"] == ".rodata"), 8)
        self.assertEqual(unit["held"]["pools"], [{"symbol": "b", "section": ".rodata", "start": 0x80004010,
                                                  "end": 0x80004014, "compiled": 4}])
        self.assertNotIn("Other", [name for at, name, kind, addend in relocations(derived) if at == 8])
        # Any other function or data word that reaches the tail fails, as does a pool that does not
        # start where the configured range ends or a tail the section does not compile.
        unit = dict(units[0], object=self.native(a_relocations=((0, 7, 10, 0), (4, 5, 6, 8)), rodata_size=12,
                                                 rodata_relocations=tail))
        with self.assertRaisesRegex(ValueError, "reaches holdout b's pool"):
            sb.link_object(unit)
        unit = dict(units[0], object=self.native(rodata_size=8))
        with self.assertRaisesRegex(ValueError, "does not compile past offset 0x8"):
            sb.link_object(unit)
        manifest = self.held_manifest(functions=({"function": "b", "evidence": self.LOCATORS["b"],
                                                  "pool": dict(pool, start="0x80004014", end="0x80004018")},))
        with self.assertRaisesRegex(ValueError, "pool must start where"):
            self.held(manifest)

    def test_a_holdout_pool_fails_closed(self):
        pool = {"section": ".rodata", "start": "0x80004010", "end": "0x80004014"}
        b = {"function": "b", "evidence": self.LOCATORS["b"], "pool": pool}
        units, _, _ = self.held(self.held_manifest(functions=(b,)))
        reaches = ((4, 5, 6, 8),)  # b loads its pool word, .rodata + 8
        tail = ((0, 3, 1, 4), (4, 9, 1, 0), (8, 10, 1, 0))

        def link(**native):
            native.setdefault("b_relocations", ((0, 6, 10, 0),) + reaches)
            native.setdefault("rodata_relocations", tail)
            sb.link_object(dict(units[0], object=self.native(rodata_size=12, **native)))

        link()  # the accepted shape, as in the test above
        # A .rodata word before the cut that points into the tail is a data reference to the pool.
        with self.assertRaisesRegex(ValueError, r"\.rodata reaches holdout b's pool \(section \+ 0x8\)"):
            link(rodata_relocations=((0, 5, 1, 8), (4, 9, 1, 0), (8, 10, 1, 0)))
        # An object that straddles the cut, or a global symbol in the tail, is not the holdout's pool.
        across = {"name": "Across", "value": 4, "size": 8, "shndx": 4, "bind": sb.STB_LOCAL}
        with self.assertRaisesRegex(ValueError, "Across lies in or across holdout b's pool"):
            link(symbols=self.SYMBOLS + [across])
        tail_global = {"name": "TailWord", "value": 8, "size": 4, "shndx": 4}
        with self.assertRaisesRegex(ValueError, "TailWord lies in or across holdout b's pool"):
            link(symbols=self.SYMBOLS + [tail_global])
        # Another holdout of the same unit (a) may not reach b's pool either.
        both = self.held_manifest(functions=({"function": "a", "evidence": self.LOCATORS["a"]}, b),
                                  runs=(("0x80003120", "0x80003128"),))
        units, _, _ = self.held(both)
        link(a_relocations=((0, 7, 10, 0),))
        with self.assertRaisesRegex(ValueError, r"\.text\.a reaches holdout b's pool"):
            link(a_relocations=((0, 7, 10, 0),) + reaches)
        # One pool per data section, and a pool ends inside its placement (.data2 ends at 0x80004020).
        two = self.held_manifest(functions=({"function": "a", "evidence": self.LOCATORS["a"], "pool": pool}, b),
                                 runs=(("0x80003120", "0x80003128"),))
        with self.assertRaisesRegex(ValueError, "two holdouts keep a pool at the end of the same data section"):
            self.held(two)
        past = self.held_manifest(functions=(dict(b, pool=dict(pool, end="0x80004024")),))
        with self.assertRaisesRegex(ValueError, "pool must start where"):
            self.held(past)
        self.held(self.held_manifest(functions=(dict(b, pool=dict(pool, end="0x80004020")),)))
        # A pool is initialized data: one declared on a code section (where the unit's first .text
        # run ends) or on an uninitialized section (where its .bss range ends) fails.
        code = self.held_manifest(functions=(dict(b, pool={"section": ".text", "start": "0x80003118",
                                                           "end": "0x80003120"}),))
        with self.assertRaisesRegex(ValueError, "pool must start where the unit's configured .text range ends"):
            self.held(code)
        uninitialized = self.held_manifest(functions=(dict(b, pool={"section": ".bss", "start": "0x80005008",
                                                                    "end": "0x8000500C"}),))
        uninitialized["units"][0]["sections"].append({"section": ".bss", "placement": ".bss",
                                                      "start": "0x80005000", "end": "0x80005008"})
        with self.assertRaisesRegex(ValueError, "pool must start where the unit's configured .bss range ends"):
            self.held(uninitialized)
        uninitialized["units"][0]["holdouts"]["functions"] = [b]
        self.held(uninitialized)  # the same unit loads with its pool on .rodata
        # The pool's own words may name each other: a tail word relocated to another tail word links.
        wide = dict(b, pool=dict(pool, end="0x80004018"))
        units, _, _ = self.held(self.held_manifest(functions=(wide,)))
        unit = dict(units[0], object=self.native(b_relocations=((0, 6, 10, 0),) + reaches, rodata_size=16,
                                                 rodata_relocations=((0, 3, 1, 4), (4, 9, 1, 0), (8, 5, 1, 12))))
        sb.link_object(unit)
        self.assertEqual(unit["held"]["pools"], [{"symbol": "b", "section": ".rodata", "start": 0x80004010,
                                                  "end": 0x80004018, "compiled": 8}])

    def test_manifest_holdouts(self):
        units, _, _ = self.held()
        unit = units[0]
        self.assertEqual(unit["holdouts"], [self.B])
        self.assertEqual(unit["flags"], ["-O2", "-ffunction-sections"])
        self.assertEqual([entry.get("input") for entry in unit["sections"]],
                         [".text.holdout_run_80003110", ".text.holdout_run_80003120", None])
        # A holdout may be named by its registered start address.
        self.assertEqual(self.held(self.held_manifest(functions=("0x80003118",)))[0][0]["holdouts"],
                         unit["holdouts"])
        # Units without holdouts are unchanged.
        self.assertIsNone(self.load()[0][0]["holdouts"])
        self.assertEqual(self.load()[0][0]["flags"], ["-O2"])

    def test_holdouts_need_a_named_function_sections_profile(self):
        # The tool adds no flag (owner ruling of 2026-11-20): the profile must carry it.
        manifest = self.held_manifest()
        manifest["units"][0]["profile"] = "library"
        with self.assertRaisesRegex(ValueError, "holdouts need a named ProDG profile whose flags include "
                                                "-ffunction-sections .*not library"):
            self.held(manifest)
        # Only a unit with holdouts may use such a profile.
        manifest = self.held_manifest(runs=(("0x80003110", "0x80003128"),))
        del manifest["units"][0]["holdouts"]
        with self.assertRaisesRegex(ValueError, "profile library_holdouts compiles with -ffunction-sections, "
                                                "which only a unit with holdouts may use"):
            self.held(manifest)

    def test_any_unit_may_declare_holdouts(self):
        # No per-file approval list (owner ruling of 2026-11-20); the old one is an unknown field.
        manifest = self.held_manifest()
        manifest["units"][0]["source"] = "src/any/other_name.c"
        comparisons = copy.deepcopy(self.COMPARISONS)
        comparisons["units"][0]["source"] = "src/any/other_name.c"
        self.assertEqual(self.held(manifest, comparisons)[0][0]["holdouts"], [self.B])
        manifest = self.held_manifest()
        manifest["holdouts_approved"] = {"sources": ["src/unit.c"], "evidence": "x"}
        with self.assertRaisesRegex(ValueError, "Unknown manifest fields: \\['holdouts_approved'\\]"):
            self.held(manifest)

    def test_a_holdout_needs_its_holdout_evidence_row(self):
        b = (0x80003118, 0x80003120)
        # No source-form row at the holdout's range, or none there that starts with HOLDOUT:.
        for rows in ({}, {b: []}, {b: ["Draft notes, not the holdout record."]},
                     {b: ["holdout: lower case"]}, {b: [" HOLDOUT: indented"]},
                     {(0x80003118, 0x8000311C): ["HOLDOUT: a narrower range"]}):
            evidence = {key: value for key, value in self.EVIDENCE.items() if key != b}
            evidence.update(rows)
            with self.subTest(rows=rows), self.assertRaisesRegex(
                    ValueError, "holdout b has no source-form row 0x80003118-0x80003120 in evidence.tsv whose "
                                "evidence starts with HOLDOUT:"):
                self.held(evidence=evidence)
        with self.assertRaisesRegex(ValueError, "holdout b has more than one HOLDOUT: row"):
            self.held(evidence=self.EVIDENCE | {b: ["HOLDOUT: one", "HOLDOUT: two"]})
        with self.assertRaisesRegex(ValueError, "holdout b's HOLDOUT: row records nothing"):
            self.held(evidence=self.EVIDENCE | {b: ["HOLDOUT:  "]})
        # The locator names the holdout's own row, in the one fixed form.
        for locator in (None, "", "comparisons.json partials", "evidence.tsv source-form 0x80003118",
                        "evidence.tsv source-form 0x80003118-0x80003120 (b)", "evidence.tsv linker 0x80003118-0x80003120",
                        "evidence.tsv source-form 0x80003118-0x80003120 ",
                        "Evidence.tsv source-form 0x80003118-0x80003120"):
            manifest = self.held_manifest(functions=({"function": "b", "evidence": locator},))
            with self.subTest(locator=locator), self.assertRaisesRegex(
                    ValueError, "holdout b needs the evidence locator 'evidence.tsv source-form "
                                "0x80003118-0x80003120'"):
                self.held(manifest)
        manifest = self.held_manifest(functions=({"function": "b", "evidence": self.LOCATORS["c"]},))
        with self.assertRaisesRegex(ValueError, "holdout b's evidence row 0x80003120-0x80003128 is not its "
                                                "registered range 0x80003118-0x80003120"):
            self.held(manifest)
        # A bare name, or any other entry shape, is refused: every holdout carries its locator.
        for entry in ("b", {"function": "b"}, {"function": "b", "evidence": self.LOCATORS["b"], "note": "x"}):
            with self.subTest(entry=entry), self.assertRaisesRegex(ValueError, "a holdout is \\{"):
                manifest = self.held_manifest()
                manifest["units"][0]["holdouts"]["functions"] = [entry]
                self.held(manifest)

    def test_holdout_evidence_reads_source_form_rows(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        root = Path(temporary.name)
        (root / "config/GN7E69-rev0").mkdir(parents=True)
        header = "kind\tstart\tend\tsubject\torigin\tstart_boundary\tend_boundary\tevidence\n"
        (root / "config/GN7E69-rev0/evidence.tsv").write_text(
            header + "source-form\t0x80003118\t0x80003120\tb\tinferred\t-\t-\tHOLDOUT: tried x; cause y\n"
                     "function\t0x80003118\t0x80003120\tb\tinferred\texact\texact\tHOLDOUT: not a source-form row\n"
                     "source-form\t0x80003118\t-\tb\tinferred\t-\t-\tHOLDOUT: unbounded\n")
        self.assertEqual(sb.holdout_evidence(root), {(0x80003118, 0x80003120): ["HOLDOUT: tried x; cause y"]})

    def test_holdout_shapes(self):
        for spec in ({"functions": [], "evidence": "x"}, {"functions": ["b"], "evidence": " "},
                     {"functions": ["b"]}, {"functions": "b", "evidence": "x"},
                     {"functions": ["b"], "evidence": "x", "symbols": {}}, ["b"]):
            manifest = self.held_manifest()
            manifest["units"][0]["holdouts"] = spec
            with self.subTest(spec=spec), self.assertRaisesRegex(ValueError, "functions list and evidence"):
                self.held(manifest)
        with self.assertRaisesRegex(ValueError, "duplicate holdout"):
            self.held(self.held_manifest(functions=("b", "0x80003118")))
        # folded and kept_locals may go with holdouts (test_holdouts_may_fold_a_local_duplicate,
        # test_holdouts_may_keep_a_local_of_a_linked_run); a folded name is never a registered function.
        manifest = self.held_manifest()
        manifest["units"][0]["folded"] = {"symbols": {"x": "0x80003130"}, "evidence": "x"}
        self.assertEqual(self.held(manifest)[0][0]["folded"], {"x": 0x80003130})
        for name in ("a", "b"):
            manifest = self.held_manifest()
            manifest["units"][0]["folded"] = {"symbols": {name: "0x80003130"}, "evidence": "x"}
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, "folded symbol cannot be a registered"):
                self.held(manifest)
        # The runs are the unit's .text.
        manifest = self.held_manifest()
        for entry in manifest["units"][0]["sections"][:2]:
            entry["section"] = ".init"
        with self.assertRaisesRegex(ValueError, "code runs of section .text, not .init"):
            self.held(manifest)

    def test_holdouts_are_registered_partials_of_the_same_file(self):
        with self.assertRaisesRegex(ValueError, "holdout x is not one function comparisons.json registers"):
            self.held(self.held_manifest(functions=("x",)))
        with self.assertRaisesRegex(ValueError, "holdout d is not one function"):
            self.held(self.held_manifest(functions=("d",)))
        with self.assertRaisesRegex(ValueError, "holdout 0x80003114 is not one function"):
            self.held(self.held_manifest(functions=("0x80003114",)))

    def test_runs_and_holdouts_tile_one_code_range(self):
        with self.assertRaisesRegex(ValueError, "0x80003120 is followed by 0x8000311C"):
            self.held(self.held_manifest(runs=(("0x80003110", "0x80003118"), ("0x8000311C", "0x80003128"))))
        # Two runs with no holdout between them are one run.
        with self.assertRaisesRegex(ValueError, "two code runs meet at 0x80003124 without a holdout"):
            self.held(self.held_manifest(runs=(("0x80003110", "0x80003118"), ("0x80003120", "0x80003124"),
                                               ("0x80003124", "0x80003128"))))
        # A leading or trailing holdout is fine; a holdout may not overlap another unit's range.
        units, _, _ = self.held(self.held_manifest(functions=("a", "b"), runs=(("0x80003120", "0x80003128"),)))
        self.assertEqual([row["symbol"] for row in units[0]["holdouts"]], ["a", "b"])
        manifest = self.held_manifest(functions=("b", "c"), runs=(("0x80003110", "0x80003118"),))
        other = copy.deepcopy(self.manifest["units"][0])
        other.update(source="src/other.c", sections=[{"section": ".text", "placement": ".init",
                                                      "start": "0x80003120", "end": "0x80003124"}])
        manifest["units"].append(other)
        with self.assertRaisesRegex(ValueError, "overlap"):
            self.held(manifest)
        # Without holdouts a code section is still mapped once.
        manifest = self.held_manifest()
        del manifest["units"][0]["holdouts"]
        with self.assertRaisesRegex(ValueError, "maps .text more than once"):
            self.held(manifest)

    def test_derived_object_drops_the_holdout_and_redirects_references(self):
        units, _, _ = self.held()
        unit = dict(units[0], object=self.native())
        native = unit["object"].read_bytes()
        sb.link_object(unit)
        self.assertEqual(unit["link_object"], unit["object"].with_suffix(".holdouts.o"))
        self.assertEqual(unit["object"].read_bytes(), native)
        self.assertEqual(unit["held"], {"dropped": [dict(self.B, compiled=12)],
                                        "discarded": {}, "discarded_globals": [], "folded": [],
                                        "globals": {"b": 0x80003118},
                                        "linked": {"a": 0x80003110, "c": 0x80003120}})
        derived = unit["link_object"].read_bytes()
        sections, symbols = sb.read_elf(derived)
        allocated = [(s["name"], s["size"], s.get("data")) for s in sections if s["flags"] & sb.SHF_ALLOC]
        self.assertEqual(allocated, [(".text.holdout_run_80003110", 8, bytes(range(8))),
                                     (".text.holdout_run_80003120", 8, bytes(range(8, 16))),
                                     (".rodata", 8, bytes(8))])
        # Section symbols have no name: "" is a run's or .rodata's.
        self.assertEqual(relocations(derived), [(0, "__holdout_80003118", 10, 0), (4, "", 10, 0),
                                                (0, "", 6, 0), (4, "Other", 10, 0),
                                                (0, "__holdout_80003118", 1, 4), (4, "__holdout_80003118", 1, 4)])
        named = {s["name"]: (s["bind"], s["shndx"], s["value"]) for s in symbols if s["name"]}
        run_a, run_c = (next(s["index"] for s in sections if s["name"] == f".text.holdout_run_{x}")
                        for x in ("80003110", "80003120"))
        self.assertEqual(named, {"unit.o": (sb.STB_LOCAL, sb.SHN_ABS, 0), "a": (sb.STB_GLOBAL, run_a, 0),
                                 "c": (sb.STB_LOCAL, run_c, 0), "Other": (sb.STB_GLOBAL, sb.SHN_UNDEF, 0),
                                 "__holdout_80003118": (sb.STB_GLOBAL, sb.SHN_UNDEF, 0),
                                 "__holdout_run_80003110": (sb.STB_GLOBAL, run_a, 0),
                                 "__holdout_run_80003120": (sb.STB_GLOBAL, run_c, 0)})
        # The branch to c's section names c's run section symbol.
        section_symbols = {s["shndx"] for s in symbols if s["type"] == sb.STT_SECTION}
        self.assertEqual(section_symbols, {s["index"] for s in sections if s["flags"] & sb.SHF_ALLOC})
        # plan() places the derived runs and resolves the holdout inside the original bytes.
        objects = {"src/unit.c": (sections, symbols)}
        pieces, defined, resolved = sb.plan(self.sections, [unit], objects, {"Other": 0x80003104})
        self.assertEqual(resolved, {"__holdout_80003118": 0x80003118, "Other": 0x80003104})
        self.assertEqual([(p["start"], p.get("entry", {}).get("input"), p.get("symbols")) for p in pieces[".init"]],
                         [(0x80003100, None, [{"name": "Other", "value": 4}]),
                          (0x80003110, ".text.holdout_run_80003110", None),
                          (0x80003118, None, [{"name": "__holdout_80003118", "value": 0}]),
                          (0x80003120, ".text.holdout_run_80003120", None), (0x80003128, None, [])])
        self.assertEqual(defined["__holdout_run_80003120"], (0x80003120, "src/unit.c"))
        self.assertNotIn("b", defined)

    def test_a_static_only_a_holdout_calls_stays_linked_at_its_address(self):
        # a calls b only; the holdout b is c's only caller, so c loses every reference with b. ngcld
        # -strip-unused drops an unreferenced local function even in a kept section, which would
        # shift the run; c stays as an untyped sized local and the run marker spans the whole run.
        units, _, _ = self.held()
        unit = dict(units[0], object=self.native(a_relocations=((0, 7, 10, 0),), b_relocations=((0, 8, 10, 0),)))
        sb.link_object(unit)
        derived = unit["link_object"].read_bytes()
        sections, symbols = sb.read_elf(derived)
        self.assertNotIn("c", {name for _, name, _, _ in relocations(derived)})
        run_c = next(s["index"] for s in sections if s["name"] == ".text.holdout_run_80003120")
        named = {s["name"]: (s["bind"], s["type"], s["shndx"], s["value"], s["size"]) for s in symbols if s["name"]}
        self.assertEqual(named["c"], (sb.STB_LOCAL, 0, run_c, 0, 8))
        self.assertEqual(named["a"], (sb.STB_GLOBAL, sb.STT_FUNC, named["a"][2], 0, 8))
        self.assertEqual(named["__holdout_run_80003120"], (sb.STB_GLOBAL, 0, run_c, 0, 8))
        self.assertEqual(named["__holdout_run_80003110"][4], 8)
        pieces, _, _ = sb.plan(self.sections, [unit], {"src/unit.c": (sections, symbols)}, {"Other": 0x80003104})
        self.assertIn((0x80003120, ".text.holdout_run_80003120"),
                      [(p["start"], p.get("entry", {}).get("input")) for p in pieces[".init"]])
        # The function inventory still lists c at its target address.
        self.assertIn({"symbol": "c", "address": "0x80003120", "size": 8},
                      sb.compiled_functions(unit, (sections, symbols)))

    def test_other_units_resolve_a_global_holdout_to_its_target(self):
        units, _, _ = self.held()
        unit = dict(units[0], object=self.native())
        sb.link_object(unit)
        caller = {"source": "src/other.c", "sections": [], "holdouts": None}
        objects = {"src/unit.c": sb.read_elf(unit["link_object"].read_bytes()),
                   "src/other.c": ([], [{"name": "b", "value": 0, "size": 0, "bind": sb.STB_GLOBAL,
                                         "type": 0, "shndx": sb.SHN_UNDEF}])}
        _, _, resolved = sb.plan(self.sections, [unit, caller], objects, {"Other": 0x80003104})
        self.assertEqual(resolved["b"], 0x80003118)
        with self.assertRaisesRegex(ValueError, "holdout b is already defined elsewhere"):
            sb.plan(self.sections, [unit, caller], objects, {"Other": 0x80003104, "b": 0x80003100})

    def kept_manifest(self, symbols=None):
        manifest = self.held_manifest()
        manifest["units"][0]["kept_locals"] = {"symbols": symbols or {"c": "0x80003120"},
                                               "evidence": "another file's references resolve to this copy"}
        return manifest

    def test_holdouts_may_keep_a_local_of_a_linked_run(self):
        # The local function c of the second run is the one copy another file's references use
        # (kept_locals); b stays a holdout.
        units, _, _ = self.held(self.kept_manifest())
        self.assertEqual((units[0]["kept_locals"], units[0]["holdouts"]), ({"c": 0x80003120}, [self.B]))
        unit = dict(units[0], object=self.native())
        sb.link_object(unit, {"c"})
        self.assertEqual(unit["link_object"].suffixes[-2:], [".kept", ".o"])
        sections, symbols = sb.read_elf(unit["link_object"].read_bytes())
        run_c = next(s["index"] for s in sections if s["name"] == ".text.holdout_run_80003120")
        named = [(s["name"], s["bind"], s["type"], s["shndx"], s["value"], s["size"]) for s in symbols
                 if s["name"] in ("c", sb.folded_reference("c"))]
        # The run's untyped local stays; its global copy and the folded alias are typed functions.
        self.assertEqual(named, [("c", sb.STB_LOCAL, 0, run_c, 0, 8),
                                 ("c", sb.STB_GLOBAL, sb.STT_FUNC, run_c, 0, 8),
                                 (sb.folded_reference("c"), sb.STB_GLOBAL, sb.STT_FUNC, run_c, 0, 8)])
        caller = {"source": "src/other.c", "sections": [], "holdouts": None}
        objects = {"src/unit.c": (sections, symbols),
                   "src/other.c": ([], [{"name": "c", "value": 0, "size": 0, "bind": sb.STB_GLOBAL,
                                         "type": 0, "shndx": sb.SHN_UNDEF}])}
        _, defined, resolved = sb.plan(self.sections, [unit, caller], objects, {"Other": 0x80003104})
        self.assertEqual(defined["c"], (0x80003120, "src/unit.c"))
        self.assertNotIn("c", resolved)
        # The inventory lists c once.
        self.assertEqual([f for f in sb.compiled_functions(unit, (sections, symbols)) if f["symbol"] == "c"],
                         [{"symbol": "c", "address": "0x80003120", "size": 8}])
        # folded may go with it too ("x" is no compiled symbol: this checks manifest loading only).
        manifest = self.kept_manifest()
        manifest["units"][0]["folded"] = {"symbols": {"x": "0x80003130"}, "evidence": "x"}
        self.assertEqual(self.held(manifest)[0][0]["folded"], {"x": 0x80003130})

    def test_holdouts_may_keep_a_table_of_a_whole_data_section(self):
        # The other half of the real use (_vt.10FchrCursor): a local object of .rodata, which a
        # holdouts unit links whole, is kept with its global copy and folded alias typed as objects.
        table = {"name": "Table", "value": 0, "size": 8, "shndx": 4, "type": sb.STT_OBJECT, "bind": sb.STB_LOCAL}
        units, _, _ = self.held(self.kept_manifest({"c": "0x80003120", "Table": "0x80004008"}))
        unit = dict(units[0], object=self.native(self.SYMBOLS + [table]))
        sb.link_object(unit, {"c", "Table"})
        sections, symbols = sb.read_elf(unit["link_object"].read_bytes())
        rodata_index = next(s["index"] for s in sections if s["name"] == ".rodata")
        named = [(s["name"], s["bind"], s["type"], s["shndx"], s["value"], s["size"]) for s in symbols
                 if s["name"] in ("Table", sb.folded_reference("Table"))]
        self.assertEqual(named, [("Table", sb.STB_LOCAL, sb.STT_OBJECT, rodata_index, 0, 8),
                                 ("Table", sb.STB_GLOBAL, sb.STT_OBJECT, rodata_index, 0, 8),
                                 (sb.folded_reference("Table"), sb.STB_GLOBAL, sb.STT_OBJECT, rodata_index, 0, 8)])
        _, defined, _ = sb.plan(self.sections, [unit], {"src/unit.c": (sections, symbols)}, {"Other": 0x80003104})
        self.assertEqual(defined["Table"], (0x80004008, "src/unit.c"))
        # A kept table at another address than its placement is refused.
        units, _, _ = self.held(self.kept_manifest({"c": "0x80003120", "Table": "0x8000400C"}))
        unit = dict(units[0], object=self.native(self.SYMBOLS + [table]))
        sb.link_object(unit, {"c", "Table"})
        with self.assertRaises(ValueError):
            sb.plan(self.sections, [unit], {"src/unit.c": sb.read_elf(unit["link_object"].read_bytes())},
                    {"Other": 0x80003104})

    def test_a_kept_local_is_never_a_holdout(self):
        # Inside the holdout's range: refused when the manifest loads, before anything compiles.
        with self.assertRaisesRegex(ValueError, "kept local b lies in holdout b 0x80003118-0x80003120; "
                                                "a kept copy must be in a linked run"):
            self.held(self.kept_manifest({"b": "0x80003118"}))
        with self.assertRaisesRegex(ValueError, "kept local Label lies in holdout b"):
            self.held(self.kept_manifest({"Label": "0x8000311C"}))
        # Outside every range of the unit.
        with self.assertRaisesRegex(ValueError, "kept local c lies outside the unit's sections"):
            self.held(self.kept_manifest({"c": "0x80003130"}))
        # The derived object no longer defines a holdout's symbols, so keep_object cannot keep one,
        # and outside a run an untyped local is not a function.
        units, _, _ = self.held(self.kept_manifest())
        unit = dict(units[0], object=self.native(), kept_locals={"b": 0x80003120})
        with self.assertRaisesRegex(ValueError, "Kept local b is not one local function"):
            sb.link_object(unit)
        held = Path(tempfile.mkdtemp()) / "unit.holdouts.o"
        self.addCleanup(shutil.rmtree, held.parent)
        sb.holdout_object(self.native().read_bytes(), units[0], held)
        with self.assertRaisesRegex(ValueError, "Kept local c is not one local function"):
            sb.keep_object(held.read_bytes(), {"c": 0x80003120}, held.with_suffix(".kept.o"))
        # A global function of a run is not a local of the unit.
        unit = dict(units[0], object=self.native(), kept_locals={"a": 0x80003110})
        with self.assertRaisesRegex(ValueError, "Kept local a is not one local function"):
            sb.link_object(unit)

    def test_compiled_layout_must_fill_the_runs(self):
        units, _, _ = self.held()
        # A holdout keeps its registered extent whatever its compiled size.
        for size in (4, 8, 16):
            unit = dict(units[0], object=self.native(b_size=size))
            sb.link_object(unit)
        # A linked function must fit its run at its alignment.
        unit = dict(units[0], object=self.native(c_align=64))
        with self.assertRaisesRegex(ValueError, "compiled function c at 0x80003140 does not fit"):
            sb.link_object(unit)
        # The compiled functions must reach each holdout at its start and end with the last range.
        units, _, _ = self.held(self.held_manifest(functions=("c",), runs=(("0x80003110", "0x80003120"),)))
        with self.assertRaisesRegex(ValueError, "holdout c 0x80003120 is not where the compiled order reaches "
                                                r"\(0x8000311C\)"):
            sb.link_object(dict(units[0], object=self.native(b_size=4)))
        units, _, _ = self.held(self.held_manifest(functions=("a",), runs=(("0x80003118", "0x80003128"),)))
        with self.assertRaisesRegex(ValueError, "compiled functions end at 0x80003124"):
            sb.link_object(dict(units[0], object=self.native(b_size=4)))
        sb.link_object(dict(units[0], object=self.native(b_size=8)))
        # A code section with more than one function, or none, was not compiled per function.
        symbols = copy.deepcopy(self.SYMBOLS)
        symbols[2]["shndx"] = 1
        with self.assertRaisesRegex(ValueError, "not exactly one function"):
            sb.link_object(dict(self.held()[0][0], object=self.native(symbols)))
        # Every holdout must be one compiled function.
        symbols = copy.deepcopy(self.SYMBOLS)
        symbols[1]["name"] = "e"
        with self.assertRaisesRegex(ValueError, "holdout b is not one compiled function"):
            sb.link_object(dict(self.held()[0][0], object=self.native(symbols)))

    def test_an_exact_holdout_is_refused(self):
        units, _, _ = self.held()
        unit = dict(units[0], object=self.native(b_size=8))
        sb.link_object(unit)
        target = sb.dol_bytes(self.binary, 0x80003118, 0x80003120)
        args = (unit, TARGET, self.sections, self.binary, {}, None, None)
        with patch.object(sb, "link_holdout", return_value=target) as linked:
            with self.assertRaisesRegex(ValueError, "holdout b 0x80003118 is exact; link it"):
                sb.check_holdouts(*args)
            self.assertEqual(linked.call_count, 1)
        with patch.object(sb, "link_holdout", return_value=bytes(8)):
            sb.check_holdouts(*args)
        # A holdout of another size than its target differs without a link.
        unit = dict(units[0], object=self.native(b_size=12))
        sb.link_object(unit)
        with patch.object(sb, "link_holdout") as linked:
            sb.check_holdouts(unit, *args[1:])
            linked.assert_not_called()

    def test_a_lone_holdout_link_resolves_mapped_file_statics_to_their_rows(self):
        # The holdout b (lis r3 / addi r3 to a file static of .sbss) is linked alone at its target
        # start by the real linker. The static must resolve to its storage row, or an exact holdout
        # would read as different and pass the "is exact" refusal by default.
        compilers = toolchain.recorded("compilers")
        compiler = compilers / "ProDG/3.9.3" if compilers else sb.ROOT / "build/toolchain/ProDG/3.9.3"
        wrapper = toolchain.recorded("wibo") or sb.ROOT / "build/toolchain/wibo"
        if not ((compiler / "ngcld.exe").is_file() and wrapper.is_file()):
            self.skipTest("The pinned linker is installed by build.py configure")
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        native = Path(temporary.name) / "unit.o"
        code = bytes.fromhex("3c60000038630000")
        sb.write_object(native, [dict(text(8), name=".text.a"), dict(text(8), name=".text.b", data=code),
                                 dict(text(8), name=".text.c"), rodata(8), bss(8, name=".sbss")],
                        [{"name": "a", "value": 0, "size": 8, "shndx": 1, "type": sb.STT_FUNC},
                         {"name": "b", "value": 0, "size": 8, "shndx": 2, "type": sb.STT_FUNC},
                         {"name": "c", "value": 0, "size": 8, "shndx": 3, "type": sb.STT_FUNC,
                          "bind": sb.STB_LOCAL},
                         {"name": "s_Static", "value": 0, "size": 4, "shndx": 5, "bind": sb.STB_LOCAL,
                          "type": sb.STT_OBJECT}])
        # Symbols: 1 the file, 2-6 the section symbols, 7 a, 8 b, 9 c, 10 s_Static (ADDR16_HA, ADDR16_LO).
        with_relocations(native, 2, ((2, 10, 6, 0), (6, 10, 4, 0)))
        binary = bytearray(self.binary)
        binary[0x118:0x120] = bytes.fromhex("3c60800038635010")  # lis r3, 0x8000; addi r3, r3, 0x5010

        def check(row_start):
            manifest = self.held_manifest()
            end = f"0x{int(row_start, 16) + 4:08X}"
            manifest["units"][0]["storage"] = [{"symbol": "s_Static", "start": row_start, "end": end}]
            unit = dict(self.held(manifest)[0][0], object=native)
            sb.link_object(unit)
            self.assertEqual(unit["statics"], {"s_Static": ".sbss"})
            build = Path(temporary.name) / f"build_{row_start}"
            with patch.object(sb, "BUILD", build):
                sb.check_holdouts(unit, TARGET, self.sections, bytes(binary), {}, compiler, wrapper)
            elf = build / "holdouts/src_unit_c_b/linked.elf"
            placed = next(s for s in sb.read_elf(elf.read_bytes())[0] if s.get("data") and s["addr"] == 0x80003118)
            return placed["data"][:8]

        # The row the target encodes: the lone link is exact, so the holdout is refused.
        with self.assertRaisesRegex(ValueError, "holdout b 0x80003118 is exact; link it"):
            check("0x80005010")
        # Another row: the static resolves there, the bytes differ, and the holdout is accepted.
        self.assertEqual(check("0x80005024"), bytes.fromhex("3c60800038635024"))

    # Read-only data directly after the unit's code (follows), as for any unit.
    def following_manifest(self, start="0x80003128", end="0x80003130", **held):
        manifest = self.held_manifest(**held)
        manifest["units"][0]["sections"][-1] = {"section": ".rodata", "placement": ".init", "start": start,
                                                "end": end, "follows": ".text"}
        return manifest

    def test_data_may_follow_the_last_code_run(self):
        units, _, _ = self.held(self.following_manifest())
        unit = units[0]
        self.assertEqual([(entry["section"], entry.get("input"), entry["follows"]) for entry in unit["sections"]],
                         [(".text", ".text.holdout_run_80003110", None), (".text", ".text.holdout_run_80003120", None),
                          (".rodata", None, ".text")])
        self.assertIs(sb.followed_code(unit["sections"], unit["sections"][2]), unit["sections"][1])
        # The derived object keeps .rodata whole; plan() places it right after the last run.
        unit = dict(unit, object=self.native())
        sb.link_object(unit)
        sections, symbols = sb.read_elf(unit["link_object"].read_bytes())
        self.assertEqual([(s["name"], s["size"]) for s in sections if s["flags"] & sb.SHF_ALLOC],
                         [(".text.holdout_run_80003110", 8), (".text.holdout_run_80003120", 8), (".rodata", 8)])
        pieces, defined, resolved = sb.plan(self.sections, [unit], {"src/unit.c": (sections, symbols)},
                                            {"Other": 0x80003104})
        self.assertEqual([(p["start"], p["end"], p.get("entry", {}).get("input", p.get("entry", {}).get("section")))
                          for p in pieces[".init"]],
                         [(0x80003100, 0x80003110, None), (0x80003110, 0x80003118, ".text.holdout_run_80003110"),
                          (0x80003118, 0x80003120, None), (0x80003120, 0x80003128, ".text.holdout_run_80003120"),
                          (0x80003128, 0x80003130, ".rodata"), (0x80003130, 0x80003140, None)])
        self.assertEqual(resolved, {"__holdout_80003118": 0x80003118, "Other": 0x80003104})
        # Its start is checked against the last run's end at the data's alignment.
        units, _, _ = self.held(self.following_manifest("0x8000312C", "0x80003134"))
        unit = dict(units[0], object=self.native())
        sb.link_object(unit)
        with self.assertRaisesRegex(ValueError, "must start at 0x80003128, its 4-byte alignment after .text ends "
                                                "at 0x80003128"):
            sb.plan(self.sections, [unit], {"src/unit.c": sb.read_elf(unit["link_object"].read_bytes())},
                    {"Other": 0x80003104})

    def test_data_that_follows_needs_the_code_to_end_with_a_run(self):
        # A trailing holdout would lie between the last run and the data.
        manifest = self.following_manifest(functions=("c",), runs=(("0x80003110", "0x80003120"),))
        with self.assertRaisesRegex(ValueError, "must follow .text and the unit's code must end with a linked run"):
            self.held(manifest)
        # A leading or inner holdout is fine.
        units, _, _ = self.held(self.following_manifest(functions=("a",), runs=(("0x80003118", "0x80003128"),)))
        self.assertEqual(units[0]["sections"][-1]["follows"], ".text")
        # follows names the unit's .text; another section, or a gap before the data, is refused.
        manifest = self.following_manifest()
        manifest["units"][0]["sections"][-1]["follows"] = ".init"
        with self.assertRaisesRegex(ValueError, "must follow another configured section"):
            self.held(manifest)
        manifest = self.following_manifest("0x80003130", "0x80003138")
        other = copy.deepcopy(self.manifest["units"][0])
        other.update(source="src/other.c", sections=[{"section": ".text", "placement": ".init",
                                                      "start": "0x80003128", "end": "0x8000312C"}])
        manifest["units"].append(other)
        with self.assertRaisesRegex(ValueError, "another configured range lies between it and the code it follows"):
            self.held(manifest)

    # Discarded functions: the existing link_roots.discarded practice combined with holdouts.
    def discarded_manifest(self, discarded=("z",)):
        manifest = self.held_manifest()
        manifest["units"][0]["link_roots"] = {"discarded": list(discarded), "evidence": "linker row"}
        return manifest

    def discarded_native(self, z_bind=sb.STB_LOCAL, extra=(), wind=False):
        """Sections 1 .text.a, 2 .text.z (discarded), 3 .text.b (the holdout), 4 .text.c, 5 .rodata;
        symbols 2 to 6 are the section symbols, then a=7, z=8, b=9, c=10, Label=11, Other=12 and,
        with `wind`, the undefined Wind=13 that z calls. `extra` adds (section, offset, symbol, type)
        relocations."""
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        path = Path(temporary.name) / "unit.o"
        code = [dict(text(8), name=".text.a", data=bytes(range(8))),
                dict(text(8), name=".text.z", data=bytes(range(0x80, 0x88))),
                dict(text(12), name=".text.b", data=bytes(range(0x40, 0x4C))),
                dict(text(8), name=".text.c", data=bytes(range(8, 16)))]
        symbols = [{"name": "a", "value": 0, "size": 8, "shndx": 1, "type": sb.STT_FUNC},
                   {"name": "z", "value": 0, "size": 8, "shndx": 2, "type": sb.STT_FUNC, "bind": z_bind},
                   {"name": "b", "value": 0, "size": 12, "shndx": 3, "type": sb.STT_FUNC},
                   {"name": "c", "value": 0, "size": 8, "shndx": 4, "type": sb.STT_FUNC, "bind": sb.STB_LOCAL},
                   {"name": "Label", "value": 4, "size": 0, "shndx": 3, "bind": sb.STB_LOCAL},
                   {"name": "Other", "value": 0, "size": 0, "shndx": 0}]
        if wind:
            symbols.append({"name": "Wind", "value": 0, "size": 0, "shndx": 0})
        sb.write_object(path, code + [rodata(8)], symbols)
        added = {}
        for section, offset, symbol, kind in extra:
            added.setdefault(section, []).append((offset, symbol, kind, 0))
        with_relocations(path, 1, [(0, 9, 10, 0), (4, 10, 10, 0)] + added.get(1, []))  # a: call b; call c
        # z: its .rodata pool; call a; with `wind`, call Wind (all dropped with z)
        with_relocations(path, 2, [(0, 6, 6, 0), (4, 7, 10, 0)] + ([(4, 13, 10, 0)] if wind else []))
        with_relocations(path, 3, [(0, 7, 10, 0)] + added.get(3, []))  # b: call a (dropped with b)
        with_relocations(path, 4, [(0, 6, 6, 0), (4, 12, 10, 0)] + added.get(4, []))  # c: .rodata; call Other
        with_relocations(path, 5, [(0, 4, 1, 4)] + added.get(5, []))  # .rodata: into b's section
        return path

    def test_manifest_discarded_functions(self):
        units, _, _ = self.held(self.discarded_manifest())
        unit = units[0]
        self.assertEqual(unit["link_roots"], {"discarded": ["z"], "evidence": "linker row"})
        # The retention link does not run for it: the derived object drops the discarded bodies.
        self.assertIsNone(sb.retention_roots(unit))
        self.assertEqual(unit["holdouts"], [self.B])
        # Ordinary units keep their roots.
        ordinary = {"link_roots": {"symbols": ["a"], "discarded": ["z"], "evidence": "x"}, "holdouts": None}
        self.assertEqual(sb.retention_roots(ordinary), ["a"])
        self.assertIsNone(sb.retention_roots({"link_roots": None}))

    def test_discarded_function_shapes(self):
        for roots in ({"symbols": ["a"], "discarded": ["z"], "evidence": "x"}, {"discarded": [], "evidence": "x"},
                      {"discarded": ["z"], "evidence": " "}, {"discarded": ["z"]}, {"discarded": "z", "evidence": "x"},
                      {"discarded": ["z", "z"], "evidence": "x"}, {"discarded": ["not a name"], "evidence": "x"},
                      ["z"]):
            manifest = self.held_manifest()
            manifest["units"][0]["link_roots"] = roots
            with self.subTest(roots=roots), self.assertRaisesRegex(ValueError, "without symbols"):
                self.held(manifest)
        # A discarded function has no target range: not a holdout, a registered function or a neutral label.
        for name in ("b", "a", "fn_80003130"):
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, f"discarded function {name} has a "
                                                                             "target range"):
                self.held(self.discarded_manifest((name,)))
        # folded may go next to discarded functions, but a discarded function is not folded.
        manifest = self.discarded_manifest()
        manifest["units"][0]["folded"] = {"symbols": {"x": "0x80003130"}, "evidence": "x"}
        self.assertEqual(self.held(manifest)[0][0]["folded"], {"x": 0x80003130})
        manifest["units"][0]["folded"] = {"symbols": {"z": "0x80003130"}, "evidence": "x"}
        with self.assertRaisesRegex(ValueError, "folded symbol cannot be a registered function or a discarded"):
            self.held(manifest)
        # kept_locals next to discarded functions loads. "x" is no compiled symbol: this checks
        # manifest loading only (test_holdouts_may_keep_a_local_of_a_linked_run accepts a real one).
        manifest = self.discarded_manifest()
        manifest["units"][0]["kept_locals"] = {"symbols": {"x": "0x80003110"}, "evidence": "x"}
        self.assertEqual(self.held(manifest)[0][0]["kept_locals"], {"x": 0x80003110})
        # A discarded function cannot be kept: the derived object no longer defines it.
        manifest = self.discarded_manifest()
        manifest["units"][0]["kept_locals"] = {"symbols": {"z": "0x80003110"}, "evidence": "x"}
        unit = dict(self.held(manifest)[0][0], object=self.discarded_native())
        with self.assertRaisesRegex(ValueError, "Kept local z is not one local function"):
            sb.link_object(unit)

    def test_derived_object_drops_discarded_functions(self):
        units, _, _ = self.held(self.discarded_manifest())
        unit = dict(units[0], object=self.discarded_native())
        sb.link_object(unit)
        # z takes no address: the compiled order goes on from a to the holdout b.
        self.assertEqual(unit["held"], {"dropped": [dict(self.B, compiled=12)],
                                        "discarded": {"z": 8}, "discarded_globals": [], "folded": [],
                                        "globals": {"b": 0x80003118},
                                        "linked": {"a": 0x80003110, "c": 0x80003120}})
        derived = unit["link_object"].read_bytes()
        sections, symbols = sb.read_elf(derived)
        self.assertEqual([(s["name"], s["size"]) for s in sections if s["flags"] & sb.SHF_ALLOC],
                         [(".text.holdout_run_80003110", 8), (".text.holdout_run_80003120", 8), (".rodata", 8)])
        self.assertNotIn("z", {s["name"] for s in symbols})
        # z's relocations (its pool, its call) go with it; .rodata keeps its bytes.
        self.assertEqual(relocations(derived), [(0, "__holdout_80003118", 10, 0), (4, "c", 10, 0),
                                                (0, "", 6, 0), (4, "Other", 10, 0),
                                                (0, "__holdout_80003118", 1, 4)])
        # Without the declaration, z is a compiled function that fits no run.
        units, _, _ = self.held()
        with self.assertRaisesRegex(ValueError, "compiled function z at 0x80003118 does not fit"):
            sb.link_object(dict(units[0], object=self.discarded_native()))

    def test_discarded_functions_are_unreferenced(self):
        units, _, _ = self.held(self.discarded_manifest(("y",)))
        with self.assertRaisesRegex(ValueError, "discarded function y is not one compiled function"):
            sb.link_object(dict(units[0], object=self.discarded_native()))
        # Kept code or data, or a holdout (its code is in the target), that reaches z fails,
        # whether by z's symbol or its section's.
        units, _, _ = self.held(self.discarded_manifest())
        for extra, where in (((4, 4, 8, 10),), ".text.c"), (((5, 4, 3, 1),), ".rodata"), \
                (((1, 0, 8, 10),), ".text.a"), (((3, 4, 8, 10),), ".text.b"):
            with self.subTest(where=where), \
                    self.assertRaisesRegex(ValueError, f"discarded function z is referenced from {where}"):
                sb.link_object(dict(units[0], object=self.discarded_native(extra=extra)))

    def test_references_only_discarded_functions_need_are_dropped(self):
        units, _, _ = self.held(self.discarded_manifest())
        unit = dict(units[0], object=self.discarded_native(wind=True))
        sb.link_object(unit)
        derived = unit["link_object"].read_bytes()
        sections, symbols = sb.read_elf(derived)
        # z's call to Wind goes with z, and so does Wind: nothing kept needs it resolved.
        self.assertNotIn("Wind", {s["name"] for s in symbols})
        self.assertEqual(relocations(derived), [(0, "__holdout_80003118", 10, 0), (4, "c", 10, 0),
                                                (0, "", 6, 0), (4, "Other", 10, 0),
                                                (0, "__holdout_80003118", 1, 4)])
        _, _, resolved = sb.plan(self.sections, [unit], {"src/unit.c": (sections, symbols)}, {"Other": 0x80003104})
        self.assertEqual(resolved, {"__holdout_80003118": 0x80003118, "Other": 0x80003104})
        # Referenced from a run's code, a holdout's (its code is in the target) or data, Wind stays
        # and must resolve like any reference.
        for extra, where in (((4, 0, 13, 10),), ".text.c"), (((3, 4, 13, 10),), ".text.b"), \
                (((5, 4, 13, 1),), ".rodata"):
            with self.subTest(where=where):
                unit = dict(units[0], object=self.discarded_native(extra=extra, wind=True))
                sb.link_object(unit)
                objects = {"src/unit.c": sb.read_elf(unit["link_object"].read_bytes())}
                self.assertIn("Wind", {s["name"] for s in objects["src/unit.c"][1]})
                with self.assertRaisesRegex(ValueError, "unresolved symbol Wind"):
                    sb.plan(self.sections, [unit], objects, {"Other": 0x80003104})
                _, _, resolved = sb.plan(self.sections, [unit], objects, {"Other": 0x80003104, "Wind": 0x80003108})
                self.assertEqual(resolved["Wind"], 0x80003108)
        # A kept reference to the discarded function itself still fails.
        with self.assertRaisesRegex(ValueError, "discarded function z is referenced from .text.c"):
            sb.link_object(dict(units[0], object=self.discarded_native(extra=((4, 4, 8, 10),), wind=True)))

    def test_a_global_discarded_function_is_referenced_by_no_other_unit(self):
        # An out-of-line inline function that -fno-weak emits as a global (an implicit constructor
        # nothing calls) is discarded like a file-static one; no other unit may then reference it.
        units, _, _ = self.held(self.discarded_manifest())
        unit = dict(units[0], object=self.discarded_native(z_bind=sb.STB_GLOBAL))
        sb.link_object(unit)
        self.assertEqual((unit["held"]["discarded"], unit["held"]["discarded_globals"]), ({"z": 8}, ["z"]))
        objects = {"src/unit.c": sb.read_elf(unit["link_object"].read_bytes())}
        self.assertNotIn("z", {s["name"] for s in objects["src/unit.c"][1]})
        sb.plan(self.sections, [unit], objects, {"Other": 0x80003104})
        caller = {"source": "src/other.c", "sections": [], "holdouts": None}
        objects["src/other.c"] = ([], [{"name": "z", "value": 0, "size": 0, "bind": sb.STB_GLOBAL, "type": 0,
                                        "shndx": sb.SHN_UNDEF}])
        with self.assertRaisesRegex(ValueError, "discarded global function z is referenced by src/other.c"):
            sb.plan(self.sections, [unit, caller], objects, {"Other": 0x80003104})
        # Another unit defining the same global (its own copy of the inline function) is refused too.
        definer = {"source": "src/other.c", "holdouts": None, "sections": [
            {"section": ".text", "placement": ".init", "start": 0x80003130, "end": 0x80003138, "kind": "code",
             "follows": None}]}
        objects["src/other.c"] = compiled([text(8)], [{"name": "z", "value": 0, "size": 8, "shndx": 1,
                                                       "type": sb.STT_FUNC}])
        with self.assertRaisesRegex(ValueError, "discarded global function z has a definition or an address"):
            sb.plan(self.sections, [unit, definer], objects, {"Other": 0x80003104})
        del objects["src/other.c"]
        with self.assertRaisesRegex(ValueError, "discarded global function z has a definition or an address"):
            sb.plan(self.sections, [unit], objects, {"Other": 0x80003104, "z": 0x80003108})
        # Referenced from kept code it still fails, global or not.
        with self.assertRaisesRegex(ValueError, "discarded function z is referenced from .text.c"):
            sb.link_object(dict(units[0], object=self.discarded_native(z_bind=sb.STB_GLOBAL, extra=((4, 4, 8, 10),))))

    def folded_manifest(self, symbols=None):
        manifest = self.held_manifest()
        manifest["units"][0]["folded"] = {"symbols": symbols or {"f": "0x80003100", "Vt": "0x80004000"},
                                          "evidence": "another file's copies"}
        return manifest

    def folded_native(self, f_code=bytes(range(0x90, 0x9C)), extra=(), b_code=bytes(range(0x40, 0x4C)),
                      b_relocations=((0, 7, 10),)):
        """Sections 1 .text.a, 2 .text.b (the holdout), 3 .text.f (a local inline destructor the
        target folds into another file's copy), 4 .text.c, 5 .rodata (the local table Vt, whose
        second word points to f); symbols 2 to 6 are the section symbols, then a=7, b=8, f=9, c=10,
        Vt=11, Other=12. `extra` adds (offset, symbol, type) relocations to c; `b_code` and
        `b_relocations` (offset, symbol, type) replace the holdout's body (by default: call a)."""
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        path = Path(temporary.name) / "unit.o"
        code = [dict(text(8), name=".text.a", data=bytes(range(8))),
                dict(text(len(b_code)), name=".text.b", data=b_code),
                dict(text(12), name=".text.f", data=f_code),
                dict(text(8), name=".text.c", data=bytes(range(8, 16)))]
        symbols = [{"name": "a", "value": 0, "size": 8, "shndx": 1, "type": sb.STT_FUNC},
                   {"name": "b", "value": 0, "size": len(b_code), "shndx": 2, "type": sb.STT_FUNC},
                   {"name": "f", "value": 0, "size": 12, "shndx": 3, "type": sb.STT_FUNC, "bind": sb.STB_LOCAL},
                   {"name": "c", "value": 0, "size": 8, "shndx": 4, "type": sb.STT_FUNC, "bind": sb.STB_LOCAL},
                   {"name": "Vt", "value": 0, "size": 8, "shndx": 5, "type": sb.STT_OBJECT, "bind": sb.STB_LOCAL},
                   {"name": "Other", "value": 0, "size": 0, "shndx": 0}]
        sb.write_object(path, code + [rodata(8)], symbols)
        with_relocations(path, 1, [(0, 8, 10, 0), (4, 11, 6, 0)])               # a: call b; Vt
        with_relocations(path, 2, [(at, symbol, kind, 0) for at, symbol, kind in b_relocations])
        with_relocations(path, 3, [(2, 11, 6, 0), (6, 11, 4, 0), (8, 10, 10, 0)])  # f: lis/addi Vt; call c
        with_relocations(path, 4, [(4, 12, 10, 0)] + [(at, symbol, kind, 0) for at, symbol, kind in extra])
        with_relocations(path, 5, [(4, 9, 1, 0)])                               # Vt: its slot holds f
        return path

    def test_holdouts_may_fold_a_local_duplicate(self):
        units, _, _ = self.held(self.folded_manifest())
        unit = dict(units[0], object=self.folded_native())
        sb.link_object(unit)
        # Folded first, then held out: f has no code of its own and takes no address.
        self.assertEqual(unit["folded_object"], unit["object"].with_suffix(".folded.o"))
        self.assertEqual(unit["link_object"], unit["object"].with_suffix(".holdouts.o"))
        self.assertEqual(sorted(unit["folds"]), ["Vt", "f"])
        self.assertEqual(unit["held"], {"dropped": [dict(self.B, compiled=12)], "discarded": {},
                                        "discarded_globals": [], "folded": ["f"],
                                        "globals": {"b": 0x80003118},
                                        "linked": {"a": 0x80003110, "c": 0x80003120}})
        derived = unit["link_object"].read_bytes()
        sections, symbols = sb.read_elf(derived)
        self.assertEqual([(s["name"], s["size"]) for s in sections if s["flags"] & sb.SHF_ALLOC],
                         [(".text.holdout_run_80003110", 8), (".text.holdout_run_80003120", 8), (".rodata", 8)])
        self.assertNotIn("f", {s["name"] for s in symbols})
        # Every reference to f or Vt names the folded reference; Vt's bytes stay, unreferenced.
        self.assertIn("Vt", {s["name"] for s in symbols})
        self.assertEqual(relocations(derived), [(0, "__holdout_80003118", 10, 0), (4, "__folded_Vt", 6, 0),
                                                (4, "Other", 10, 0), (4, "__folded_f", 1, 0)])
        _, _, resolved = sb.plan(self.sections, [unit], {"src/unit.c": (sections, symbols)}, {"Other": 0x80003104})
        self.assertEqual(resolved, {"__holdout_80003118": 0x80003118, "__folded_Vt": 0x80004000,
                                    "__folded_f": 0x80003100, "Other": 0x80003104})
        # The unreferenced copy of Vt, linked whole in .rodata at 0x80004008, must equal the table it
        # folds into at 0x80004000.
        result = bytearray(self.binary)
        result[0x148:0x150] = bytes(range(0xA0, 0xA8))
        with self.assertRaisesRegex(ValueError, "folded object Vt at 0x80004008 differs from the target bytes "
                                                "at 0x80004000"):
            sb.check_folded_objects(unit, self.binary, bytes(result))
        binary = bytearray(self.binary)
        binary[0x140:0x148] = bytes(range(0xA0, 0xA8))
        sb.check_folded_objects(unit, bytes(binary), bytes(result))
        # Without the fold, f is a compiled function in the code order and the runs do not fit it.
        units, _, _ = self.held()
        with self.assertRaisesRegex(ValueError, "does not fit a configured code run"):
            sb.link_object(dict(units[0], object=self.folded_native()))
        # A reference into f through its section symbol is refused, as for any fold.
        units, _, _ = self.held(self.folded_manifest())
        with self.assertRaisesRegex(ValueError, "reaches a folded extent through another symbol"):
            sb.link_object(dict(units[0], object=self.folded_native(extra=((0, 4, 10),))))

    def test_a_holdout_of_a_folding_unit_is_linked_alone_against_the_folded_copies(self):
        compilers = toolchain.recorded("compilers")
        compiler = compilers / "ProDG/3.9.3" if compilers else sb.ROOT / "build/toolchain/ProDG/3.9.3"
        wrapper = toolchain.recorded("wibo") or sb.ROOT / "build/toolchain/wibo"
        if not ((compiler / "ngcld.exe").is_file() and wrapper.is_file()):
            self.skipTest("The pinned linker is installed by build.py configure")
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        # The holdout b, of its target's 8 bytes: li r3,Vt@l; then bl a (symbol 7) or bl f (symbol 9,
        # folded). Linked alone it must address the table Vt folds into (0x80004000), not this unit's
        # copy (0x80004008), and call f at its fold address 0x80003100.
        for callee, call in ((7, "4bfffff5"), (9, "4bffffe5")):
            with self.subTest(callee=callee):
                units, _, _ = self.held(self.folded_manifest())
                unit = dict(units[0], object=self.folded_native(
                    b_code=bytes.fromhex("3860000048000001"),
                    b_relocations=((2, 11, 4), (4, callee, 10))))
                sb.link_object(unit)
                _, defined, resolved = sb.plan(self.sections, [unit], {"src/unit.c": sb.read_elf(
                    unit["link_object"].read_bytes())}, {"Other": 0x80003104})
                references = {"Other": 0x80003104, **resolved,
                              **{name: value for name, (value, _) in defined.items()}}
                binary = bytearray(self.binary)
                binary[0x118:0x120] = bytes.fromhex("38604000" + call)
                # Exact against the folded copies, so it is no holdout.
                with patch.object(sb, "BUILD", Path(temporary.name) / f"exact_{callee}"), \
                        self.assertRaisesRegex(ValueError, "holdout b 0x80003118 is exact; link it"):
                    sb.check_holdouts(unit, TARGET, self.sections, bytes(binary), references, compiler, wrapper)
                # The unit's own copy of Vt is not what the target loads.
                binary[0x118:0x120] = bytes.fromhex("38604008" + call)
                with patch.object(sb, "BUILD", Path(temporary.name) / f"held_{callee}"):
                    sb.check_holdouts(unit, TARGET, self.sections, bytes(binary), references, compiler, wrapper)

    def test_a_folded_body_in_a_holdouts_unit_is_linked_alone_at_its_fold_address(self):
        compilers = toolchain.recorded("compilers")
        compiler = compilers / "ProDG/3.9.3" if compilers else sb.ROOT / "build/toolchain/ProDG/3.9.3"
        wrapper = toolchain.recorded("wibo") or sb.ROOT / "build/toolchain/wibo"
        if not ((compiler / "ngcld.exe").is_file() and wrapper.is_file()):
            self.skipTest("The pinned linker is installed by build.py configure")
        # f: lis r3,Vt@ha; addi r3,r3,Vt@l; bl c. Folded at 0x80003100, it loads 0x80004000 (the
        # copy folded into) and calls c where c is linked (0x80003120).
        units, _, _ = self.held(self.folded_manifest())
        unit = dict(units[0], object=self.folded_native(f_code=bytes.fromhex("3c6000003863000048000001")))
        sb.link_object(unit)
        _, defined, resolved = sb.plan(self.sections, [unit], {"src/unit.c": sb.read_elf(
            unit["link_object"].read_bytes())}, {"Other": 0x80003104})
        references = {"Other": 0x80003104, **resolved, **{name: value for name, (value, _) in defined.items()}}
        binary = bytearray(self.binary)
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        with patch.object(sb, "BUILD", Path(temporary.name) / "a"), \
                self.assertRaisesRegex(ValueError, "folded function f differs from the target bytes at 0x80003100"):
            sb.check_folded_functions(unit, TARGET, self.sections, bytes(binary), references, compiler, wrapper)
        binary[0x100:0x10C] = bytes.fromhex("3c6080003863400048000019")
        with patch.object(sb, "BUILD", Path(temporary.name) / "b"):
            sb.check_folded_functions(unit, TARGET, self.sections, bytes(binary), references, compiler, wrapper)


class ReadOnlyDataAfterCode(Fixture):
    """A unit's read-only data may be configured directly after its own code in a code section."""

    def setUp(self):
        super().setUp()
        binary = bytearray(self.binary)
        binary[0x11C:0x120] = bytes(4)  # zero padding 0x8000311C-0x80003120 in .init
        self.sections = sb.target_sections(bytes(binary), TARGET, {})
        self.manifest["units"][0]["sections"] = [
            {"section": ".text", "placement": ".init", "start": "0x80003110", "end": "0x8000311C"},
            {"section": ".rodata", "placement": ".init", "start": "0x80003120", "end": "0x80003128",
             "follows": ".text"}]

    def objects(self, data=None):
        symbols = [{"name": "Unit_Function", "value": 0, "shndx": 1, "type": sb.STT_FUNC, "size": 12},
                   {"name": "Unit_Table", "value": 0, "shndx": 2, "type": 1, "size": 8}]
        return {"src/unit.c": compiled([text(12), data or rodata(8, align=8)], symbols)}

    def test_configured_read_only_data_follows_its_code(self):
        units, externals, _ = self.load()
        objects = self.objects()
        pieces, defined, _ = sb.plan(self.sections, units, objects, externals)
        layout = [(hex(p["start"]), hex(p["end"]), p.get("unit")) for p in pieces[".init"]]
        # No original piece covers the padding: the data's own alignment produces it.
        self.assertEqual(layout, [("0x80003100", "0x80003110", None),
                                  ("0x80003110", "0x8000311c", "src/unit.c"),
                                  ("0x80003120", "0x80003128", "src/unit.c"),
                                  ("0x80003128", "0x80003140", None)])
        self.assertEqual(defined, {"Unit_Function": (0x80003110, "src/unit.c"),
                                   "Unit_Table": (0x80003120, "src/unit.c")})
        functions = sb.compiled_functions(units[0], objects["src/unit.c"])
        self.assertEqual([f["symbol"] for f in functions], ["Unit_Function"])
        function = {"name": "Misplaced", "value": 0, "shndx": 2, "type": sb.STT_FUNC, "size": 4}
        with self.assertRaisesRegex(ValueError, "no code placement"):
            sb.compiled_functions(units[0], ([], [function]))

    def test_data_in_code_needs_an_explicit_read_only_configuration(self):
        manifest = copy.deepcopy(self.manifest)
        del manifest["units"][0]["sections"][1]["follows"]
        with self.assertRaisesRegex(ValueError, "cannot be placed in code section .init"):
            self.plan(self.objects(), manifest)
        writable = {"name": ".rodata", "type": sb.SHT_PROGBITS, "flags": sb.SHF_ALLOC | sb.SHF_WRITE,
                    "size": 8, "align": 8, "data": bytes(8)}
        with self.assertRaisesRegex(ValueError, "cannot be placed in code section .init"):
            self.plan(self.objects(writable))
        uninitialized = {"name": ".rodata", "type": sb.SHT_NOBITS, "flags": sb.SHF_ALLOC,
                         "size": 8, "align": 8}
        with self.assertRaisesRegex(ValueError, "cannot be placed in code section .init"):
            self.plan(self.objects(uninitialized))
        executable = dict(rodata(8, align=8), flags=sb.SHF_ALLOC | sb.SHF_EXECINSTR)
        with self.assertRaisesRegex(ValueError, "cannot be placed in code section .init"):
            self.plan(self.objects(executable))

    def test_follows_names_earlier_code_of_the_same_unit(self):
        cases = [(1, {"follows": ".missing"}, "must follow another configured section"),
                 (1, {"follows": ".rodata"}, "must follow another configured section"),
                 (1, {"follows": 1}, "applies only to data placed in a code section"),
                 (0, {"start": "0x80003128", "end": "0x80003134"}, "must follow another configured section"),
                 (1, {"placement": ".data2", "start": "0x80004000", "end": "0x80004008"},
                  "applies only to data placed in a code section")]
        for index, change, message in cases:
            manifest = copy.deepcopy(self.manifest)
            manifest["units"][0]["sections"][index].update(change)
            if index == 0:
                manifest["units"][0]["sections"][1].update(start="0x80003110", end="0x80003118")
            with self.subTest(change=change), self.assertRaisesRegex(ValueError, message):
                self.load(manifest)
        manifest = copy.deepcopy(self.manifest)
        manifest["units"].append({"source": "src/other.c", "profile": "library", "evidence": "x",
                                  "sections": [{"section": ".text", "placement": ".init",
                                                "start": "0x8000311C", "end": "0x80003120"}]})
        with self.assertRaisesRegex(ValueError, "lies between it and the code it follows"):
            self.load(manifest)
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["sections"][0]["follows"] = ".rodata"
        with self.assertRaisesRegex(ValueError, "must follow another configured section"):
            self.load(manifest)

    def test_data_must_start_at_its_alignment_after_the_code(self):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["sections"][1].update(start="0x80003128", end="0x80003130")
        with self.assertRaisesRegex(ValueError, "must start at 0x80003120, its 8-byte alignment"):
            self.plan(self.objects(), manifest)
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["sections"][1].update(start="0x8000311C", end="0x80003124")
        with self.assertRaisesRegex(ValueError, "alignment 8 does not fit"):
            self.plan(self.objects(), manifest)
        # With 4-byte alignment the data would start directly after the code.
        with self.assertRaisesRegex(ValueError, "must start at 0x8000311C, its 4-byte alignment"):
            self.plan(self.objects(rodata(8, align=4)))

    def test_padding_before_the_data_must_be_zero_in_the_target(self):
        self.sections = sb.target_sections(self.binary, TARGET, {})
        with self.assertRaisesRegex(ValueError, "padding 0x8000311C-0x80003120 before .rodata is not zero"):
            self.plan(self.objects())


class Build(unittest.TestCase):
    """Drive the complete build with mocked tool stages."""

    def run_build(self, output_bytes, link=True, units=True, mutate_native=False, extra=(), evidence=None):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        root = Path(temporary.name)
        binary = synthetic_dol()
        target = dict(TARGET, size=len(binary), sha1=hashlib.sha1(binary).hexdigest())
        (root / "config/GN7E69-rev0").mkdir(parents=True)
        (root / "tools").mkdir()
        (root / "src").mkdir()
        (root / "config/GN7E69-rev0/baseline.json").write_text(json.dumps(target))
        (root / "config/GN7E69-rev0/analysis.json").write_text(json.dumps({"output_sections": {}}))
        (root / "tools/compiler-tools.json").write_text(json.dumps({"compiler_version": "3.9.3"}))
        (root / "tools/baseline-tools.json").write_text("{}")
        (root / "src/unit.c").write_text("int unit;\n")
        manifest = {"schema": 1, "target": "GN7E69-rev0", "compiler": "3.9.3", "include_dirs": [],
                    "profiles": {"library": {"flags": ["-O2"], "evidence": "locator"}}, "externals": {},
                    "units": [{"source": "src/unit.c", "profile": "library", "evidence": "locator",
                               "sections": [{"section": ".text", "placement": ".init",
                                             "start": "0x80003110", "end": "0x80003118"}, *extra]}]
                    if units else []}
        manifest_path = root / "config/GN7E69-rev0/units.json"
        manifest_path.write_text(json.dumps(manifest))
        if evidence:
            (root / "config/GN7E69-rev0/evidence.tsv").write_text(evidence)
        original = root / "main.dol"
        original.write_bytes(binary)
        build = root / "build/source"
        report = build / "report.json"

        def stage(command, **kwargs):
            if command[-1].startswith("@"):
                import shlex
                command = command[:2] + shlex.split(Path(command[-1][1:]).read_text())
            if "-c" in command:
                obj = Path(command[command.index("-o") + 1])
                sb.write_object(obj, [text(8)], [{"name": "Unit_Function", "value": 0, "shndx": 1}])
                Path(command[command.index("--depfile") + 1]).write_text(
                    f"unit.o: {root / 'src/unit.c'}\n")
            elif "-T" in command and link:
                sb.write_object(Path(command[command.index("-o") + 1]), [text(4)],
                                [{"name": "Unit_Function", "value": 0x80003110, "shndx": sb.SHN_ABS}])
                if mutate_native:
                    native = next((build / "obj").glob("*.o"))
                    with native.open("ab") as output:
                        output.write(b"changed by tool")
            elif "elf2dol" in command:
                Path(command[-1]).write_bytes(output_bytes(binary))
            return type("Result", (), {"returncode": 0})()

        with patch.object(sb, "ROOT", root), patch.object(sb, "BUILD", build), \
                patch.object(sb.setup_compiler, "setup", return_value=(root / "cc", root / "wibo")), \
                patch.object(sb.baseline, "get_tool", return_value=root / "dtk"), \
                patch.object(sb.subprocess, "run", side_effect=stage):
            try:
                return sb.build(original, manifest_path, report), report
            except RuntimeError as error:
                return error, report

    def test_identical_output_reports_matched_unit_bytes(self):
        result, path = self.run_build(lambda binary: binary)
        self.assertEqual(result["complete"], "identical")
        self.assertEqual(result["totals"], {"code": {"linked": 8, "matched": 8},
                                            "data": {"linked": 0, "matched": 0}})
        self.assertEqual(result["units"][0]["dependencies"], {"src/unit.c": result["units"][0]["source_sha256"]})
        self.assertEqual(json.loads(path.read_text()), result)

    def test_zero_units_still_verify_the_complete_target(self):
        result, _ = self.run_build(lambda binary: binary, units=False)
        self.assertEqual(result["units"], [])
        self.assertEqual(result["totals"]["code"], {"linked": 0, "matched": 0})

    def test_mismatching_output_never_claims_matched_bytes(self):
        def corrupt(binary):
            changed = bytearray(binary)
            changed[0x100 + 0x30] ^= 0xFF
            return bytes(changed)
        error, path = self.run_build(corrupt)
        self.assertIsInstance(error, RuntimeError)
        report = json.loads(path.read_text())
        self.assertEqual(report["complete"], "mismatch")
        self.assertEqual(report["totals"]["code"], {"linked": 8, "matched": 0})
        self.assertEqual(report["units"][0]["sections"][0]["status"], "range-identical")

    def test_changed_native_linker_input_is_rejected_before_progress(self):
        error, path = self.run_build(lambda binary: binary, mutate_native=True)
        self.assertRegex(str(error), "native compiler object")
        self.assertFalse(path.exists())

    def test_linker_must_produce_a_fresh_elf(self):
        error, path = self.run_build(lambda binary: binary, link=False)
        self.assertRegex(str(error), "fresh ELF")
        self.assertFalse(path.exists())

    def test_data_after_code_cannot_cover_an_evidence_function(self):
        # Review of PR #78: target instruction words compiled as a const array must not be
        # credited as matched data after code where evidence records a function.
        follower = {"section": ".rodata", "placement": ".init", "start": "0x80003118", "end": "0x80003120",
                    "follows": ".text"}
        header = "kind\tstart\tend\tsubject\torigin\tstart_boundary\tend_boundary\tevidence\n"
        block = "data\t0x80003118\t0x80003120\tdata_80003118\ttarget\texact\texact\tfixture\n"
        function = "function\t0x8000311C\t0x80003124\tfn_8000311C\ttarget\texact\texact\tfixture\n"
        with self.assertRaisesRegex(ValueError, "overlaps function fn_8000311C 0x8000311C-0x80003124"):
            self.run_build(lambda binary: binary, extra=[follower], evidence=header + block + function)

    def test_data_after_code_must_be_an_exact_evidence_data_block(self):
        # Hostile recheck of PR #78: code with no inventory candidate and no evidence row must not
        # be claimable as data after code.
        follower = {"section": ".rodata", "placement": ".init", "start": "0x80003118", "end": "0x80003120",
                    "follows": ".text"}
        header = "kind\tstart\tend\tsubject\torigin\tstart_boundary\tend_boundary\tevidence\n"
        for rows in ("", "data\t0x80003118\t0x8000311C\tdata_80003118\ttarget\texact\texact\tfixture\n",
                     "data\t0x80003118\t0x80003120\tdata_80003118\ttarget\texact\tprovisional\tfixture\n"):
            with self.subTest(rows=rows), \
                    self.assertRaisesRegex(ValueError, "does not equal an evidence data row with exact edges"):
                self.run_build(lambda binary: binary, extra=[follower], evidence=header + rows)
        # An exact data row passes the evidence gate; this mocked compiler then emits no .rodata.
        block = "data\t0x80003118\t0x80003120\tdata_80003118\ttarget\texact\texact\tfixture\n"
        with self.assertRaisesRegex(ValueError, "configured section .rodata was not produced"):
            self.run_build(lambda binary: binary, extra=[follower], evidence=header + block)




class CompilerFunctionCoverageTests(unittest.TestCase):
    def unit(self):
        return {"source": "src/game/example.cpp", "sections": [
            {"index": 1, "kind": "code", "start": 0x80003100, "compiled": 16}]}

    def test_local_generated_and_mangled_functions_are_resolved_from_placements(self):
        symbols = [{"name": name, "type": sb.STT_FUNC, "bind": bind,
                    "shndx": 1, "value": index * 4, "size": 4}
                   for index, (name, bind) in enumerate([
                       ("Update__8UIScreenFv", sb.STB_GLOBAL),
                       ("I.src_game_example_cpp", sb.STB_LOCAL),
                       ("D.src_game_example_cpp", sb.STB_LOCAL),
                       ("fn_8000310C", sb.STB_GLOBAL)])]
        symbols += [{"name": "external", "type": sb.STT_FUNC, "bind": sb.STB_GLOBAL,
                     "shndx": sb.SHN_UNDEF, "value": 0, "size": 4},
                    {"name": "zero", "type": sb.STT_FUNC, "bind": sb.STB_LOCAL,
                     "shndx": 1, "value": 0, "size": 0}]
        functions = sb.compiled_functions(self.unit(), ([], symbols))
        self.assertEqual([function["address"] for function in functions],
                         [f"0x{0x80003100 + index * 4:08X}" for index in range(4)])
        self.assertEqual([function["symbol"] for function in functions],
                         [symbol["name"] for symbol in symbols[:4]])

    def test_holdouts_untyped_locals_count_only_in_code_placements(self):
        # holdout_object's untyped run locals are functions; a file-static .lcomm object in .sbss is
        # also an untyped sized local, and stays data.
        unit = dict(self.unit(), holdouts={"functions": []})
        unit["sections"] = unit["sections"] + [{"index": 2, "kind": "bss", "start": 0x803EC600, "compiled": 8}]
        symbols = [{"name": "c", "type": 0, "bind": sb.STB_LOCAL, "shndx": 1, "value": 4, "size": 4},
                   {"name": "lbl_803EC614", "type": 0, "bind": sb.STB_LOCAL, "shndx": 2, "value": 4, "size": 4}]
        self.assertEqual(sb.compiled_functions(unit, ([], symbols)),
                         [{"symbol": "c", "address": "0x80003104", "size": 4}])

    def test_defined_functions_outside_placed_code_are_rejected(self):
        for shndx, value, size in ((2, 0, 4), (1, 14, 4), (1, -4, 4)):
            with self.subTest(shndx=shndx, value=value, size=size):
                symbol = {"name": "Example", "type": sb.STT_FUNC, "shndx": shndx,
                          "value": value, "size": size}
                with self.assertRaises(ValueError):
                    sb.compiled_functions(self.unit(), ([], [symbol]))



class SNBssContainerTests(unittest.TestCase):
    def setUp(self):
        self.native = {"name": ".bss", "type": sb.SHT_NOBITS, "flags": 3,
                       "size": 54, "align": 32, "index": 1}
        self.linked = {**self.native, "size": 56}
        self.object = {"name": "studio", "shndx": 1, "value": 0,
                       "size": 54, "type": 1}
        self.tag = {"name": "__sn__bss__tag__", "shndx": 1, "value": 56,
                    "size": 0, "type": 0, "bind": sb.STB_GLOBAL}

    def check(self, native=None, linked=None, symbols=None):
        return sb.sn_bss_container_size(native or self.native, linked or self.linked,
                                       symbols if symbols is not None else [self.object, self.tag])

    def test_recognizes_only_container_and_does_not_mutate_native_allocation(self):
        for size in (9, 10, 11, 13, 14, 15, 54):
            with self.subTest(size=size):
                native = {**self.native, "size": size}
                linked = {**self.linked, "size": (size + 3) & ~3}
                symbols = [{**self.object, "size": size},
                           {**self.tag, "value": linked["size"]}]
                self.assertEqual(self.check(native, linked, symbols), linked["size"])
                self.assertEqual(native["size"], size)

    def test_rejects_extra_padding_or_shortening(self):
        for size in (52, 55, 57, 64):
            with self.subTest(size=size), self.assertRaises(ValueError):
                self.check(linked={**self.linked, "size": size})

    def test_rejects_initialized_data_and_changed_flags_or_alignment(self):
        for changes in ({"type": sb.SHT_PROGBITS}, {"name": ".data"},
                        {"flags": 1}, {"align": 4}):
            with self.subTest(changes=changes), self.assertRaises(ValueError):
                self.check(linked={**self.linked, **changes})

    def test_requires_exact_unique_zero_size_end_tag(self):
        for symbols in ([self.object], [self.object, self.tag, self.tag],
                        [self.object, {**self.tag, "value": 54}],
                        [self.object, {**self.tag, "size": 2}],
                        [self.object, {**self.tag, "type": 1}],
                        [self.object, {**self.tag, "bind": sb.STB_LOCAL}]):
            with self.subTest(symbols=symbols), self.assertRaises(ValueError):
                self.check(symbols=symbols)

    def test_rejects_owned_symbols_in_container_tail(self):
        for symbol in ({**self.object, "size": 56},
                       {**self.object, "value": 1},
                       {**self.object, "name": "padding", "value": 54, "size": 2},
                       {**self.object, "name": "end", "value": 55, "size": 0}):
            with self.subTest(symbol=symbol), self.assertRaises(ValueError):
                self.check(symbols=[symbol, self.tag])

    def test_rejects_aligned_native_size_as_a_rounding_exception(self):
        with self.assertRaises(ValueError):
            self.check(native={**self.native, "size": 56})


def data(size, align=4, name=".data", contents=None):
    return {"name": name, "type": sb.SHT_PROGBITS, "flags": sb.SHF_ALLOC | sb.SHF_WRITE, "size": size,
            "align": align, "data": contents if contents is not None else bytes(size)}


class ExtractedAssets(Fixture):
    """A data object whose initial bytes the build extracts from the original executable (owner
    ruling of 2026-12-03), such as the system font image of src/engine/llFileioFont.c."""

    ROW = {"symbol": "_SystemFont", "start": "0x80004008", "end": "0x8000400E", "file": "font.inc"}

    def asset_manifest(self, rows=None):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0] = {"source": "src/font.c", "profile": "library", "evidence": "unit locator",
                                "sections": [{"section": ".data", "placement": ".data2",
                                              "start": "0x80004008", "end": "0x80004010"}],
                                "assets": [dict(self.ROW)] if rows is None else rows}
        return manifest

    def test_manifest_assets(self):
        units, _, _ = self.load(self.asset_manifest())
        self.assertEqual(units[0]["assets"], [{"symbol": "_SystemFont", "start": 0x80004008, "end": 0x8000400E,
                                               "file": "font.inc"}])
        self.assertIsNone(self.load()[0][0]["assets"])
        for rows, message in (([], "must list"), ([{**self.ROW, "extra": 1}], "need symbol"),
                              ([{k: v for k, v in self.ROW.items() if k != "file"}], "need symbol"),
                              ([dict(self.ROW, symbol="lbl_80004008")], "descriptive name"),
                              ([dict(self.ROW, file="../font.inc")], "plain .inc"),
                              ([dict(self.ROW, file="font.h")], "plain .inc"),
                              ([dict(self.ROW, end="0x80004014")], "initialized-data ranges"),
                              ([dict(self.ROW, start="0x8000400E", end="0x8000400E")], "initialized-data ranges"),
                              ([self.ROW, dict(self.ROW, start="0x8000400C", end="0x80004010", symbol="b",
                                               file="b.inc")], "overlap"),
                              ([self.ROW, dict(self.ROW, start="0x8000400E", end="0x80004010", file="b.inc")],
                               "overlap")):
            with self.subTest(rows=rows), self.assertRaisesRegex(ValueError, message):
                self.load(self.asset_manifest(rows))
        # Never code: an asset in the unit's code range is refused.
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["assets"] = [dict(self.ROW, start="0x80003110", end="0x80003118")]
        with self.assertRaisesRegex(ValueError, "initialized-data ranges"):
            self.load(manifest)
        # One include file per asset across the manifest.
        manifest = self.asset_manifest()
        manifest["units"].append({"source": "src/other.c", "profile": "library", "evidence": "unit locator",
                                  "sections": [{"section": ".data", "placement": ".data2",
                                                "start": "0x80004010", "end": "0x80004018"}],
                                  "assets": [dict(self.ROW, symbol="other", start="0x80004010",
                                                  end="0x80004018")]})
        with self.assertRaisesRegex(ValueError, "already used"):
            self.load(manifest)

    def test_an_asset_needs_its_exact_evidence_row(self):
        units, _, _ = self.load(self.asset_manifest())
        sb.check_assets(units, {(0x80004008, 0x8000400E)})
        for rows in (set(), {(0x80004008, 0x80004010)}):
            with self.subTest(rows=rows), self.assertRaisesRegex(ValueError, "evidence data row"):
                sb.check_assets(units, rows)

    def test_asset_bytes_come_from_the_original(self):
        units, _, _ = self.load(self.asset_manifest())
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        with patch.object(sb, "ASSETS", Path(temporary.name) / "assets"):
            sb.write_assets(units, self.sections)
            written = (sb.ASSETS / "font.inc").read_text()
            # .data2 holds bytes 0x80-0x9F from 0x80004000.
            self.assertEqual(written.splitlines()[1], "0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D,")
            # A generated file no unit configures any more is removed; any other file is left alone.
            (sb.ASSETS / "old.inc").write_text("/* Generated by tools/source_build.py from the original */\n")
            (sb.ASSETS / "mine.inc").write_text("0x01,\n")
            sb.write_assets(units, self.sections)
            self.assertEqual(sorted(path.name for path in sb.ASSETS.iterdir()), ["font.inc", "mine.inc"])
            unit = dict(units[0], flags=[], path=sb.ROOT / "src/font.c", compile_path=None, include_dirs=[])
            (sb.ASSETS / "font.inc").unlink()
            with self.assertRaisesRegex(RuntimeError, "extracted assets"):
                sb.compile_unit(unit, None, None, None, [])

    def test_the_compiled_object_must_define_the_asset_extent(self):
        symbol = {"name": "_SystemFont", "value": 0, "size": 6, "shndx": 1, "type": sb.STT_OBJECT}
        self.plan({"src/font.c": compiled([data(8)], [symbol])}, self.asset_manifest())
        for changed in ({"size": 8}, {"value": 2}, {"name": "_Other"}, {"type": sb.STT_FUNC}):
            with self.subTest(changed=changed), self.assertRaisesRegex(ValueError, "not one compiled object"):
                self.plan({"src/font.c": compiled([data(8)], [dict(symbol, **changed)])}, self.asset_manifest())


class CodelessUnits(Fixture):
    """A unit whose every function the linker discards links only its data (owner ruling of 2026-12-03)."""

    def codeless_manifest(self, roots=None, sections=None):
        manifest = copy.deepcopy(self.manifest)
        manifest["units"][0]["sections"] = sections or [manifest["units"][0]["sections"][1]]
        manifest["units"][0]["link_roots"] = roots or {"symbols": [], "discarded": ["a", "b"], "evidence": "x"}
        return manifest

    def test_manifest_codeless_unit(self):
        units, _, _ = self.load(self.codeless_manifest())
        self.assertEqual(sb.retention_roots(units[0]), [])
        for roots in ({"symbols": [], "discarded": [], "evidence": "x"},
                      {"symbols": [], "evidence": "x"}):
            with self.subTest(roots=roots), self.assertRaisesRegex(ValueError, "link_roots need"):
                self.load(self.codeless_manifest(roots))
        # A unit with a code range keeps at least one function.
        with self.assertRaisesRegex(ValueError, "link_roots need"):
            self.load(self.codeless_manifest(sections=self.manifest["units"][0]["sections"]))
        # Folding needs a kept body to drop; a codeless unit cannot fold.
        manifest = self.codeless_manifest()
        manifest["units"][0]["folded"] = {"symbols": {"x": "0x80003130"}, "evidence": "x"}
        with self.assertRaisesRegex(ValueError, "link_roots need"):
            self.load(manifest)

    def test_manifest_codeless_sdk_unit(self):
        """An SDK (mwcc) unit keeps the codeless rules: a code range keeps a function, discarded
        functions are listed only without a code range, and a codeless unit cannot fold."""
        manifest = self.codeless_manifest()
        manifest["profiles"]["sdk"] = {"flags": ["-O4,p"], "compiler": "mwcc",
                                       "evidence": "SDK profile locator"}
        manifest["units"][0]["profile"] = "sdk"
        units, _, _ = self.load(manifest)
        self.assertEqual(sb.retention_roots(units[0]), [])
        self.assertEqual(units[0]["link_roots"]["discarded"], ["a", "b"])
        code = self.manifest["units"][0]["sections"]
        for name, roots, sections in (
                # A unit with a code range keeps at least one function, with or without discarded.
                ("code range, no kept function", {"symbols": [], "evidence": "x"}, code),
                ("code range, only discarded", {"symbols": [], "discarded": ["a"], "evidence": "x"}, code),
                # With a code range an SDK unit lists only its roots.
                ("code range, roots and discarded", {"symbols": ["a"], "discarded": ["b"], "evidence": "x"},
                 code),
                # Without one it names each discarded function, and the list may not be empty.
                ("codeless, no discarded", {"symbols": [], "evidence": "x"}, None),
                ("codeless, empty discarded", {"symbols": [], "discarded": [], "evidence": "x"}, None)):
            bad = copy.deepcopy(manifest)
            bad["units"][0]["link_roots"] = roots
            if sections is not None:
                bad["units"][0]["sections"] = sections
            with self.subTest(name), self.assertRaisesRegex(ValueError, "link_roots need"):
                self.load(bad)
        # Folding needs a kept body to drop; a codeless SDK unit cannot fold either.
        bad = copy.deepcopy(manifest)
        bad["units"][0]["folded"] = {"symbols": {"x": "0x80003130"}, "evidence": "x"}
        with self.assertRaisesRegex(ValueError, "link_roots need"):
            self.load(bad)

    def test_the_retention_link_keeps_only_the_static_sections(self):
        compilers = toolchain.recorded("compilers")
        compiler = compilers / "ProDG/3.9.3" if compilers else sb.ROOT / "build/toolchain/ProDG/3.9.3"
        wrapper = toolchain.recorded("wibo") or sb.ROOT / "build/toolchain/wibo"
        if not ((compiler / "ngcld.exe").is_file() and wrapper.is_file()):
            self.skipTest("The pinned linker is installed by build.py configure")
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        native = Path(temporary.name) / "unit.o"
        sb.write_object(native, [text(16), rodata(4, align=4)],
                        [{"name": "a", "value": 0, "size": 8, "shndx": 1, "type": sb.STT_FUNC},
                         {"name": "b", "value": 8, "size": 8, "shndx": 1, "type": sb.STT_FUNC},
                         {"name": "s_Table", "value": 0, "size": 4, "shndx": 2, "type": sb.STT_OBJECT,
                          "bind": sb.STB_LOCAL}])
        units, _, _ = self.load(self.codeless_manifest())
        unit = dict(units[0], object=native)
        mapped, symbols = sb.retained_layout(unit, compiler, wrapper)
        self.assertEqual([section["name"] for section in mapped], [".rodata"])
        self.assertIn("s_Table", [symbol["name"] for symbol in symbols])
        units, _, _ = self.load(self.codeless_manifest({"symbols": [], "discarded": ["a"], "evidence": "x"}))
        with self.assertRaisesRegex(ValueError, "discarded functions differ"):
            sb.retained_layout(dict(units[0], object=native), compiler, wrapper)


    def test_an_empty_root_list_keeps_no_code_in_the_final_link(self):
        objects = {"a.c": (None, [{"name": "f", "bind": sb.STB_GLOBAL, "shndx": 1},
                                  {"name": "s", "bind": sb.STB_LOCAL, "shndx": 1},
                                  {"name": "u", "bind": sb.STB_GLOBAL, "shndx": sb.SHN_UNDEF}])}
        unit = {"source": "a.c", "link_roots": None}
        self.assertEqual(sb.keep_roots({"orig"}, [unit], objects), {"orig", "f"})
        codeless = dict(unit, link_roots={"symbols": [], "discarded": ["f"], "evidence": "x"})
        self.assertEqual(sb.keep_roots({"orig"}, [codeless], objects), {"orig"})


class LinkerPadding(unittest.TestCase):
    """The linker's alignment padding before a unit's data range is credited to that unit
    (owner ruling of 2026-12-03)."""

    def setUp(self):
        contents = bytearray(0x100)
        contents[0x40:0x44] = bytes([1, 2, 3, 4])
        self.sections = [{"name": ".data", "kind": "data", "start": 0x1000, "end": 0x1100, "contents": bytes(contents)},
                         {"name": ".bss", "kind": "bss", "start": 0x2000, "end": 0x2100}]

    def unit(self, source, entries, **extra):
        return dict({"source": source, "sections": [dict({"kind": "data", "follows": None}, **entry)
                                                     for entry in entries]}, **extra)

    def test_aligned_zero_gaps_after_a_placed_object_are_padding(self):
        units = [self.unit("a.c", [{"section": ".data", "placement": ".data", "start": 0x1000, "end": 0x1004,
                                    "align": 4},
                                   {"section": ".bss", "placement": ".bss", "start": 0x2000, "end": 0x2006,
                                    "align": 4}]),
                 self.unit("b.c", [{"section": ".data", "placement": ".data", "start": 0x1020, "end": 0x1030,
                                    "align": 32},
                                   {"section": ".bss", "placement": ".bss", "start": 0x2008, "end": 0x2010,
                                    "align": 8}])]
        self.assertEqual(sb.padding_extents(self.sections, units),
                         {("b.c", 0x1020): (0x1004, 0x1020, 32), ("b.c", 0x2008): (0x2006, 0x2008, 8)})

    def test_other_gaps_are_not_padding(self):
        cases = (
            # Longer than the alignment step: an unplaced object lies between.
            ({"start": 0x1000, "end": 0x1004, "align": 4}, {"start": 0x1010, "end": 0x1014, "align": 8}),
            # Not at the first aligned boundary.
            ({"start": 0x1000, "end": 0x1004, "align": 4}, {"start": 0x1008, "end": 0x100C, "align": 4}),
            # Non-zero target bytes.
            ({"start": 0x1030, "end": 0x1042, "align": 4}, {"start": 0x1048, "end": 0x1050, "align": 8}),
            # Alignment 1, and no gap.
            ({"start": 0x1000, "end": 0x1003, "align": 4}, {"start": 0x1004, "end": 0x1008, "align": 1}),
            ({"start": 0x1000, "end": 0x1008, "align": 4}, {"start": 0x1008, "end": 0x100C, "align": 8}),
        )
        for left, right in cases:
            with self.subTest(left=left, right=right):
                units = [self.unit("a.c", [dict(left, section=".data", placement=".data")]),
                         self.unit("b.c", [dict(right, section=".data", placement=".data")])]
                self.assertEqual(sb.padding_extents(self.sections, units), {})
        # Nothing placed before the range, code, and data that follows its own code.
        units = [self.unit("b.c", [{"section": ".data", "placement": ".data", "start": 0x1020, "end": 0x1030,
                                    "align": 32}])]
        self.assertEqual(sb.padding_extents(self.sections, units), {})
        units = [self.unit("a.c", [{"section": ".data", "placement": ".data", "start": 0x1000, "end": 0x1004,
                                    "align": 4}]),
                 self.unit("b.c", [{"section": ".rodata", "placement": ".data", "start": 0x1008, "end": 0x1010,
                                    "align": 8, "follows": ".text"}])]
        self.assertEqual(sb.padding_extents(self.sections, units), {})

    def test_a_gap_holding_a_recorded_object_is_not_padding(self):
        units = [self.unit("a.c", [{"section": ".bss", "placement": ".bss", "start": 0x2000, "end": 0x2006,
                                    "align": 4}]),
                 self.unit("b.c", [{"section": ".bss", "placement": ".bss", "start": 0x2008, "end": 0x2010,
                                    "align": 8}])]
        self.assertEqual(sb.padding_extents(self.sections, units, [(0x2010, 0x2014), (0x1FF0, 0x2000)]),
                         {("b.c", 0x2008): (0x2006, 0x2008, 8)})
        for known in ([(0x2006, 0x2008)], [(0x2007, 0x2008)], [(0x2004, 0x2007)]):
            with self.subTest(known=known):
                self.assertEqual(sb.padding_extents(self.sections, units, known), {})

    def test_measure_reports_padding_and_assets(self):
        unit = {"source": "src/b.c", "compile_path": None, "path": Path(__file__), "profile": "p", "flags": [],
                "compiler": "ngcc", "dependencies": {}, "folded": {},
                "assets": [{"symbol": "_Font", "start": 0x2008, "end": 0x200C, "file": "font.inc"}],
                "sections": [{"section": ".bss", "placement": ".bss", "kind": "bss", "follows": None,
                              "start": 0x2008, "end": 0x2010, "align": 8, "compiled": 8}]}
        before = {"source": "src/a.c", "sections": [{"section": ".bss", "placement": ".bss", "kind": "bss",
                                                     "follows": None, "start": 0x2000, "end": 0x2006, "align": 4}]}
        with patch.object(sb, "compiled_functions", return_value=[]), \
                patch.object(sb, "padding_known", return_value=[]):
            padding = sb.padding_extents(self.sections, [before, unit])
            with patch.object(sb, "padding_extents", return_value=padding):
                report = sb.measure({"sha1": "0" * 40}, self.sections, [unit], b"", b"", True, {}, {"src/b.c": None})
        measured = report["units"][0]
        self.assertEqual(measured["padding_extents"], [
            {"before": ".bss", "placement": ".bss", "kind": "data", "start": "0x00002006", "end": "0x00002008",
             "align": 8, "linked": 2, "matched": 2, "status": "matched"}])
        self.assertEqual(measured["assets"], [{"symbol": "_Font", "start": "0x00002008", "end": "0x0000200C",
                                               "file": "font.inc"}])
        self.assertEqual(report["totals"]["data"], {"linked": 10, "matched": 10})

    def test_storage_extents_and_holdout_pools_bound_padding(self):
        units = [self.unit("a.c", [{"section": ".data", "placement": ".data", "start": 0x1000, "end": 0x1004,
                                    "align": 4}],
                           holdouts=[{"pool": {"section": ".data", "start": 0x1004, "end": 0x100C}}]),
                 self.unit("b.c", [{"section": ".data", "placement": ".data", "start": 0x1010, "end": 0x1018,
                                    "align": 16},
                                   {"section": ".bss", "placement": ".bss", "start": 0x2010, "end": 0x2020,
                                    "align": 16}], storage={"gCount": (0x2000, 0x2004)})]
        self.assertEqual(sb.padding_extents(self.sections, units),
                         {("b.c", 0x1010): (0x100C, 0x1010, 16), ("b.c", 0x2010): (0x2004, 0x2010, 16)})


class AlignmentFill(unittest.TestCase):
    """Zero fill that ends at the 8-byte boundary where a 4-aligned data range starts is reported
    for that range's unit (fill_extents), apart from linker padding."""

    setUp = LinkerPadding.setUp
    unit = LinkerPadding.unit

    def test_zero_gaps_ending_at_an_8_byte_boundary_are_fill(self):
        units = [self.unit("a.c", [{"section": ".data", "placement": ".data", "start": 0x1000, "end": 0x1004,
                                    "align": 4},
                                   {"section": ".bss", "placement": ".bss", "start": 0x2000, "end": 0x2001,
                                    "align": 1}]),
                 self.unit("b.c", [{"section": ".data", "placement": ".data", "start": 0x1008, "end": 0x100C,
                                    "align": 4},
                                   {"section": ".bss", "placement": ".bss", "start": 0x2008, "end": 0x2010,
                                    "align": 4}])]
        self.assertEqual(sb.fill_extents(self.sections, units),
                         {("b.c", 0x1008): (0x1004, 0x1008), ("b.c", 0x2008): (0x2001, 0x2008)})
        self.assertEqual(sb.padding_extents(self.sections, units), {})

    def test_other_gaps_are_not_fill(self):
        cases = (
            # Not at an 8-byte boundary.
            ({"start": 0x1000, "end": 0x1004, "align": 4}, {"start": 0x100C, "end": 0x1010, "align": 4}),
            # Eight bytes or more.
            ({"start": 0x1000, "end": 0x1004, "align": 4}, {"start": 0x1010, "end": 0x1014, "align": 4}),
            # Non-zero target bytes.
            ({"start": 0x1030, "end": 0x1042, "align": 4}, {"start": 0x1048, "end": 0x1050, "align": 4}),
            # The range's own alignment produces it: linker padding, not fill.
            ({"start": 0x1000, "end": 0x1004, "align": 4}, {"start": 0x1008, "end": 0x100C, "align": 8}),
            # No gap.
            ({"start": 0x1000, "end": 0x1008, "align": 4}, {"start": 0x1008, "end": 0x100C, "align": 4}),
        )
        for left, right in cases:
            with self.subTest(left=left, right=right):
                units = [self.unit("a.c", [dict(left, section=".data", placement=".data")]),
                         self.unit("b.c", [dict(right, section=".data", placement=".data")])]
                self.assertEqual(sb.fill_extents(self.sections, units), {})
        # Nothing placed before the range, and data that follows its own code.
        units = [self.unit("b.c", [{"section": ".data", "placement": ".data", "start": 0x1008, "end": 0x1010,
                                    "align": 4}])]
        self.assertEqual(sb.fill_extents(self.sections, units), {})
        units = [self.unit("a.c", [{"section": ".data", "placement": ".data", "start": 0x1000, "end": 0x1004,
                                    "align": 4}]),
                 self.unit("b.c", [{"section": ".rodata", "placement": ".data", "start": 0x1008, "end": 0x1010,
                                    "align": 4, "follows": ".text"}])]
        self.assertEqual(sb.fill_extents(self.sections, units), {})

    def test_a_gap_holding_a_recorded_object_is_not_fill(self):
        units = [self.unit("a.c", [{"section": ".bss", "placement": ".bss", "start": 0x2000, "end": 0x2004,
                                    "align": 4}]),
                 self.unit("b.c", [{"section": ".bss", "placement": ".bss", "start": 0x2008, "end": 0x2010,
                                    "align": 4}])]
        self.assertEqual(sb.fill_extents(self.sections, units, [(0x1FF0, 0x2000)]),
                         {("b.c", 0x2008): (0x2004, 0x2008)})
        self.assertEqual(sb.fill_extents(self.sections, units, [(0x2004, 0x2008)]), {})

    def test_measure_reports_fill(self):
        unit = {"source": "src/b.c", "compile_path": None, "path": Path(__file__), "profile": "p", "flags": [],
                "compiler": "ngcc", "dependencies": {}, "folded": {},
                "sections": [{"section": ".bss", "placement": ".bss", "kind": "bss", "follows": None,
                              "start": 0x2008, "end": 0x2010, "align": 4, "compiled": 8}]}
        before = {"source": "src/a.c", "sections": [{"section": ".bss", "placement": ".bss", "kind": "bss",
                                                     "follows": None, "start": 0x2000, "end": 0x2004, "align": 4}]}
        with patch.object(sb, "compiled_functions", return_value=[]), \
                patch.object(sb, "padding_known", return_value=[]):
            fill = sb.fill_extents(self.sections, [before, unit])
            with patch.object(sb, "fill_extents", return_value=fill):
                report = sb.measure({"sha1": "0" * 40}, self.sections, [unit], b"", b"", True, {}, {"src/b.c": None})
        measured = report["units"][0]
        self.assertEqual(measured["fill_extents"], [
            {"before": ".bss", "placement": ".bss", "kind": "data", "start": "0x00002004", "end": "0x00002008",
             "align": 8, "linked": 4, "matched": 4, "status": "matched"}])
        self.assertEqual(measured["padding_extents"], [])
        self.assertEqual(report["totals"]["data"], {"linked": 12, "matched": 12})


if __name__ == "__main__":
    unittest.main()
