#!/usr/bin/env python3
"""port_lint: static scanner for the bug classes of running the 32-bit N64 decomp C with 64-bit host pointers.
See tools/port_lint/README.md.

  port_lint.py <build dir with compile_commands.json> [--coverage coverage.json] [--out DIR] [--jobs N] [--files REGEX]
               [--root CHECKOUT] [--reviewed FILE] [--lift lift_data.c]
"""
import argparse
import collections
import fnmatch
import json
import os
import pathlib
import re
import sys
import time
from concurrent.futures import ProcessPoolExecutor

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

CLASS_TITLES = {
    'ptr_trunc': '1 pointer truncation',
    'n64_offset': '2 N64 byte offsets / strides into host structs',
    'n64_alloc': '3 N64-sized allocations',
    'small_extern': '4 undersized externs used as buffers',
    'missing_args': '5 calls with missing arguments',
}
CONF_RANK = {'high': 0, 'medium': 1, 'low': 2}
LOWER = {'high': 'medium', 'medium': 'low', 'low': 'low'}


def _init_worker():
    try:
        os.nice(10)
    except OSError:
        pass


def area_of(path):
    p = path.split('/')
    if p[:3] == ['game', 'src', 'fragments'] and len(p) > 3:
        return 'fragments/' + p[3]
    if p[:2] == ['game', 'include']:
        return 'game/include'
    if p[:2] == ['game', 'src']:
        return 'resident (game/src)'
    return '/'.join(p[:2])


def load_reviewed(path):
    ent = []
    if path and os.path.exists(path):
        for ln in open(path):
            ln = ln.split('#', 1)[0].strip()
            if not ln:
                continue
            parts = ln.split(':')
            if len(parts) >= 3:
                ent.append((parts[0].strip(), parts[1].strip(), parts[2].strip()))
    return ent


def reviewed_match(ent, f):
    for pf, fn, cls in ent:
        if (f['file'] == pf or f['file'].endswith('/' + pf) or fnmatch.fnmatch(f['file'], pf)) and \
                (fn in ('*', '') or fn == f['function']) and (cls in ('*', 'all') or cls == f['cls']):
            return True
    return False


OK_COMMENT = re.compile(r'port_lint:\s*ok\b\s*([\w, ]*)')


def comment_suppressed(srclines, f):
    for ln in (f['line'], f['line'] - 1):
        if 0 < ln <= len(srclines):
            m = OK_COMMENT.search(srclines[ln - 1])
            if m:
                names = [x for x in re.split(r'[,\s]+', m.group(1).strip()) if x]
                if not names or 'all' in names or f['cls'] in names:
                    return True
    return False


