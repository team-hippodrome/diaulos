#!/usr/bin/env python3
"""Generate isolated move routes with prerequisites for successful effects.

Usage: verification_routes.py OUT [MOVE ...] [--seed 1]
Default: all 251 moves, including a separate Splash control. Each move starts a
fresh battle, preventing fainting, copied moves and called moves from corrupting
the following case. Outcomes still require audit; a fixture is not a pass.
"""
import argparse
import json
from pathlib import Path
import runpy

CAMPAIGN = runpy.run_path(str(Path(__file__).with_name('move_anim.py')))
HEALING = {105, 135, 156, 208, 234, 235, 236}
# Moves whose comparison needs the render clock reset again when the move's assets are ready: the original loader
# can take one more game tick than the port's, which put scrolling textures (and, through stale actor update stamps,
# Roar/Whirlwind's target and camera) a frame out of step. Measured on Linux 2026-12-05 (before -> after, max/255):
# Razor Wind 8.8 -> 4.1, Whirlwind 7.7 -> 4.9, Roar 7.1 -> 4.8, Thunder 13.9 -> 3.2, Zap Cannon 11.1 -> 4.2,
# Spark 14.3 -> 3.3. Kinesis and Flash (2026-12-21): the stat change cylinder's spots scrolled out of phase,
# Kinesis 6.7 -> 2.9.
CLOCK_READY = {13, 18, 46, 87, 134, 148, 192, 209}


def make_case(move, seed):
    # Scrolling materials use the global render counter, independently of RNG.
    # Match its presentation phase explicitly on both implementations.
    headers = ['@effect_clock 0\n']
    if move['id'] in CLOCK_READY:
        headers.append('@effect_clock_ready 0\n')
    route = ''.join(CAMPAIGN['make_route']([move], seed))
    mid = move['id']
    if mid in HEALING | {138, 220}:
        headers.append('@hp1 50\n')
    if mid in {173, 214}:
        headers.append('@status1 3\n')
    if mid in {138, 171}:
        headers.append('@status2 3\n')
    if mid == 217:
        headers.append('@hp2 99\n')  # Present's healing branch must have room to heal.
    if mid in {68, 102, 117, 119, 166, 243}:
        route = route.replace('@moves2 150,0,0,0', '@moves2 %d,0,0,0' % (55 if mid == 243 else 33))
    if mid == 214:
        route = route.replace('@moves1 214,0,0,0', '@moves1 214,33,0,0')
    if mid == 160:
        route = route.replace('@moves1 160,0,0,0', '@moves1 160,33,0,0')
    if mid in {114, 244}:
        route = route.replace('@moves2 150,0,0,0', '@moves2 14,0,0,0')
    if mid in {117, 118, 119, 144, 164, 174, 214, 226, 251}:
        # These commands may call another move or omit the ordinary presentation.
        route = route.replace('CU sync:anim1', 'CU sync:exec1', 1)
    if mid == 117:
        # Bide still requires commands on subsequent storing/release turns.
        # Waiting without input only records the first command menu.
        route = route[:route.index('# 117_BIDE (slot 1)')]
        for turn in range(1, 5):
            route += 'sync:cmd 120 A 290 CU sync:exec1\n'
            route += ''.join('shot:117_BIDE_turn%d_%03d 15\n' % (turn, f) for f in range(0, 540, 15))
        route += '60\n'
    return ''.join(headers) + route


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out')
    parser.add_argument('moves', nargs='*')
    parser.add_argument('--seed', type=int, default=1)
    args = parser.parse_args()
    all_moves = CAMPAIGN['load_moves']()
    moves = CAMPAIGN['resolve'](args.moves, all_moves) if args.moves else all_moves
    if any(arg.upper() in ('150', 'SPLASH') for arg in args.moves):
        moves.append(all_moves[149])
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    manifest = []
    for move in moves:
        name = '%03d_%s.route' % (move['id'], move['name'].lower())
        route = make_case(move, args.seed)
        (out / name).write_text(route)
        manifest.append(dict(**move, route=name, seed=args.seed,
                             fixtures=[line for line in route.splitlines() if line.startswith('@')]))
    (out / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    print('%d isolated routes -> %s' % (len(manifest), out))


if __name__ == '__main__':
    main()
