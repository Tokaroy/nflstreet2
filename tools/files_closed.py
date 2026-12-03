#!/usr/bin/env python3
"""Count the source files that are closed, and say what keeps each other file open.

    python3 tools/files_closed.py            after `python3 build.py`; writes build/<target>/files.tsv

A file is closed (the project's done rule, Lucas 2026-11-04) when:
- linked: units.json links it and comparisons.json registers nothing in it, so every function in it
  is exact in the complete build; a file the build links with holdouts is never closed;
- its name is descriptive: not cu_<address> or any other name built on an address;
- every function and every label (data object, local static) its object defines has a descriptive
  name, classes included (a method of Class_803EC99C is not named); compiler-generated symbols
  (gcc2_compiled., _GLOBAL_.I/D wrappers, __static_initialization_and_destruction_0, numbered
  unnamed statics, CodeWarrior's @123 literals) are left out;
- each of those names has an evidence.tsv row at its address that gives it (a name, external or
  data row, or a function row from a related build or SDK signature; a function row of origin
  target or inferred only sets boundaries and never names): the function's address from the
  build, a label's from its section's linked placement. A label whose section the build did not
  place one-to-one cannot be located, and counts as not evidenced. Exception (Lucas 2026-11-04): a
  data label in the imported Nintendo SDK (src/dolphin/) carries the SDK source's own name and
  needs no row of its own; its functions still do;
- its own text writes no address-built name either: no placeholder type, label, function or local,
  whether defined in the file or elsewhere, and no #include of an address-named header (code only;
  comments, strings, assembly labels inside asm() strings and draft bodies behind
  #if defined(DECOMP_COMPARE) or #ifdef DECOMP_COMPARE are left out; SDK sources keep the SDK's
  spellings). files.tsv lists each as `uses NAME` among the
  placeholders.
The two reviews are the last part of the rule; they live on the pull requests, so this count is
what the tools can see: a file it lists as closed still needs its reviews.

A source that #includes other source files (one object holding several files, owner ruling of
2026-11-04) gets a row for each included file as well as its own (tools/included.py says which file
owns each function and label): an included file is linked when its wrapper is and none of its own
functions is held out or registered as a partial; the wrapper's row still counts the whole object.

files.tsv has one row per source file the build links or the comparisons register: whether it is
linked, named, how many functions and labels are placeholders or lack evidence, a few examples,
and `closed`. The build prints the totals.
"""
import json
from pathlib import Path
import re
import sys

import included
import naming
import source_build as sb

ROOT = Path(__file__).resolve().parents[1]
TARGET = 'GN7E69-rev0'
STT_FUNC, STT_SECTION, STT_FILE = 2, 3, 4
SDK = 'src/dolphin/'  # The imported Nintendo SDK, built with CodeWarrior.


def descriptive_file(source):
    stem = Path(source).stem
    return not naming.placeholder(stem) and not re.match(r'(?:cu|fn|unit|file|data|lbl)_', stem)


COMPARE_BLOCK = re.compile(r'#\s*(?:if\s+defined\s*\(\s*DECOMP_COMPARE\s*\)|ifdef\s+DECOMP_COMPARE)\s*(?://.*|/\*.*)?$')
CONDITIONAL = re.compile(r'#\s*(if|ifdef|ifndef|elif|else|endif)\b')
# Comments, string literals and character constants, which name nothing (an assembly routine's local
# labels such as .L_801AA68C live in its asm() strings).
NOT_CODE = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)
IDENTIFIER = re.compile(r'(?<![0-9A-Za-z_])[A-Za-z_][A-Za-z0-9_]*')
# naming.PLACEHOLDER without its `Unknown` alternative: an unidentified field keeps an unknown-field name
# (mUnknown1C, the naming rules' unk_0x1C), which is allowed; an address-built name is not.
ADDRESS_BUILT = re.compile(r'[A-Za-z]_?8[01][0-9A-Fa-f]{6}(?![0-9A-Fa-f])|(?<![A-Za-z0-9])vfn_\d+(?![A-Za-z0-9])')


