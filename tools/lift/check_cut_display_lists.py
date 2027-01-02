#!/usr/bin/env python3
"""List static display lists that the lifter cut short.

The lifter sizes a data symbol by the distance to the next label it knows, so a display
list with a label inside it (or one it guessed as a scalar) is lifted as one 8-byte Gfx
and the port runs on into the neighboring data. This compares each data label in the
decomp that looks like a display list (starts with a Gfx opcode, has a G_ENDDL) with the
size lift_data.c gives it. Fix a hit by C-owning the list as a Gfx[] in a *_port_globals.c
(copy the words from the asm data file), then regen the lift.

usage: check_cut_display_lists.py <decomp dir> [lift_data.c]
"""
import glob, os, re, sys

GFX_OPS = {0xE7, 0xDE, 0xD9, 0xFC, 0xE3, 0xE2, 0xFD, 0xF5, 0xD7, 0xDB, 0xE6, 0xE8, 0xE9, 0xFA,
           0xFB, 0xD8, 0x01, 0xDA, 0xE1, 0xF3, 0xF2, 0xE4, 0x05, 0x06, 0xED}


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    decomp = sys.argv[1]
    lift_c = sys.argv[2] if len(sys.argv) > 2 else os.path.join(
        os.path.dirname(__file__), '..', '..', 'src', 'port', 'generated', 'lift_data.c')
    lifted = {}
    for line in open(lift_c):
        m = re.match(r'\s*\{ 0x([0-9A-F]+), 0x([0-9A-F]+), \d+, \d+,', line)
        if m:
            lifted[int(m.group(1), 16)] = int(m.group(2), 16)
    hits = 0
    for path in sorted(glob.glob(os.path.join(decomp, 'asm', 'us', 'data', '**', '*.s'), recursive=True)):
        labels, cur = [], None
        for line in open(path):
            m = re.match(r'(?:dlabel|glabel) (\w+)', line)
            if m:
                cur = [m.group(1), None, []]
                labels.append(cur)
                continue
            m = re.search(r'/\* \w+ ([0-9A-F]{8}) ([0-9A-F]{8}) \*/ \.word', line)
            if m and cur:
                if cur[1] is None:
                    cur[1] = int(m.group(1), 16)
                cur[2].append(int(m.group(2), 16))
        for name, addr, words in labels:
            if addr is None or len(words) < 4 or (words[0] >> 24) not in GFX_OPS:
                continue
            ends = [i for i in range(0, len(words) - 1, 2) if words[i] == 0xDF000000 and words[i + 1] == 0]
            if not ends:
                continue
            span = (ends[0] + 2) * 4
            if addr in lifted and lifted[addr] < span:
                hits += 1
                print(f'{name}: lifted {lifted[addr]:#x} bytes, display list is {span:#x}  '
                      f'({os.path.relpath(path, decomp)})')
    print(f'{hits} cut display list(s)')


if __name__ == '__main__':
    main()
