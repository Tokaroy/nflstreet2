"""Source files that a compiled file includes (`#include "Name.cpp"`), and which of them owns each
function and label of the object.

Some objects of the game hold several original source files compiled as one translation unit: the
build's source is a wrapper that `#include`s the files in address order (owner ruling of
2026-11-04, first used for src/game/cu_8008E978.cpp). The object, its link and its comparisons stay
the wrapper's; this module lets the per-file tools (files_closed.py, trial.py) see the included
files as files of their own.

- included(source) lists the `.c`/`.cpp` files a source includes by a quoted `#include` line at the
  start of a line, in order, as repository paths resolved from the including file's folder.
- Functions belong to an included file by address: each included file needs an evidence.tsv `unit`
  row (its subject the included path). The rows must not overlap, and every function between the
  first row's start and the last row's end must lie in one of them; a function before or after them
  all is the wrapper's own (its static initializer, for example).
- Labels (data objects) are attributed by the text that names them, without parsing C++: a label's
  identifier (a class member's own name, a local static without its `.123` suffix, a vtable's or
  type-info object's class name) is looked up as a whole word in each included file. Its owner is
  the one included file that names it; a label that several included files name has no owner, and
  one that none names is the wrapper's when the wrapper's own text names it. Problems are never
  dropped: files_closed.py charges a placeholder or unevidenced label to every included file that
  names it, or to all of them when neither they nor the wrapper do.
"""
from pathlib import Path
import re

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"\n]+\.(?:c|cc|cp|cpp))"', re.MULTILINE)
CLASS_OBJECT = re.compile(r'(?:_vt\$|_vt\.|__ti|__tf)(\d+)([A-Za-z_]\w*)')


def included(root, source):
    """Repository paths (posix) of the .c/.cpp files SOURCE includes, in order; [] when none."""
    path = Path(root) / source
    if not path.is_file():
        return []
    found = []
    for name in INCLUDE.findall(path.read_text(encoding='utf-8', errors='surrogateescape')):
        target = (path.parent / name).resolve()
        try:
            found.append(target.relative_to(Path(root).resolve()).as_posix())
        except ValueError:
            raise ValueError(f'{source} includes {name}, which is outside the repository')
    return found


def wrapper_of(root, path, sources):
    """The source among SOURCES that includes PATH, or None."""
    return next((source for source in sources if path in included(root, source)), None)


def identifier(symbol, readable):
    """The identifier a label's source text spells: a member's own name, a local static's name
    without GCC's numeric suffix, a vtable's or type-info object's class name."""
    match = CLASS_OBJECT.match(symbol)
    if match and int(match[1]) <= len(match[2]):
        return match[2][:int(match[1])]
    return re.sub(r'\.\d+$', '', readable).split('::')[-1]


class Attribution:
    """Which file of a compiled unit (the wrapper or one it includes) owns each function and label."""

    def __init__(self, root, source, unit_rows, functions=()):
        """unit_rows: evidence.tsv unit rows as (start, end, subject); functions: the addresses of
        every function of the object (linked, held out or registered), to check the rows cover them."""
        self.source = source
        self.files = included(root, source)
        self.ranges = []
        for path in self.files:
            rows = [(start, end) for start, end, subject in unit_rows if subject == path]
            if not rows:
                raise ValueError(f'{source} includes {path}, which has no evidence.tsv unit row; '
                                 'add the row that gives its range')
            self.ranges += [(start, end, path) for start, end in rows]
        self.ranges.sort()
        for (_, end, left), (start, _, right) in zip(self.ranges, self.ranges[1:]):
            if start < end:
                raise ValueError(f'the unit rows of {left} and {right} overlap')
        if self.ranges:
            low, high = self.ranges[0][0], max(end for _, end, _ in self.ranges)
            for address in functions:
                if low <= address < high and self.function(address) == source:
                    raise ValueError(f'the function at 0x{address:08X} lies between the unit rows of the files '
                                     f'{source} includes; every function there must be in one of them')
        root = Path(root)
        self.text = {path: (root / path).read_text(encoding='utf-8', errors='surrogateescape')
                     for path in [source] + self.files}

    def function(self, address):
        return next((path for start, end, path in self.ranges if start <= address < end), self.source)

    def naming(self, symbol, readable):
        """The files whose text names the label's identifier as a whole word: the included files that
        do; else [the wrapper] when only its own text does; else []."""
        word = re.compile(r'(?<![A-Za-z0-9_])' + re.escape(identifier(symbol, readable)) + r'(?![A-Za-z0-9_])')
        return [path for path in self.files if word.search(self.text[path])] or \
            [self.source] * bool(word.search(self.text[self.source]))