def resolve(results, args, root, coverage):
    findings, calls = [], []
    errs = []
    defs = collections.defaultdict(list)
    sinks, uses = {}, {}
    diags = []
    vardefs = {}
    paramuse = {}
    paramflow = []
    externargs = []
    for r in results:
        if r['err']:
            errs.append((r['path'], r['err']))
        findings += r['findings']
        for d in r['facts']['defs']:
            defs[d['name']].append(d)
        for k, loc, sk in r['facts']['sinks']:
            sinks.setdefault(k, loc)
        for k, loc in r['facts']['uses']:
            uses.setdefault(k, loc)
        for k, v in r['facts'].get('vardefs', {}).items():
            vardefs[k] = max(vardefs.get(k, 0), v)
        for fn, i, end in r['facts'].get('paramuse', []):
            paramuse[(fn, i)] = max(paramuse.get((fn, i), 0), end)
        externargs += r['facts'].get('externargs', [])
        paramflow += r['facts'].get('paramflow', [])
        calls += r['facts']['calls']
        diags += [(r['path'],) + tuple(d) for d in r['facts']['diags']]

    if args.defs_index and os.path.exists(args.defs_index):
        scanned = {d['file'] for ds in defs.values() for d in ds}
        for d in json.load(open(args.defs_index)):
            if d['file'] not in scanned:
                defs[d['name']].append(d)
    all_defs = [d for ds in defs.values() for d in ds]

    # ---- class 5: arity against the definition
    for c in calls:
        if not c['in_scope']:
            continue
        cand = [d for d in defs.get(c['name'], []) if (not d['static']) or d['file'] == c['file']]
        cand = [d for d in cand if not d['variadic']]
        if not cand:
            continue
        n = min(d['n'] for d in cand)
        amb = len({d['n'] for d in cand}) > 1
        if c['nargs'] < n:
            d = min(cand, key=lambda d: d['n'])
            if c['noproto']:
                conf, how = 'high', 'declared without a prototype'
            elif c['nparams_decl'] is not None and c['nargs'] >= c['nparams_decl']:
                conf, how = 'medium', 'its declaration in scope has only %d parameter(s)' % c['nparams_decl']
            else:
                conf, how = 'medium', 'prototype mismatch'
            if amb:
                conf = LOWER[conf]
            findings.append(dict(cls='missing_args', file=c['file'], line=c['line'], col=c['col'], function=c['function'], snippet=c['snippet'],
                                 why='%s() is called with %d argument(s) but its definition (%s:%d) takes %d (%s): the missing ones are garbage registers on arm64'
                                     % (c['name'], c['nargs'], d['file'], d['line'], d['n'], how), confidence=conf, port_note=None, sub='arity'))
        if c['floats'] and c['noproto']:
            d = cand[0]
            findings.append(dict(cls='missing_args', file=c['file'], line=c['line'], col=c['col'], function=c['function'], snippet=c['snippet'],
                                 why='%s() has no prototype here: float argument(s) %s are promoted to double, the definition (%s:%d) takes float'
                                     % (c['name'], c['floats'], d['file'], d['line']),
                                 confidence='medium' if any('float' in (d['ptypes'][i] if i < len(d['ptypes']) else '') for i in c['floats']) else 'low',
                                 port_note=None, sub='float_promotion'))

    # ---- class 4, interprocedural: &extern passed to a callee that reaches further into its parameter than the storage holds
    for _ in range(6):  # propagate through chains of calls that pass the parameter on
        changed = False
        for fn, pi, callee, ci_, off in paramflow:
            end = paramuse.get((callee, ci_), 0)
            if end and off + end > paramuse.get((fn, pi), 0):
                paramuse[(fn, pi)] = off + end
                changed = True
        if not changed:
            break
    for e in externargs:
        if not e['in_scope']:
            continue
        end = paramuse.get((e['callee'], e['idx']), 0)
        if end > e['bound'] and not (e['sym'] in vardefs and vardefs[e['sym']] >= end):
            findings.append(dict(cls='small_extern', file=e['file'], line=e['line'], col=e['col'], function=e['function'], snippet=e['snippet'],
                                 why='%s (%d bytes of %s) is passed as argument %d of %s(), which reaches +0x%X into it' % (e['sym'], e['bound'], e['src'], e['idx'], e['callee'], end),
                                 confidence='high', port_note=None, sub='param_past_end', sym=e['sym'], need=end))

    # ---- class 4: symbols the port defines in C are not lifted storage: judge them by their definition
    kept = []
    for f in findings:
        if f['cls'] == 'small_extern' and f.get('sym') in vardefs:
            if vardefs[f['sym']] >= f.get('need', 0) or f.get('sub') == 'buffer_arg':
                continue
        kept.append(f)
    findings = kept

    # ---- class 1: round trips and diagnostics
    have = collections.defaultdict(set)
    for f in findings:
        if f['cls'] == 'ptr_trunc':
            have[(f['file'], f['line'])].add(f.get('sub'))
    rel = lambda p: os.path.relpath(p, root)
    for f in findings:
        if f['cls'] != 'ptr_trunc':
            continue
        if f.get('sub') == 'ptr_to_int' and f.get('sinkkey'):
            u = uses.get(f['sinkkey'])
            if u:
                f['why'] += '; the value is converted back to a pointer at %s:%d' % (rel(u[0]), u[1])
                if f['confidence'] == 'medium' and 'only inspected' not in f['why'] and f['srckind'] in ('ptr', 'var', 'member', 'call', 'local', 'ram'):
                    f['confidence'] = 'high'
            elif f['confidence'] == 'high' and f['dest'] in ('var', 'arg', 'ret') and f['srckind'] in ('ptr', 'var', 'member', 'call', 'ram', 'local'):
                f['confidence'] = 'medium'
                f['why'] += ' [no conversion back to a pointer found]'
        elif f.get('sub') == 'int_to_ptr' and f.get('usekey'):
            s = None
            for kk in f['usekey'].split('||'):
                s = s or sinks.get(kk)
            if s:
                f['why'] += '; a host pointer is stored there at %s:%d' % (rel(s[0]), s[1])
                f['confidence'] = 'high'
            else:
                f['confidence'] = 'low'
                f['why'] += ' [no host pointer is stored into it in the scanned code: possibly an N64 address]'
    seen_diag = set()
    for path, opt, fl, line, col, msg in diags:
        r = rel(fl)
        key = (r, line)
        if (opt, fl, line, col) in seen_diag:
            continue
        seen_diag.add((opt, fl, line, col))
        if opt in ('-Wpointer-to-int-cast', '-Wvoid-pointer-to-int-cast', '-Wint-to-pointer-cast', '-Wint-to-void-pointer-cast'):
            if have.get(key):
                continue
            conf = 'low'
        elif opt == '-Wshorten-64-to-32':
            m = re.search(r"loses integer precision: '([^']*)'", msg)
            tname = m.group(1) if m else ''
            if not re.search(r"\b(intptr_t|uintptr_t|size_t|ptrdiff_t|long)\b", tname) or 'long long' in tname:
                continue
            conf = 'medium'
        else:
            continue
        findings.append(dict(cls='ptr_trunc', file=r, line=line, col=col, function='', snippet='', why='clang %s: %s' % (opt[2:], msg), confidence=conf,
                             port_note=None, sub='diag'))
        have[key].add('diag')

    # ---- dedupe across TUs (headers and shared code are parsed many times)
    src = {}

    def lines(r):
        if r not in src:
            try:
                src[r] = open(os.path.join(root, r), errors='replace').read().split('\n')
            except OSError:
                src[r] = []
        return src[r]

    out, seen = [], {}
    for f in findings:
        if not f.get('snippet'):
            ls = lines(f['file'])
            f['snippet'] = ls[f['line'] - 1].strip()[:200] if 0 < f['line'] <= len(ls) else ''
        k = (f['cls'], f['file'], f['line'], f['col'], f.get('sub'), f['why'][:60])
        if k in seen:
            if not seen[k]['function'] and f['function']:
                seen[k]['function'] = f['function']
            continue
        seen[k] = f
        out.append(f)

    # ---- PORT: comments lower confidence, reviewed suppressions, reachability
    reviewed = load_reviewed(args.reviewed)
    unreached = {k: set(v) for k, v in coverage.get('unreached', {}).items()} if coverage else {}
    covfiles = coverage.get('files', {}) if coverage else {}
    for f in out:
        ls = lines(f['file'])
        if f.get('port_note') and f['confidence'] != 'low' and f.get('sub') != 'diag':
            f['confidence'] = LOWER[f['confidence']]
            f['why'] += ' [lowered: PORT comment nearby]'
        f['suppressed'] = None
        if reviewed_match(reviewed, f):
            f['suppressed'] = 'reviewed.txt'
        elif comment_suppressed(ls, f):
            f['suppressed'] = 'port_lint: ok comment'
        cov_key = f['file'][len('game/'):] if f['file'].startswith('game/') else f['file']
        f['reached'] = 'unknown'
        if coverage and f['function'] and cov_key in covfiles:
            f['reached'] = 'unreached' if f['function'] in unreached.get(cov_key, ()) else 'reached'
        f['area'] = area_of(f['file'])
        for k in ('sinkkey', 'usekey', 'dest'):
            f.pop(k, None)
    out.sort(key=lambda f: ({'unreached': 0, 'unknown': 1, 'reached': 2}[f['reached']], CONF_RANK[f['confidence']], f['cls'], f['file'], f['line']))
    for i, f in enumerate(out):
        f['id'] = i + 1
    return out, errs, all_defs


