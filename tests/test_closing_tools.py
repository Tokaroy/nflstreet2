"""Tests for the file-closing tools: naming, rename, the constant check, the dump flag, the
sibling tables, and how the closed-file count and comparisons see a unit's holdouts."""
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import closes
import export_progress
import files_closed
import function_compare
import included
import naming
import prodg_cc
import rename
import sibling_tables
import source_build as sb


def ppc(*words):
    return b''.join(struct.pack('>I', w) for w in words)


def addi(d, a, imm):
    return (14 << 26) | (d << 21) | (a << 16) | (imm & 0xFFFF)


def lfs(d, a, disp):
    return (48 << 26) | (d << 21) | (a << 16) | (disp & 0xFFFF)


def lfd(d, a, disp):
    return (50 << 26) | (d << 21) | (a << 16) | (disp & 0xFFFF)


def mr(a, s):  # or rA, rS, rS
    return (31 << 26) | (s << 21) | (a << 16) | (s << 11) | (444 << 1)


class Naming(unittest.TestCase):
    def test_placeholders(self):
        for name in ('fn_8000ABCD', 'lbl_803EC0F0', 'Class_803EC99C::GetName', 'Record_8036AD28', 'cu_80004AF0',
                     'sUnknown803EC0F0', 'mUnknown', 'vfn_01', 'ModuleGroup_8003450C', 'data_800236BC'):
            self.assertTrue(naming.placeholder(name), name)
        for name in ('PlayCaller::Update', 'CamFreeFloatInit', 'DVDInit', 'addEffect', 'GXTexImage1Ids',
                     '_NM_bExitGame', 'tmclip', 'Vec3_t', 'Known'):
            self.assertFalse(naming.placeholder(name), name)

    def test_generated(self):
        for symbol in ('gcc2_compiled.', '_GLOBAL_.I.GetDependencies__5Debug', '__static_initialization_and_destruction_0',
                       '__tcf_0', '_.tmp_3.105', '...data.0', '@123'):
            self.assertTrue(naming.generated(symbol), symbol)
        self.assertFalse(naming.generated('sInstance.105'))
        self.assertEqual(naming.base_name('sInstance.105'), 'sInstance')

    def test_demangle(self):
        self.assertEqual(naming.demangle('GetName__3Obj'), 'Obj::GetName')
        self.assertEqual(naming.demangle('_._6Module'), 'Module::~Module')
        self.assertEqual(naming.demangle('__14Class_801E27A4i'), 'Class_801E27A4::Class_801E27A4')
        self.assertEqual(naming.demangle('_TIMEUpdateFPS__FUi'), '_TIMEUpdateFPS')
        self.assertEqual(naming.demangle('DVDInit'), 'DVDInit')
        self.assertIsNone(naming.demangle('_GLOBAL_.I.vfn_01__14Class_80005618iPiT2'))

    def test_demangle_namespaced(self):
        # Members of namespace-qualified classes (__Q<n>, const __CQ<n>), as in NASCAR 2005's Speech.cpp.
        self.assertEqual(naming.demangle('Allocate__Q32EA9Allocator21TiburonIAllocatorImplUiUii'),
                         'EA::Allocator::TiburonIAllocatorImpl::Allocate')
        self.assertEqual(naming.demangle('MaxAlloc__CQ32EA9Allocator21TiburonIAllocatorImpl'),
                         'EA::Allocator::TiburonIAllocatorImpl::MaxAlloc')
        self.assertEqual(naming.demangle('VectorToCsisMutex__Q23Snd6SystemPv'), 'Snd::System::VectorToCsisMutex')
        # A qualifier whose length runs past the symbol falls back to the plain function name.
        self.assertEqual(naming.demangle('f__Q29Short'), 'f')


class Rename(unittest.TestCase):
    def test_text(self):
        old, new = 'Class_80005618', 'BootTaskQueue'
        self.assertEqual(rename.rename_text('Class_80005618::vfn_01 and Class_80005618Ex', old, new),
                         'BootTaskQueue::vfn_01 and Class_80005618Ex')
        self.assertEqual(rename.rename_text('vfn_01__14Class_80005618iPiT2', old, new), 'vfn_01__13BootTaskQueueiPiT2')
        self.assertEqual(rename.rename_text('x 114Class_80005618 y', old, new), 'x 114Class_80005618 y')
        self.assertEqual(rename.rename_text('fn_800D0408__14Class_803EC99C', 'fn_800D0408', 'IsReady'),
                         'IsReady__14Class_803EC99C')
        self.assertEqual(rename.rename_text('fn_800D04080 fn_800D0408.', 'fn_800D0408', 'IsReady'), 'fn_800D04080 IsReady.')

    def test_json_keys_and_values(self):
        data = {'externals': {'vfn_03__14Class_802A6BB0iPiT2': {'address': '0x80182A88', 'evidence': 'type row Class_802A6BB0.'}},
                'units': [{'source': 'src/game/cu_80181330.cpp', 'symbol': 'Class_802A6BB0'}]}
        renamed = rename.rename_json(data, 'Class_802A6BB0', 'MenuTable')
        self.assertEqual(list(renamed['externals']), ['vfn_03__9MenuTableiPiT2'])
        # An evidence value is a record and keeps its text.
        self.assertEqual(renamed['externals']['vfn_03__9MenuTableiPiT2']['evidence'], 'type row Class_802A6BB0.')
        self.assertEqual(renamed['units'][0]['symbol'], 'MenuTable')