def used_placeholders(path):
    """Address-built names a source file's own text uses: identifiers in its code (draft bodies behind
    #if defined(DECOMP_COMPARE) or #ifdef DECOMP_COMPARE left out, as they are not built; their #else
    branch is) and the headers it #includes.

    A file that defines only descriptive names can still be written in terms of a placeholder type,
    label or function from another file or header; it is not closed while it does (the done rule:
    every function, label and type in it is named)."""
    source = ROOT / path
    if not source.is_file():
        return []
    lines, depth = [], 0
    for line in source.read_text(errors='replace').splitlines():
        if depth:
            match = CONDITIONAL.match(line.strip())
            if match and match[1] in ('if', 'ifdef', 'ifndef'):
                depth += 1
            elif match and match[1] == 'endif':
                depth -= 1
            elif match and depth == 1:  # The #else or #elif branch of the compare block is built.
                depth = 0
            continue
        if COMPARE_BLOCK.match(line.strip()):
            depth = 1
            continue
        lines.append(line)
    # Comments go first (a commented-out #include names nothing); strings stay for the #include paths.
    text = NOT_CODE.sub(lambda match: match[0] if match[0][0] in '"\'' else ' ', '\n'.join(lines))
    used = [Path(header).name for header in INCLUDE.findall(text) if ADDRESS_BUILT.search(Path(header).stem)]
    used += [name for name in IDENTIFIER.findall(NOT_CODE.sub(' ', INCLUDE.sub(' ', text))) if ADDRESS_BUILT.search(name)]
    return list(dict.fromkeys(used))


def unit_labels(index, unit):
    """(name, address or None, is function) for each symbol the unit's object defines."""
    stem = re.sub(r'[^A-Za-z0-9]+', '_', unit['source']).strip('_')
    native = ROOT / 'build/source/obj' / f'unit{index:03d}_{stem}.o'
    if sb.sha256(native) != unit['native_object_sha256']:
        raise ValueError(f"{native.relative_to(ROOT)} differs from the build's receipt; rebuild")
    sections, symbols = sb.read_elf(native.read_bytes())
    functions = {f['symbol']: int(f['address'], 16) for f in unit['functions']}
    # A holdout (source_build.holdout_object) is not linked, but it is the file's function at its target range.
    functions.update({row['symbol']: int(row['start'], 16) for row in unit.get('holdouts') or []})
    placed = {}
    for placement in unit['sections']:
        start, end = int(placement['start'], 16), int(placement['end'], 16)
        if placement.get("compiled") == end - start:
            placed[placement['section']] = start
    found = []
    for symbol in symbols:
        name = symbol['name']
        if not name or symbol['type'] in (STT_SECTION, STT_FILE) or symbol['shndx'] in (sb.SHN_UNDEF, sb.SHN_ABS) \
                or naming.generated(name) or name.startswith('.'):
            continue
        if symbol['type'] == STT_FUNC:
            if name in functions:  # Functions the linker discarded are not in the game.
                found.append((name, functions[name], True))
            continue
        if symbol['shndx'] == sb.SHN_COMMON:
            # A COMMON symbol is located only by the unit's storage map, at the address the build defined it.
            storage = unit.get('storage') or {}
            found.append((name, int(storage[name], 16) if name in storage else None, False))
            continue
        if symbol['shndx'] >= len(sections):
            found.append((name, None, False))
            continue
        section = sections[symbol['shndx']]
        storage = unit.get('storage') or {}
        if section['type'] == sb.SHT_NOBITS and symbol['bind'] == sb.STB_LOCAL and name in storage \
                and section['name'] not in placed:
            # A file static the storage map places (source_build.common_object) is at its mapped address.
            found.append((name, int(storage[name], 16), False))
            continue
        if section['flags'] & sb.SHF_EXECINSTR:
            continue  # A label inside code (an assembly routine's local label) is not a data object.
        start = placed.get(section['name'])
        found.append((name, None if start is None else start + symbol['value'], False))
    return found


