#!/usr/bin/env python3
"""Validates port_lint against bugs that were already fixed: for each merged PR, scans the first parent of its merge commit
(the buggy state), checks that a finding of confidence medium or higher sits on the lines the PR removed, then scans the
merge commit and checks that the finding is gone from the lines the PR wrote.

  validate.py --worktree DIR --build-dir DIR [--repo DIR] [--classes ...] PR [PR ...]

DIR (--worktree) is a throwaway worktree of the repository (`git worktree add --detach DIR origin/main`); it is moved
between commits. --build-dir is any build dir with a compile_commands.json for the game TUs (its sources are remapped onto
the worktree, see port_lint.py --root). Needs the `gh` CLI for the merge commits."""
import argparse
import json
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
DEFS = []


def run(*cmd, cwd=None):
    return subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, check=True).stdout


def hunks(wt, a, b, f):
    """(old ranges, new ranges) of the changed lines of file f between commits a and b."""
    out = run('git', 'diff', '-U0', a, b, '--', f, cwd=wt)
    old, new = [], []
    for m in re.finditer(r'^@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@', out, re.M):
        os_, oc, ns, nc = int(m.group(1)), int(m.group(2) or 1), int(m.group(3)), int(m.group(4) or 1)
        old.append((os_, os_ + max(oc, 1) - 1))
        new.append((ns, ns + max(nc, 1) - 1))
    return old, new


def scan(wt, build_dir, files_re, out, coverage=None):
    cmd = [sys.executable, os.path.join(HERE, 'port_lint.py'), build_dir, '--root', wt, '--files', files_re, '--out', out, '--jobs', '2',
           '--reviewed', os.devnull] + (['--defs-index', DEFS[0]] if DEFS else [])
    r = subprocess.run(['nice'] + cmd, capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stderr[-800:])
    return json.load(open(os.path.join(out, 'findings.json')))['findings']


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('prs', nargs='+', type=int)
    ap.add_argument('--worktree', required=True)
    ap.add_argument('--build-dir', required=True)
    ap.add_argument('--repo', help='GitHub repo (default: from the worktree remote)')
    ap.add_argument('--defs-index', help='defs.json of a full port_lint run (the arity check needs definitions from TUs that are not rescanned)')
    ap.add_argument('--min-conf', default='medium', choices=['high', 'medium', 'low'])
    args = ap.parse_args()
    rank = {'high': 0, 'medium': 1, 'low': 2}
    rows = []
    if args.defs_index:
        DEFS.append(os.path.abspath(args.defs_index))
    for pr in args.prs:
        ghargs = ['gh', 'pr', 'view', str(pr), '--json', 'title,mergeCommit,files']
        if args.repo:
            ghargs += ['-R', args.repo]
        info = json.loads(run(*ghargs, cwd=args.worktree))
        after = info['mergeCommit']['oid']
        before = run('git', 'rev-parse', after + '^1', cwd=args.worktree).strip()
        cfiles = [f['path'] for f in info['files'] if f['path'].startswith('game/src/') and f['path'].endswith('.c')]
        allfiles = [f['path'] for f in info['files'] if f['path'].startswith('game/')]
        if not cfiles:
            rows.append((pr, info['title'], 'no game .c file changed', None, None))
            continue
        fre = '^(' + '|'.join(re.escape(f) for f in cfiles) + ')$'
        res = {}
        for label, rev in (('before', before), ('after', after)):
            run('git', 'checkout', '--detach', '-q', rev, cwd=args.worktree)
            with tempfile.TemporaryDirectory() as td:
                res[label] = scan(args.worktree, args.build_dir, fre, td)
        site_hits, site_left = [], []
        for f in allfiles:
            try:
                old, new = hunks(args.worktree, before, after, f)
            except subprocess.CalledProcessError:
                continue
            for fd in res['before']:
                if fd['file'] == f and rank[fd['confidence']] <= rank[args.min_conf] and any(a - 1 <= fd['line'] <= b + 1 for a, b in old):
                    site_hits.append(fd)
            for fd in res['after']:
                if fd['file'] == f and rank[fd['confidence']] <= rank[args.min_conf] and any(a - 1 <= fd['line'] <= b + 1 for a, b in new):
                    site_left.append(fd)
        # the cleared check compares by class: a finding of a class that hit before and is still on the new lines
        classes = {h['cls'] for h in site_hits}
        left = [x for x in site_left if x['cls'] in classes]
        best = sorted(site_hits, key=lambda x: (rank[x['confidence']], x['line']))[0] if site_hits else None
        rows.append((pr, info['title'], 'HIT' if best else 'MISS', best, left, len(site_hits), len(res['before']), len(res['after'])))
    print('| PR | title | before the fix | after the fix |')
    print('|---|---|---|---|')
    for r in rows:
        pr, title, status = r[0], r[1], r[2]
        if r[3] is None and status != 'HIT':
            print('| #%d | %s | %s | - |' % (pr, title, status))
            continue
        best, left = r[3], r[4]
        print('| #%d | %s | HIT: %d finding(s) on the removed lines; best %s/%s `%s:%d` (%s) | %s |' % (
            pr, title, r[5], best['cls'], best['confidence'], best['file'], best['line'], best['why'][:110].replace('|', '/'),
            'cleared' if not left else 'STILL FLAGGED: ' + '; '.join('%s:%d %s' % (x['file'], x['line'], x['why'][:60]) for x in left[:2])))


if __name__ == '__main__':
    main()