class RenameEvidence(unittest.TestCase):
    HEADER = ['kind', 'start', 'end', 'subject', 'origin', 'start_boundary', 'end_boundary', 'evidence']

    def rows(self, *rows):
        return [row.split('|') for row in rows]

    def test_boundary_row_only_gets_a_name_row(self):
        rows = self.rows('function|0x801F34C0|0x801F3524|fn_801F34C0|target|exact|exact|bl target from 0x801F1548.')
        out = rename.rename_evidence(self.HEADER, rows, 'fn_801F34C0', 'HashString', 'Hashes a string.', 'inferred')
        self.assertEqual(out, self.rows('function|0x801F34C0|0x801F3524|HashString|target|exact|exact|bl target from 0x801F1548.',
                                        'name|0x801F34C0|-|HashString|inferred|-|-|Hashes a string.'))

    def test_neutral_row_is_replaced(self):
        rows = self.rows('name|0x800D0408|-|fn_800D0408|inferred|-|-|Neutral address label.',
                         'function|0x800D0408|0x800D0420|fn_800D0408|target|exact|exact|Called by fn_800D0408 users.')
        out = rename.rename_evidence(self.HEADER, rows, 'fn_800D0408', 'IsReady', 'Returns state +10.', 'inferred')
        self.assertEqual(out, self.rows('name|0x800D0408|-|IsReady|inferred|-|-|Returns state +10.',
                                        'function|0x800D0408|0x800D0420|IsReady|target|exact|exact|Called by fn_800D0408 users.'))

    def test_related_name_is_kept_as_record(self):
        rows = self.rows('name|0x8021A068|-|UISFindRateFnc|related|-|-|Madden STABS: Uint32 UISFindRateFnc(UISInfoT*)')
        out = rename.rename_evidence(self.HEADER, rows, 'UISFindRateFnc', 'ScanRateTable', 'Scans the table.', 'inferred')
        self.assertEqual(out, rows + self.rows('name|0x8021A068|-|ScanRateTable|inferred|-|-|Scans the table.'))

    def test_related_rows_are_never_changed(self):
        rows = self.rows('function|0x80250000|0x80250040|SIRefreshSamplingRate|related|exact|exact|Nintendo SDK reference name.',
                         'external|0x80250000|-|SIRefreshSamplingRate|related|-|-|BFBB symbol.')
        out = rename.rename_evidence(self.HEADER, rows, 'SIRefreshSamplingRate', 'RefreshRate', 'Refreshes.', 'inferred')
        self.assertEqual(out, rows[:1] + self.rows('name|0x80250000|-|RefreshRate|inferred|-|-|Refreshes.') + rows[1:])

    def test_our_descriptive_name_is_superseded(self):
        rows = self.rows('name|0x80027B5C|-|FELoop::GetDependencies|inferred|-|-|Returns the empty list.')
        out = rename.rename_evidence(self.HEADER, rows, 'GetDependencies', 'EmptyLinks', 'Returns 0x803EA2E8.', 'inferred')
        self.assertEqual(out, self.rows('name|0x80027B5C|-|FELoop::EmptyLinks|inferred|-|-|Returns 0x803EA2E8.'))
        back = rename.rename_evidence(self.HEADER, out, 'EmptyLinks', 'GetDependencies', 'Back.', 'inferred')
        self.assertEqual(back, self.rows('name|0x80027B5C|-|FELoop::GetDependencies|inferred|-|-|Back.'))

    def test_record_name_elsewhere_is_in_use(self):
        rows = self.rows('function|0x801F346C|0x801F34C0|ResLooseFileOpen|related|exact|exact|Related build.',
                         'function|0x801F34C0|0x801F3524|fn_801F34C0|target|exact|exact|bl target.',
                         'function|0x80250000|0x80250040|SIRefreshSamplingRate|related|exact|exact|SDK name.',
                         'name|0x80250000|-|RefreshRate|inferred|-|-|Refreshes.')
        self.assertTrue(rename.evidence_uses(self.HEADER, rows, 'fn_801F34C0', 'ResLooseFileOpen'))
        self.assertFalse(rename.evidence_uses(self.HEADER, rows, 'RefreshRate', 'SIRefreshSamplingRate'))
        self.assertTrue(rename.evidence_uses(self.HEADER, rows, 'fn_801F34C0', 'RefreshRate'))

    def test_target_name_row_is_a_record(self):
        rows = self.rows('name|0x8009FF00|-|DefPred::GetName|target|-|-|Returns the game string "DefPred".')
        out = rename.rename_evidence(self.HEADER, rows, 'GetName', 'Label', 'Returns its label.', 'inferred')
        self.assertEqual(out, rows + self.rows('name|0x8009FF00|-|DefPred::Label|inferred|-|-|Returns its label.'))

    def test_class_rename_adds_type_row(self):
        rows = self.rows('type|-|-|Class_802A6BB0 (include/game/x.h)|inferred|-|-|Base class of Class_80005578.',
                         'name|0x80182A88|-|Class_802A6BB0::Class_802A6BB0|inferred|-|-|Constructor.')
        out = rename.rename_evidence(self.HEADER, rows, 'Class_802A6BB0', 'MenuTable', 'Owns the menu.', 'inferred')
        self.assertEqual(out, self.rows('type|-|-|MenuTable (include/game/x.h)|inferred|-|-|Base class of Class_80005578.',
                                        'type|-|-|MenuTable|inferred|-|-|Owns the menu.',
                                        'name|0x80182A88|-|MenuTable::MenuTable|inferred|-|-|Constructor.'))

    def test_unrecorded_name_is_refused(self):
        with self.assertRaises(SystemExit):
            rename.rename_evidence(self.HEADER, [], 'fn_80000000', 'Thing', 'x', 'inferred')