def write_report(out, errs, args, nfiles, secs):
    active = [f for f in out if not f['suppressed']]
    supp = [f for f in out if f['suppressed']]
    L = []
    w = L.append
    w('# port_lint report\n')
    w('Scanned %d translation unit(s) in %.0fs; %d findings (%d more suppressed by review, not counted below).\n' % (nfiles, secs, len(active), len(supp)))
    if errs:
        w('%d translation unit(s) had parse problems (see `parse_errors` in findings.json).\n' % len(errs))
    classes = list(CLASS_TITLES)
    w('## Counts per class and confidence\n')
    w('| class | high, unreached | high, reached/unknown | medium, unreached | medium, reached/unknown | low | total |')
    w('|---|---|---|---|---|---|---|')
    tot = collections.Counter()
    for c in classes:
        fs = [f for f in active if f['cls'] == c]
        cells = [sum(1 for f in fs if f['confidence'] == 'high' and f['reached'] == 'unreached'),
                 sum(1 for f in fs if f['confidence'] == 'high' and f['reached'] != 'unreached'),
                 sum(1 for f in fs if f['confidence'] == 'medium' and f['reached'] == 'unreached'),
                 sum(1 for f in fs if f['confidence'] == 'medium' and f['reached'] != 'unreached'),
                 sum(1 for f in fs if f['confidence'] == 'low'), len(fs)]
        for i, v in enumerate(cells):
            tot[i] += v
        w('| %s | %s |' % (CLASS_TITLES[c], ' | '.join(map(str, cells))))
    w('| **total** | %s |' % ' | '.join('**%d**' % tot[i] for i in range(6)))
    w('\n## Counts per class and reachability (all confidences)\n')
    w('| class | unreached | reached | unknown (file scope, header, or file not in the coverage report) |')
    w('|---|---|---|---|')
    for c in classes:
        fs = [f for f in active if f['cls'] == c]
        w('| %s | %d | %d | %d |' % (CLASS_TITLES[c], *(sum(1 for f in fs if f['reached'] == r) for r in ('unreached', 'reached', 'unknown'))))
    w('\n## Counts per area (high + medium findings; each cell is unreached / reached / unknown)\n')
    areas = collections.defaultdict(collections.Counter)
    for f in active:
        if f['confidence'] != 'low':
            areas[f['area']][(f['cls'], f['reached'])] += 1
    w('| area | ' + ' | '.join('class ' + CLASS_TITLES[c].split(' ', 1)[0] for c in classes) + ' | total |')
    w('|---|' + '---|' * (len(classes) + 1))
    rows = []
    for a, cnt in areas.items():
        cells, total = [], 0
        for c in classes:
            u, r, k = cnt[(c, 'unreached')], cnt[(c, 'reached')], cnt[(c, 'unknown')]
            total += u + r + k
            cells.append('%d / %d / %d' % (u, r, k) if (u or r or k) else '')
        rows.append((total, a, cells))
    for total, a, cells in sorted(rows, reverse=True):
        w('| %s | %s | %d |' % (a, ' | '.join(cells), total))

    def table(title, fs, limit):
        w('\n## %s (%d%s)\n' % (title, len(fs), ', first %d shown' % limit if len(fs) > limit else ''))
        if not fs:
            return
        w('| # | class | conf | where | function | why |')
        w('|---|---|---|---|---|---|')
        for f in fs[:limit]:
            why = f['why'].replace('|', '\\|')
            w('| %d | %s | %s | `%s:%d` | `%s` | %s<br>`%s` |' % (f['id'], f['cls'], f['confidence'], f['file'], f['line'], f['function'], why,
                                                           f['snippet'].replace('|', '\\|').replace('`', "'")))
    table('Unreached + high confidence', [f for f in active if f['reached'] == 'unreached' and f['confidence'] == 'high'], 150)
    table('Unreached + medium confidence', [f for f in active if f['reached'] == 'unreached' and f['confidence'] == 'medium'], 100)
    table('Reached or unknown + high confidence', [f for f in active if f['reached'] != 'unreached' and f['confidence'] == 'high'], 100)
    w('\nEverything else (medium reached/unknown, all low) is in findings.json only.')
    pathlib.Path(args.out, 'REPORT.md').write_text('\n'.join(L) + '\n')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('build_dir')
    ap.add_argument('--coverage')
    ap.add_argument('--out', default='port_lint_out')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--files', help='regex on the repo-relative path of the TUs to scan')
    ap.add_argument('--root', help='scan this checkout instead of the one the compile database was configured for')
    ap.add_argument('--reviewed', default=str(HERE / 'reviewed.txt'))
    ap.add_argument('--defs-index', help='defs.json of an earlier full run: function definitions of the TUs not scanned now (for --files runs)')
    ap.add_argument('--lift', help='lift_data.c (default: <root>/src/port/generated/lift_data.c)')
    args = ap.parse_args()
    from pl_common import load_db
    from pl_scan import scan_one
    root, jobs = load_db(args.build_dir, args.root, args.files)
    if not jobs:
        sys.exit('no game translation units found in %s/compile_commands.json' % args.build_dir)
    lift = args.lift or os.path.join(root, 'src/port/generated/lift_data.c')
    coverage = json.load(open(args.coverage)) if args.coverage else None
    os.makedirs(args.out, exist_ok=True)
    t0 = time.time()
    work = [(f, a, root, lift) for f, a in jobs]
    results = []
    with ProcessPoolExecutor(max_workers=max(1, min(args.jobs, 4)), initializer=_init_worker) as ex:
        for i, r in enumerate(ex.map(scan_one, work, chunksize=2)):
            results.append(r)
            if (i + 1) % 50 == 0:
                print('  %d/%d TUs' % (i + 1, len(work)), file=sys.stderr, flush=True)
    out, errs, all_defs = resolve(results, args, root, coverage)
    if not args.files:
        json.dump(all_defs, open(pathlib.Path(args.out, 'defs.json'), 'w'))
    json.dump(dict(root=root, tus=len(work), parse_errors=errs, findings=out), open(pathlib.Path(args.out, 'findings.json'), 'w'), indent=1)
    write_report(out, errs, args, len(work), time.time() - t0)
    c = collections.Counter((f['cls'], f['confidence']) for f in out if not f['suppressed'])
    print('%d findings in %.0fs -> %s' % (len(out), time.time() - t0, args.out))
    for k in sorted(c):
        print('  %-14s %-7s %d' % (k[0], k[1], c[k]))
    for p, e in errs[:5]:
        print('parse problem:', p, e[:200], file=sys.stderr)


if __name__ == '__main__':
    main()