def survey(source_report=ROOT / 'build/source/report.json'):
    report = json.loads(Path(source_report).read_text())
    if report.get('complete') != 'identical':
        raise ValueError('build/source/report.json is not a verified build; run python3 build.py')
    registered = json.loads((ROOT / f'config/{TARGET}/comparisons.json').read_text())['units']
    comparisons = {u['source'] for u in registered}
    given = naming.evidence_names(ROOT / f'config/{TARGET}/evidence.tsv')
    unit_rows = [(start, end, subject) for start, end, subject, _ in sb.evidence_rows(ROOT, 'unit')]
    rows = []
    for index, unit in enumerate(report['units']):
        source = unit['source']
        # Functions the build keeps at their original bytes: the unit's holdouts, and any function
        # comparisons.json registers for the file that the build did not link.
        linked = {int(f['address'], 16) for f in unit['functions']}
        unlinked = [int(row['start'], 16) for row in unit.get('holdouts') or []]
        unlinked += [address for u in registered if u['source'] == source for f in u['functions']
                     if (address := int(f['start'], 16)) not in linked]
        labels = unit_labels(index, unit)
        owners = None
        if included.included(ROOT, source):
            # A source that #includes other source files is one object holding several files
            # (tools/included.py); each included file gets its own row beside the wrapper's.
            owners = included.Attribution(ROOT, source, unit_rows,
                                          [a for _, a, f in labels if f and a is not None] + unlinked)
        files = [source] + (owners.files if owners else [])
        tally = {path: {'unnamed': [], 'unevidenced': [], 'total': 0} for path in files}
        sdk = source.startswith(SDK)
        for name, address, function in labels:
            readable = naming.demangle(name) or name
            short = naming.base_name(readable)
            # The wrapper's row counts the whole object, as for any unit.
            charged, blamed = [source], []
            if owners and function:
                if owners.function(address) != source:  # Else the wrapper's own function, counted once.
                    charged.append(owners.function(address))
            elif owners:
                # A label goes to the one included file that names it; a problem with it is charged to
                # every included file that names it, or to all of them when neither they nor the
                # wrapper's own text do (never dropped).
                named = owners.naming(name, readable)  # [source] when only the wrapper's text names it.
                if named != [source]:
                    charged += named if len(named) == 1 else []
                    blamed = named or owners.files
            for path in charged:
                tally[path]['total'] += 1
            problem = None
            if naming.placeholder(readable) or naming.placeholder(name):
                problem = 'unnamed'
            elif function or not sdk:  # SDK data labels keep the SDK source's names (owner rule, 2026-11-04).
                names = given.get(address, set()) if address is not None else set()
                if not names & {name, readable, short, short.split('::')[-1]}:
                    problem = 'unevidenced'
            if problem:
                for path in dict.fromkeys(charged + blamed):
                    tally[path][problem].append(readable)
        if not sdk:  # SDK sources keep the SDK's own spellings (owner rule, 2026-11-04).
            for path in files:
                for name in used_placeholders(path):
                    entry = f'uses {name}'
                    # A name the file defines is already listed (Class_X::Foo also names Class_X).
                    listed = {part for item in tally[path]['unnamed'] for part in item.split('::')}
                    if name not in listed and entry not in tally[path]['unnamed']:
                        tally[path]['unnamed'].append(entry)
                        # The wrapper's row counts the whole object, each name once.
                        if owners and path != source and entry not in tally[source]['unnamed']:
                            tally[source]['unnamed'].append(entry)
        for path in files:
            if owners is None or path == source:
                # A unit with holdouts is linked partly while any remain, whatever comparisons.json says.
                held = source in comparisons or bool(unit.get('holdouts'))
            else:
                # An included file is linked when its wrapper links and none of its own functions is held
                # (the tools' reading of the owner ruling of 2026-11-04: an included file counts as
                # closed only once its wrapper links).
                held = any(owners.function(address) == path for address in unlinked)
            counts = tally[path]
            row = {'source': path, 'linked': 'partly' if held else 'yes',
                   'file_named': descriptive_file(path), 'labels': counts['total'],
                   'placeholders': counts['unnamed'], 'unevidenced': counts['unevidenced']}
            if path != source:
                row['wrapper'] = source
            rows.append(row)
    for source in sorted(comparisons - {u['source'] for u in report['units']}):
        rows.append({'source': source, 'linked': 'no', 'file_named': descriptive_file(source), 'labels': None,
                     'placeholders': [], 'unevidenced': []})
    for row in rows:
        row['closed'] = row['linked'] == 'yes' and row['file_named'] and not row['placeholders'] and not row['unevidenced']
    return rows


def write(rows, path):
    lines = ['source\tlinked\tfile_named\tlabels\tplaceholders\tunevidenced\tclosed\texamples']
    for row in sorted(rows, key=lambda r: r['source']):
        examples = ', '.join((row['placeholders'] + row['unevidenced'])[:3])
        lines.append('\t'.join([row['source'], row['linked'], 'yes' if row['file_named'] else 'no',
                                '-' if row['labels'] is None else str(row['labels']),
                                str(len(row['placeholders'])), str(len(row['unevidenced'])),
                                'yes' if row['closed'] else 'no', examples]))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text('\n'.join(lines) + '\n')


def summary(rows):
    linked = [r for r in rows if r['linked'] == 'yes']
    closed = [r for r in rows if r['closed']]
    named = [r for r in linked if r['file_named']]
    labelled = [r for r in linked if not r['placeholders']]
    return (f"Files closed: {len(closed)} of {len(rows)} source files ({len(linked)} wholly linked; of those "
            f"{len(named)} have a descriptive file name and {len(labelled)} name every function and label; "
            f"reviews are not counted here)")


def main():
    rows = survey()
    path = ROOT / 'build' / TARGET / 'files.tsv'
    write(rows, path)
    print(summary(rows))
    print(f'Per-file detail: {path.relative_to(ROOT)}')
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (ValueError, OSError) as error:
        sys.exit(f'files_closed: {error}')