class EvidenceNames(unittest.TestCase):
    def test_boundary_rows_do_not_name(self):
        import tempfile
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'evidence.tsv'
            path.write_text('\t'.join(RenameEvidence.HEADER) + '\n' + ''.join('\t'.join(row.split('|')) + '\n' for row in (
                'function|0x80000010|0x80000020|HashString|target|exact|exact|bl target.',
                'function|0x80000030|0x80000040|CARDGetBlock|related|exact|exact|SDK donor body.',
                'name|0x80000050|-|Update|inferred|-|-|Updates.',
                'data|0x80000060|0x80000064|__piReg storage|related|exact|exact|SDK.')))
            given = naming.evidence_names(path)
        self.assertNotIn(0x80000010, given)
        self.assertIn('CARDGetBlock', given[0x80000030])
        self.assertIn('Update', given[0x80000050])
        self.assertIn('__piReg', given[0x80000060])


class ConstantCheck(unittest.TestCase):
    def test_base_uses(self):
        code = ppc(addi(9, 9, 0x10), lfs(1, 9, 0), lfd(2, 9, 8), 0x4E800020)
        self.assertEqual(function_compare.base_uses(code, 0, 9), [(0, 4), (8, 8)])
        passed = ppc(addi(9, 9, 0x10), mr(3, 9), lfs(1, 9, 0))
        self.assertIsNone(function_compare.base_uses(passed, 0, 9))
        overwritten = ppc(addi(9, 9, 0x10), lfs(1, 9, 0), (32 << 26) | (9 << 21) | (9 << 16), lfs(2, 9, 4))
        self.assertEqual(function_compare.base_uses(overwritten, 0, 9), [(0, 4), (0, 4)])
        branch = (16 << 26) | (12 << 21) | (2 << 16) | 8  # beq +8
        call = (18 << 26) | 0x100 | 1  # bl
        # A callee-saved base outlives a branch or a call: later loads cannot be followed.
        self.assertIsNone(function_compare.base_uses(ppc(addi(31, 9, 0), lfs(1, 31, 0), branch, lfs(2, 31, 4), 0x4E800020), 0, 31))
        self.assertIsNone(function_compare.base_uses(ppc(addi(31, 9, 0), lfs(1, 31, 0), call, lfs(2, 31, 4)), 0, 31))
        # A volatile base does not survive a call; the function's return ends the scan.
        self.assertEqual(function_compare.base_uses(ppc(addi(9, 9, 0), lfs(1, 9, 0), call, lfs(2, 9, 4)), 0, 9), [(0, 4)])
        self.assertEqual(function_compare.base_uses(ppc(addi(9, 9, 0), lfs(1, 9, 0), 0x4E800020, lfs(2, 9, 4)), 0, 9), [(0, 4)])
        lmw = (46 << 26) | (29 << 21) | (9 << 16) | 8  # lmw r29, 8(r9): three words
        self.assertEqual(function_compare.base_uses(ppc(addi(9, 9, 0), lmw), 0, 9), [(8, 12)])
        # lfs f9 loads a floating-point register: r9 keeps the base, and the next use through it counts.
        self.assertEqual(function_compare.base_uses(ppc(addi(9, 9, 0), lfs(9, 9, 0), lfs(2, 9, 4), 0x4E800020), 0, 9),
                         [(0, 4), (4, 4)])

    def test_extent(self):
        sections = [{'name': '.rodata', 'index': 1, 'size': 0x20}]
        symbols = [{'name': 'table', 'shndx': 1, 'type': 1, 'value': 0x10, 'size': 0x10}]
        original = b'abcd\0\0\0\0' + b'\x3f\x80\0\0' + b'\0' * 4 + b'\x11' * 16
        extent = function_compare.literal_extent
        self.assertEqual(extent(sections, symbols, [], '.rodata', 8, (0, 4), original), (8, 12))
        self.assertEqual(extent(sections, symbols, [], '.rodata', 0, None, original), (0, 5))
        self.assertEqual(extent(sections, symbols, [], '.rodata', 0x14, None, original), (0x10, 0x20))
        self.assertEqual(extent(sections, symbols, [('.rodata', 12, None)], '.rodata', 8, None, original), (8, 12))

    def test_wrong_constant_fails(self):
        dol = bytearray(0x100 + 0x10)
        struct.pack_into('>I', dol, 0, 0x100)  # Text section 0: file offset 0x100,
        struct.pack_into('>I', dol, 0x48, 0x80003100)  # address 0x80003100,
        struct.pack_into('>I', dol, 0x90, 0x10)  # 16 bytes.
        dol[0x100:0x108] = b'\x3f\x80\0\0\x40\0\0\0'
        resolved = {'.rodata': (0x80003100, b'\x3f\x80\0\0\x40\0\0\0' + b'\0' * 8)}
        function_compare.check_literals('src/x.c', 'f', [('.rodata', (0, 4)), ('.rodata', (4, 8))], resolved, bytes(dol))
        swapped = {'.rodata': (0x80003100, b'\x40\0\0\0\x3f\x80\0\0' + b'\0' * 8)}
        with self.assertRaisesRegex(ValueError, 'f uses .rodata\\+0x0'):
            function_compare.check_literals('src/x.c', 'f', [('.rodata', (0, 4))], swapped, bytes(dol))

    def test_item_outside_the_linked_section_fails_closed(self):
        # A 0x100-byte .data whose linked bytes are all wrong, in a DOL that loads well past it. A base
        # formed past the section with unknown uses (span None) gives an empty item past the end.
        dol = bytearray(0x100 + 0x9000)
        struct.pack_into('>I', dol, 0, 0x100)
        struct.pack_into('>I', dol, 0x48, 0x80003100)
        struct.pack_into('>I', dol, 0x90, 0x9000)
        dol[0x100:0x200] = b'\x11' * 0x100
        resolved = {'.data': (0x80003100, b'\x22' * 0x100)}
        sections = [{'name': '.data', 'index': 1, 'size': 0x100}]
        item = function_compare.literal_extent(sections, [], [], '.data', 0x8100, None, bytes(dol[0x100:0x200]))
        self.assertEqual(item, (0x8100, 0x100))
        outside = 'do not lie inside its 0x100 linked bytes'
        for reason, extent in {'past the end, unknown use': item, 'empty': (0x80, 0x80), 'below the start': (-4, 0),
                               'straddling the end': (0xFC, 0x104)}.items():
            with self.subTest(reason), self.assertRaisesRegex(ValueError, outside):
                function_compare.check_literals('src/x.c', 'f', [('.data', extent)], resolved, bytes(dol))
        # An item inside the section is still compared, and one the original does not load fails cleanly.
        with self.assertRaisesRegex(ValueError, 'which holds 22222222 where the original holds 11111111'):
            function_compare.check_literals('src/x.c', 'f', [('.data', (0, 4))], resolved, bytes(dol))
        with self.assertRaisesRegex(ValueError, 'which the original does not load'):
            function_compare.check_literals('src/x.c', 'f', [('.data', (0, 4))], {'.data': (0x90000000, b'\x22' * 0x100)},
                                            bytes(dol))


