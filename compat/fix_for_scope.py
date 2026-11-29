#!/usr/bin/env python3
"""Hoist for-loop variable declarations that pre-standard C++ code uses
after the loop (Watcom's old for-scope rule).

Reads a GCC build log; for each "'X' was not declared in this scope" error
at file:line, finds the nearest earlier `for (TYPE X = ...` in the same file
and rewrites it as `TYPE X; for (X = ...`. Run repeatedly until stable.
"""
import re, sys, collections
log = open(sys.argv[1], errors='replace').read()
errs = collections.defaultdict(set)
for m in re.finditer(r"^(\S+?):(\d+):\d+: error: '(\w+)' was not declared in this scope", log, re.M):
    errs[m.group(1)].add((int(m.group(2)), m.group(3)))
fixed = 0
for path, items in errs.items():
    try:
        lines = open(path, 'rb').read().decode('latin1').split('\n')
    except OSError:
        continue
    changed = False
    for lineno, name in sorted(items):
        decl = re.compile(r'^(\s*)for\s*\(\s*((?:unsigned\s+|signed\s+|const\s+)*[A-Za-z_]\w*(?:\s*\*)*)\s+(' + re.escape(name) + r')\s*=')
        for i in range(lineno - 2, max(lineno - 400, -1), -1):
            m = decl.match(lines[i])
            if m:
                indent, typ = m.group(1), m.group(2)
                rest = lines[i][m.end():]
                lines[i] = f'{indent}{typ} {name};\n{indent}for ({name} =' + rest
                fixed += 1; changed = True
                break
    if changed:
        open(path, 'wb').write('\n'.join(lines).encode('latin1'))
print('hoisted', fixed)