class DumpFlag(unittest.TestCase):
    def options(self, *extra):
        return ['--dir', '.', '-c', 'unit.c', '-o', 'unit.o', *extra]

    def test_valid(self):
        options = prodg_cc.parse(self.options('--dump-dir', str(ROOT / 'build/dumps'), '--dump', '-dl,-dg'))[0]
        self.assertEqual(prodg_cc.dump_options(options), (['-dl', '-dg'], (ROOT / 'build/dumps').resolve()))
        options = prodg_cc.parse(self.options('--dump-dir', '/tmp/dumps'))[0]
        self.assertEqual(prodg_cc.dump_options(options)[0], ['-da'])
        self.assertEqual(prodg_cc.dump_options(prodg_cc.parse(self.options())[0]), (None, None))

    def test_rejected(self):
        for extra in (('--dump-dir', str(ROOT / 'src/dumps')), ('--dump-dir', str(ROOT)),
                      ('--dump-dir', '/tmp/d', '--dump', '-O2'), ('--dump', '-da')):
            with self.assertRaises(ValueError, msg=extra):
                prodg_cc.parse(self.options(*extra))


class Closes(unittest.TestCase):
    def test_claimed(self):
        self.assertEqual(closes.claimed('Tier C\nCloses: `src/engine/hash.c`, src/game/FELoop.cpp\n'),
                         ['src/engine/hash.c', 'src/game/FELoop.cpp'])
        self.assertEqual(closes.claimed('**Closes:** none'), [])
        self.assertEqual(closes.claimed('Tier C, no files'), [])
        for form in ('- Closes: src/a.c', '* Closes: src/a.c', '> Closes: src/a.c', '_Closes:_ src/a.c',
                     '**Closes:** src/a.c', 'closes: src/a.c', 'Closes: **src/a.c**', '**Closes**: src/a.c'):
            self.assertEqual(closes.claimed(form), ['src/a.c'], form)
        # Any other form that names a file is refused, never skipped.
        for form in ('## Closes: src/a.c', '**`Closes`** : src/a.c', '`Closes:` src/a.c', '`Closes`: src/a.c',
                     '**`Closes:`** src/a.c', '_`Closes:`_ src/a.c', '`Closes:` "src/a.c"', '`Closes:` [src/a.c](u)',
                     '`Closes:` hash.c', '`Closes:` src/a', '`Closes :` src/a.c', '` Closes:` src/a.c',
                     '`Closes: ` src/a.c', 'This PR closes: src/a.c',
                     '- **`Closes:` check:** with `Closes: src/engine/hash.c` exits 1.',
                     # A bare keyword would leave files on the lines below it unchecked.
                     'Closes:\n- src/a.c', '**Closes:**\n\nsrc/a.c', 'Closes:\n`src/a.c`', 'Closes: ``'):
            with self.assertRaises(ValueError, msg=form):
                closes.claimed(form)
        # Prose that names no file is a mention, as PR #1226's body and the template have it.
        for prose in ('Fixes #12. Closes #123.', '<!-- e.g. `Closes: src/x.c` -->\nCloses: none',
                      '- A body line `Closes: <path>` fails CI unless the file is closed.',
                      '- **`tools/closes.py` + CI step** ("Check the files the PR closes", in the target job):',
                      '  - A PR body line `Closes: <path>[, <path>]` fails CI unless every named file is closed.',
                      '  - `Closes: none`, no line, or a run that is not a pull request all pass.',
                      '  - Locally: `python3 tools/closes.py --body FILE`.',
                      '- **PR template:** a `Closes:` line with a comment saying what it checks.',
                      '- **Tests:** new tests cover the `Closes:` parsing and checking, and `mark_closed`.',
                      '`Closes:` the hash file'):
            self.assertEqual(closes.claimed(prose), [], prose)

    def test_check(self):
        import tempfile
        with tempfile.TemporaryDirectory() as folder:
            table = Path(folder) / 'files.tsv'
            table.write_text('source\tlinked\tfile_named\tlabels\tplaceholders\tunevidenced\tclosed\texamples\n'
                             'src/engine/hash.c\tyes\tyes\t1\t0\t0\tyes\t\n'
                             'src/game/cu_80060948.cpp\tpartly\tno\t9\t4\t0\tno\tfn_80060A9C\n')
            self.assertEqual(closes.check(['src/engine/hash.c'], table), [])
            problems = closes.check(['src/game/cu_80060948.cpp', 'src/x.c'], table)
        self.assertIn('not wholly linked', problems[0])
        self.assertIn('4 placeholder name(s)', problems[0])
        self.assertIn('not a source file', problems[1])


class MarkClosed(unittest.TestCase):
    def test_every_unit_carries_the_flag(self):
        import export_progress
        decomp = {'units': [{'metadata': {'source_path': 'src/engine/hash.c'}},
                            {'metadata': {'source_path': 'src/game/cu_80060948.cpp'}},
                            {'metadata': {'auto_generated': True}}]}
        export_progress.mark_closed(decomp, [{'source': 'src/engine/hash.c', 'closed': True},
                                             {'source': 'src/game/cu_80060948.cpp', 'closed': False}])
        self.assertEqual([u['metadata']['closed'] for u in decomp['units']], [True, False, False])
        with self.assertRaises(ValueError):
            export_progress.mark_closed(decomp, [{'source': 'src/missing.c', 'closed': True}])


class SiblingTables(unittest.TestCase):
    def test_nascar_units_up_to_date(self):
        path, text = sibling_tables.nascar_units()
        self.assertEqual(path.read_text(), text, 'run python3 tools/sibling_tables.py nascar-units')

    def test_ps2_map_shape(self):
        lines = [line for line in sibling_tables.PS2_MAP.read_text().splitlines() if not line.startswith('#')]
        self.assertEqual(lines[0], 'gc_start\tgc_end\tps2_start\tps2_end')
        starts = [int(line.split('\t')[0], 16) for line in lines[1:]]
        self.assertEqual(starts, sorted(starts))
        self.assertEqual(len(starts), len(set(starts)), 'one row per GameCube function')


class FileStaticReport(unittest.TestCase):
    """A report unit whose .sbss file statics the storage map places (source_build.common_object),
    beside a .bss placed as one configured range."""

    def test_files_closed_locates_mapped_statics_at_their_rows(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            native = root / 'build/source/obj/unit000_src_unit_c.o'
            native.parent.mkdir(parents=True)
            nobits = [{'name': name, 'type': sb.SHT_NOBITS, 'flags': sb.SHF_ALLOC | sb.SHF_WRITE, 'size': 8, 'align': 4}
                      for name in ('.sbss', '.bss')]
            sb.write_object(native, nobits, [
                {'name': 's_Mapped', 'value': 4, 'size': 4, 'shndx': 1, 'bind': sb.STB_LOCAL},
                {'name': 's_Unmapped', 'value': 0, 'size': 4, 'shndx': 1, 'bind': sb.STB_LOCAL},
                {'name': 's_Placed', 'value': 4, 'size': 4, 'shndx': 2, 'bind': sb.STB_LOCAL}])
            unit = {'source': 'src/unit.c', 'native_object_sha256': sb.sha256(native), 'functions': [],
                    'sections': [{'section': '.bss', 'start': '0x80005000', 'end': '0x80005008', 'compiled': 8}],
                    'storage': {'s_Mapped': '0x803EC010', 's_Placed': '0x80006000'}}
            with patch.object(files_closed, 'ROOT', root):
                labels = sorted(files_closed.unit_labels(0, unit))
            # A row locates a static of an unplaced section; a placed section's static stays at its
            # placement, and an unmapped static of an unplaced section stays unlocated.
            self.assertEqual(labels, [('s_Mapped', 0x803EC010, False), ('s_Placed', 0x80005004, False),
                                      ('s_Unmapped', None, False)])

    def test_trial_binds_mapped_statics_and_refuses_unmapped_ones(self):
        import trial
        sections = [{'index': 1, 'name': '.sbss', 'type': sb.SHT_NOBITS, 'flags': sb.SHF_ALLOC},
                    {'index': 2, 'name': '.bss', 'type': sb.SHT_NOBITS, 'flags': sb.SHF_ALLOC}]
        symbols = [{'name': 's_Mapped', 'value': 4, 'size': 4, 'shndx': 1, 'type': 0, 'bind': sb.STB_LOCAL},
                   {'name': 's_Placed', 'value': 4, 'size': 4, 'shndx': 2, 'type': 0, 'bind': sb.STB_LOCAL}]
        placements = {'.bss': {'start': 0x80005000}}
        self.assertEqual(trial.linked_storage(sections, symbols, placements, {'s_Mapped': 0x803EC010}),
                         {0: 0x803EC010, 1: 0x80005004})
        with self.assertRaisesRegex(SystemExit, 'file static s_Mapped is not in the build'):
            trial.linked_storage(sections, symbols, placements, {})


class HoldoutReport(unittest.TestCase):
    """A report unit with holdouts (source_build.holdout_object): a is linked, b (global) and c
    (local) keep the original bytes at their target starts."""

    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        native = self.root / 'build/source/obj/unit000_src_unit_c.o'
        native.parent.mkdir(parents=True)
        code = [{'name': f'.text.{n}', 'type': sb.SHT_PROGBITS, 'flags': sb.SHF_ALLOC | sb.SHF_EXECINSTR,
                 'size': 8, 'align': 4, 'data': bytes(8)} for n in 'abc']
        sb.write_object(native, code, [
            {'name': 'a', 'value': 0, 'size': 8, 'shndx': 1, 'type': sb.STT_FUNC},
            {'name': 'b', 'value': 0, 'size': 8, 'shndx': 2, 'type': sb.STT_FUNC},
            {'name': 'c', 'value': 0, 'size': 8, 'shndx': 3, 'type': sb.STT_FUNC, 'bind': sb.STB_LOCAL}])
        self.unit = {'source': 'src/unit.c', 'native_object_sha256': sb.sha256(native),
                     'functions': [{'symbol': 'a', 'address': '0x80003110'}],
                     'sections': [{'section': '.text', 'start': '0x80003110', 'end': '0x80003118', 'compiled': 8}],
                     'holdouts': [{'symbol': 'b', 'start': '0x80003118', 'end': '0x80003120', 'compiled': 8},
                                  {'symbol': 'c', 'start': '0x80003120', 'end': '0x80003128', 'compiled': 8}]}

    def test_files_closed_checks_holdout_names_at_their_target_starts(self):
        with patch.object(files_closed, 'ROOT', self.root):
            labels = files_closed.unit_labels(0, self.unit)
            self.assertEqual(sorted(labels), [('a', 0x80003110, True), ('b', 0x80003118, True),
                                              ('c', 0x80003120, True)])
            # Without the holdouts row only the linked function is the file's.
            self.assertEqual(files_closed.unit_labels(0, dict(self.unit, holdouts=None)), [('a', 0x80003110, True)])

    def test_files_closed_never_closes_a_unit_with_holdouts(self):
        config = self.root / f'config/{files_closed.TARGET}'
        config.mkdir(parents=True)
        (config / 'comparisons.json').write_text('{"schema": 2, "units": []}')
        (config / 'evidence.tsv').write_text('kind\tstart\tend\tsubject\torigin\tstart_boundary\tend_boundary\tevidence\n')
        unit = dict(self.unit, source='src/game/Descriptive.cpp')
        for holdouts, closed in ((unit['holdouts'], False), (None, True)):
            report = self.root / 'report.json'
            report.write_text(json.dumps({'complete': 'identical', 'units': [dict(unit, holdouts=holdouts)]}))
            # Even with comparisons.json registering nothing for the file, its holdouts keep it open.
            with self.subTest(holdouts=bool(holdouts)), patch.object(files_closed, 'ROOT', self.root), \
                    patch.object(files_closed, 'unit_labels', return_value=[]):
                [row] = files_closed.survey(report)
                self.assertEqual((row['linked'], row['closed']), ('partly' if holdouts else 'yes', closed))

    def test_files_closed_counts_the_address_built_names_a_file_uses(self):
        source = self.root / 'src/game/Uses.cpp'
        source.parent.mkdir(parents=True)
        source.write_text('#include "game/Object_800EA284.h"\n'
                          '#include "game/Descriptive.h"\n'
                          '// fn_80001234 in a comment, "lbl_80005678" in a string\n'
                          'extern Block_80039F5C gTable[];\n'
                          'int x = 0x80001234 + mUnknown1C;\n'
                          '#if defined(DECOMP_COMPARE)\n'
                          '#if 1\n'
                          'void fn_80009ABC(void);\n'
                          '#endif\n'
                          '#else\n'
                          'void fn_8000DEF0(void);\n'
                          '#endif\n'
                          '/* #include "game/cu_80001000.h" */\n'
                          '#include <game/Record_80002000.h>\n'
                          'int y = vfn_02;\n')
        with patch.object(files_closed, 'ROOT', self.root):
            self.assertEqual(files_closed.used_placeholders('src/game/Uses.cpp'),
                             ['Object_800EA284.h', 'Record_80002000.h', 'Block_80039F5C', 'fn_8000DEF0', 'vfn_02'])
            # A unit whose source is not on disk (a report row only) uses nothing.
            self.assertEqual(files_closed.used_placeholders('src/game/Missing.cpp'), [])

    def test_a_public_holdout_resolves_at_its_target_start_for_other_files(self):
        references, ambiguous = function_compare.reference_addresses(self.root, {'externals': {}}, [self.unit])
        self.assertEqual((references, ambiguous), ({'a': 0x80003110, 'b': 0x80003118}, set()))
        references, _ = function_compare.reference_addresses(self.root, {'externals': {}},
                                                             [dict(self.unit, holdouts=None)])
        self.assertEqual(references, {'a': 0x80003110})


class IncludedFilesTest(unittest.TestCase):
    """A wrapper that #includes source files: each included file gets its own files.tsv row."""

    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        game = self.root / 'src/game'
        game.mkdir(parents=True)
        (game / 'cu_80003100.cpp').write_text('#include "game/Shared.h"\n#include "First.cpp"\n'
                                              '  #include "Second.cpp"\n// #include "Not.cpp"\nint gWrapperOwn;\n')
        (game / 'First.cpp').write_text('extern "C" {\nint gFirstTable[2] = { 1, 2 };\n}\n'
                                        'extern int gSecondValue;\nstruct First { void Run(); static int sCount; };\n'
                                        'int First::sCount = 0;\nvoid First::Run() { static int sLocal; gSecondValue = 1; }\n')
        (game / 'Second.cpp').write_text('/* int gFirstTable; */\nint gSecondValue = 3, gSecondOther;\n'
                                         'int SecondPlaceholder_80003130(int a) { return a + gFirstTable[0]; }\n')
        config = self.root / f'config/{files_closed.TARGET}'
        config.mkdir(parents=True)
        (config / 'comparisons.json').write_text(json.dumps({'schema': 2, 'units': [
            {'source': 'src/game/cu_80003100.cpp', 'functions': [{'symbol': 'Run__5First', 'start': '0x80003100'},
                                                                 {'symbol': 'Held', 'start': '0x80003128'}]}]}))
        rows = ['kind\tstart\tend\tsubject\torigin\tstart_boundary\tend_boundary\tevidence',
                'unit\t0x80003100\t0x80003120\tsrc/game/First.cpp\tinferred\tprovisional\tprovisional\tx',
                'unit\t0x80003120\t0x80003140\tsrc/game/Second.cpp\tinferred\tprovisional\tprovisional\tx']
        rows += [f'name\t0x{a:08X}\t-\t{n}\tinferred\t-\t-\tx' for a, n in (
            (0x80003100, 'First::Run'), (0x80003200, 'gFirstTable'), (0x80003208, 'First::sCount'),
            (0x8000320C, 'sLocal'), (0x80003210, 'gSecondValue'), (0x80003214, 'gSecondOther'),
            (0x80003128, 'Held'))]
        (config / 'evidence.tsv').write_text('\n'.join(rows) + '\n')
        self.labels = [('Run__5First', 0x80003100, True), ('_vt.5First', 0x80003220, False),
                       ('gFirstTable', 0x80003200, False), ('sCount__5First', 0x80003208, False),
                       ('sLocal.12', 0x8000320C, False), ('gSecondValue', 0x80003210, False),
                       ('gSecondOther', 0x80003214, False), ('SecondPlaceholder_80003130__Fi', 0x80003130, True),
                       ('gWrapperOwn', 0x80003300, False), ('_GLOBAL_.I.x', 0x80003140, True),
                       ('WrapperOwnFunction', 0x80003140, True)]

    def survey(self, holdouts=()):
        report = self.root / 'report.json'
        report.write_text(json.dumps({'complete': 'identical', 'units': [
            {'source': 'src/game/cu_80003100.cpp', 'holdouts': list(holdouts),
             'functions': [{'symbol': 'Run__5First', 'address': '0x80003100'}]}]}))
        labels = [label for label in self.labels if not naming.generated(label[0])]
        with patch.object(files_closed, 'ROOT', self.root), patch.object(sb, 'ROOT', self.root), \
                patch.object(files_closed, 'unit_labels', return_value=labels):
            return {row['source']: row for row in files_closed.survey(report)}

    def test_included_lists_quoted_source_includes_in_order(self):
        self.assertEqual(included.included(self.root, 'src/game/cu_80003100.cpp'),
                         ['src/game/First.cpp', 'src/game/Second.cpp'])
        self.assertEqual(included.included(self.root, 'src/game/First.cpp'), [])
        self.assertEqual(included.wrapper_of(self.root, 'src/game/Second.cpp', ['src/game/cu_80003100.cpp']),
                         'src/game/cu_80003100.cpp')

    def test_identifier_of_a_label(self):
        self.assertEqual(included.identifier('sCount__5First', 'First::sCount'), 'sCount')
        self.assertEqual(included.identifier('sLocal.12', 'sLocal.12'), 'sLocal')
        self.assertEqual(included.identifier('_vt.5First', '_vt.5First'), 'First')

    def test_each_included_file_gets_a_row(self):
        rows = self.survey()
        self.assertEqual(set(rows), {'src/game/cu_80003100.cpp', 'src/game/First.cpp', 'src/game/Second.cpp'})
        first, second, wrapper = rows['src/game/First.cpp'], rows['src/game/Second.cpp'], rows['src/game/cu_80003100.cpp']
        # Its function by unit row; its class static, local static and vtable by the one file naming them.
        # gFirstTable and gSecondValue are named by both files, so neither counts them; the vtable has
        # no evidence row, so it keeps First.cpp open.
        self.assertEqual((first['labels'], first['unevidenced'], first['linked'], first['closed']),
                         (4, ['_vt.5First'], 'yes', False))
        # A registered function the build links (Run, 0x80003100) holds nothing back; the registered
        # function at 0x80003128 is not linked and lies in Second.cpp's range. Its placeholder is its own.
        self.assertEqual((second['labels'], second['placeholders'], second['linked']),
                         (2, ['SecondPlaceholder_80003130'], 'partly'))
        # The wrapper's row counts the whole object once (one generated label left out), as for any unit;
        # WrapperOwnFunction, after every included file's range, is the wrapper's own.
        self.assertEqual((wrapper['labels'], wrapper['linked'], wrapper['file_named'], wrapper['placeholders'],
                          wrapper['unevidenced']), (10, 'partly', False, ['SecondPlaceholder_80003130'],
                                                    ['_vt.5First', 'gWrapperOwn', 'WrapperOwnFunction']))
        self.assertEqual(second['wrapper'], 'src/game/cu_80003100.cpp')

    def test_label_problems_reach_every_file_that_may_own_them(self):
        evidence = self.root / f'config/{files_closed.TARGET}/evidence.tsv'
        evidence.write_text(evidence.read_text().replace('gSecondValue', 'lbl_80003210'))
        self.labels.append(('lbl_80003210', 0x80003210, False))
        self.labels = [l for l in self.labels if l[0] != 'gSecondValue']
        (self.root / 'src/game/Second.cpp').write_text(
            (self.root / 'src/game/Second.cpp').read_text().replace('gSecondValue', 'lbl_80003210'))
        (self.root / 'src/game/First.cpp').write_text(
            (self.root / 'src/game/First.cpp').read_text().replace('gSecondValue', 'lbl_80003210'))
        self.labels.append(('lbl_80003400', 0x80003400, False))  # Named by no file: charged to all.
        rows = self.survey()
        for path in ('src/game/First.cpp', 'src/game/Second.cpp'):
            self.assertEqual(rows[path]['placeholders'][-2:] if path.endswith('First.cpp') else
                             rows[path]['placeholders'][-2:], ['lbl_80003210', 'lbl_80003400'])

    def test_unit_rows_must_cover_the_included_functions(self):
        evidence = self.root / f'config/{files_closed.TARGET}/evidence.tsv'
        text = evidence.read_text()
        evidence.write_text(text.replace('0x80003120\tsrc/game/First.cpp', '0x80003124\tsrc/game/First.cpp')
                            .replace('unit\t0x80003120\t0x80003140', 'unit\t0x80003128\t0x80003140'))
        self.labels.append(('Gap', 0x80003124, True))
        with self.assertRaisesRegex(ValueError, '0x80003124 lies between'):
            self.survey()
        evidence.write_text(text.replace('unit\t0x80003120\t0x80003140', 'unit\t0x8000311C\t0x80003140'))
        with self.assertRaisesRegex(ValueError, 'overlap'):
            self.survey()

    def test_an_included_file_without_a_unit_row_fails(self):
        evidence = self.root / f'config/{files_closed.TARGET}/evidence.tsv'
        evidence.write_text('\n'.join(l for l in evidence.read_text().splitlines() if 'Second.cpp' not in l) + '\n')
        with self.assertRaisesRegex(ValueError, 'Second.cpp, which has no evidence.tsv unit row'):
            self.survey()

    def test_closes_accepts_an_included_file(self):
        rows = self.survey()
        table = self.root / 'files.tsv'
        files_closed.write(list(rows.values()), table)
        self.assertEqual(len(closes.check(['src/game/First.cpp'], table)), 1)
        # A closed included file is no report unit; export_progress marks only its wrapper's unit.
        decomp = {'units': [{'metadata': {'source_path': 'src/game/cu_80003100.cpp'}}]}
        export_progress.mark_closed(decomp, [dict(rows['src/game/First.cpp'], closed=True)])
        self.assertFalse(decomp['units'][0]['metadata']['closed'])
        self.assertIn('without an evidence row', closes.check(['src/game/First.cpp'], table)[0])


if __name__ == '__main__':
    unittest.main()
