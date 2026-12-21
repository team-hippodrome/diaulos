#!/usr/bin/env python3 -I
"""Reads the Stadium 2 sound driver's data tables out of the US ROM (and the sources that feed the audio thread), to
prove which driver features no game input can reach. Companion of battle_tables.py; the older scans in scans/ cover the
loader (audio_tbl.py, audio_channels.py) and the GB cries (cry_commands.py).

Usage: ROM=/path/to/baserom.z64 tools/evidence/audio_tables.py <command>
  ops        the audio-thread command ops (func_80018078 / func_80018828 switch cases) that any caller of the six queue
             functions (func_800186B8, func_80018704, func_80018728, func_8001874C, func_8001877C, AudioThread_QueueCmdPtr)
             passes, read from the sources; ops with a case in the switches that nothing sends are listed
  tables     medium and cache policy of every font, sample bank and sequence table entry (MEDIUM_UNK, cache policies 0/1)
  specs      the nine AudioSpecs (D_80094658): their reverb settings (sub-delay, mix reverb, leak, filter) and cache sizes
  fonts      every sample of every sound font: codec, medium, loop count; instruments/drums/sfx with a sample
  seq        walks the 137 sequences: sequence-level, channel-level and layer-level commands used (arguments from the
             table at 0x8008FC30, layer notes with the channel's large-note state), and which sequences use each
  gb         the GB cry records (D_80092620 -> D_80094454): channels and command bytes used by the 251 cries a caller can start
Addresses: the main segment maps vram 0x80000400 to ROM 0x1000. Fonts at ROM 0x4AD450, sample banks 0x50F7E0, sequences
0x14D6660 (14640.c func_80015AB8).
"""
import collections, os, re, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SEQ_BASE, FONT_BASE, BANK_BASE = 0x14D6660, 0x4AD450, 0x50F7E0
ARG_TABLE = 0x8008FC30  # one byte per command 0xA0..0xFF: low 2 bits = number of arguments, bits 7.. = u16 flags
ROM = None
# sequence-level commands 0xC0..0xF1 (1CDC0.c func_8001ED64): argument bytes
SEQ_ARGS = {0xF1: 1, 0xDF: 1, 0xDE: 1, 0xDD: 1, 0xDC: 1, 0xDB: 1, 0xDA: 3, 0xD9: 1, 0xD7: 2, 0xD6: 2, 0xD5: 1, 0xD3: 1,
            0xD2: 2, 0xD1: 2, 0xD0: 1, 0xCE: 1, 0xCD: 2, 0xCC: 1, 0xC9: 1, 0xC8: 1, 0xC7: 3, 0xC2: 2, 0xC5: 2, 0xEF: 3,
            0xC4: 2, 0xC3: 2}


def rom():
    global ROM
    if ROM is None:
        path = os.environ.get("ROM") or os.environ.get("PORT_ROM")
        if not path:
            sys.exit("set ROM (or PORT_ROM) to the US baserom.z64")
        ROM = open(path, "rb").read()
    return ROM


def off(v):
    return v - 0x7FFFF400


def u32(o):
    return struct.unpack(">I", rom()[o:o + 4])[0]


def table(vram):
    """(entries) of an AudioTable: header 16 bytes (numEntries s16, unk s16, romAddr u32), entries of 16 bytes"""
    o = off(vram)
    n = struct.unpack(">h", rom()[o:o + 2])[0]
    out = []
    for i in range(n):
        out.append(struct.unpack(">IIbbHHH", rom()[o + 16 + 16 * i:o + 16 + 16 * i + 16]))
    return out


def cmd_ops():
    """collect the op byte of every command the game queues"""
    pat = re.compile(r"(func_80018704|func_80018728|func_8001874C|func_8001877C|AudioThread_QueueCmdPtr|func_800186B8)\((.*)")
    sent = collections.defaultdict(list)
    open_calls = []
    for dirpath, _, files in os.walk(os.path.join(ROOT, "game", "src")):
        for fn in files:
            if not fn.endswith(".c"):
                continue
            p = os.path.join(dirpath, fn)
            for ln, line in enumerate(open(p, errors="replace"), 1):
                m = pat.search(line)
                if not m or re.match(r"\s*(void|s32|u32)\s", line):
                    continue
                consts = re.findall(r"0x([0-9A-Fa-f]{8})U?", m.group(2))
                loc = "%s:%d" % (os.path.relpath(p, ROOT), ln)
                if consts:
                    for c in consts:
                        sent[int(c[:2], 16)].append(loc)
                else:
                    open_calls.append((loc, line.strip()))
    print("ops sent (op: count):", " ".join("%02X:%d" % (o, len(l)) for o, l in sorted(sent.items())))
    print("calls whose first argument is not a literal (the op is built from a variable that is initialised from a literal):")
    for loc, line in open_calls:
        print("  ", loc, line)
    handled = set()
    src = open(os.path.join(ROOT, "game/src/186C0.c")).read()
    for name, lo, hi in (("func_80018078", "void func_80018078", "// MM AudioThread_SetFadeOutTimer"),
                         ("func_80018CFC", "void func_80018CFC", "// Close to Majora's Mask AudioThread_ProcessChannelCmd"),
                         ("func_80018ED4", "void func_80018ED4", "// MM AudioThread_Noop1Cmd")):
        body = src[src.index(lo):src.index(hi, src.index(lo))]
        cases = {int(c, 16) for c in re.findall(r"case 0x([0-9A-Fa-f]+):", body)}
        # a nested switch (cmd->asInt) is not an op
        if name == "func_80018078":
            nested = src[src.index("case 0x83:"):src.index("case 0xF0:")]
            cases -= {int(c, 16) for c in re.findall(r"case 0x([0-9A-Fa-f]+):", nested) if c in ("0",)}
            cases -= {0xFF} if False else set()
        print("%s cases: %s" % (name, " ".join("%02X" % c for c in sorted(cases))))
        print("   never sent:", " ".join("%02X" % c for c in sorted(cases - set(sent))))


def cmd_tables():
    for name, addr in (("fonts", 0x80085D60), ("banks", 0x80086330), ("sequences", 0x80086420)):
        ents = table(addr)
        print(name, len(ents), "medium/cachePolicy:", dict(collections.Counter((e[2], e[3]) for e in ents)))


def cmd_specs():
    for s in range(9):
        o = off(0x80094658) + s * 0x38
        freq, u4, notes, seqp, u7, u8, nrev = struct.unpack(">IBBBBBB", rom()[o:o + 10])
        rp = u32(o + 12)
        caches = struct.unpack(">IIIIIIii", rom()[o + 0x18:o + 0x38])
        print("spec", s, "freq", freq, "notes", notes, "reverbs", nrev, "caches(seq,font,bank | seq,font,bank | sample p,t)", caches)
        for j in range(nrev):
            p = off(rp) + j * 0x18
            ds = rom()[p]
            dn, dec, sub, subv, vol, rtl, ltr = struct.unpack(">7H", rom()[p + 2:p + 16])
            mix = struct.unpack(">b", rom()[p + 16:p + 17])[0]
            mst, lpl, lpr = struct.unpack(">Hhh", rom()[p + 18:p + 24])
            print("   reverb", j, "downsample", ds, "delay", dn, "subDelay", sub, "mixReverbIndex", mix, "leak", rtl, ltr,
                  "lowpass", lpl, lpr)


def cmd_fonts():
    fonts = table(0x80085D60)
    flags = collections.Counter()
    codecs = collections.Counter()
    media = collections.Counter()
    where = collections.defaultdict(set)
    r = rom()
    for fid, (ra, size, med, cp, s1, s2, s3) in enumerate(fonts):
        if size == 0:  # an alias: romAddr is the index of the font it repeats
            ra, size, med, cp, s1, s2, s3 = fonts[ra]
        base = FONT_BASE + ra
        ninst, ndrum, nsfx = s2 >> 8, s2 & 0xFF, s3

        def raw(o):
            return struct.unpack(">I", r[base + o:base + o + 4])[0]

        def sample(o):
            if o == 0:
                return
            bits = raw(o)
            c, m = (bits >> 28) & 7, (bits >> 26) & 3
            codecs[c] += 1
            media[m] += 1
            flags["bit25 (sample cache: func_80016C78 usedSamples)"] += (bits >> 25) & 1
            flags["isRelocated already"] += (bits >> 24) & 1
            flags["size 0"] += (bits & 0xFFFFFF) == 0
            where[c].add(fid)
        lo = raw(0)
        for i in range(ndrum if lo else 0):
            d = raw(lo + 4 * i)
            if d:
                sample(raw(d + 4))
        lo = raw(4)
        for i in range(nsfx if lo else 0):
            sample(raw(lo + 8 * i))
        for i in range(min(ninst, 126)):
            o = raw(8 + 4 * i)
            if not o:
                continue
            if r[base + o + 1] != 0:
                sample(raw(o + 8))
            sample(raw(o + 16))
            if r[base + o + 2] != 0x7F:
                sample(raw(o + 24))
    print("sample codecs (0 ADPCM, 1 S8, 2 S16 half-frame, 3 ..., 5 stream, 6 small ADPCM, 7):",
          {c: (n, sorted(where[c])[:6]) for c, n in sorted(codecs.items())})
    print("sample media:", dict(media))
    print("sample flags:", dict(flags))


# ---- the sequence walker -------------------------------------------------------------------------------------
def arg_spec(cmd):
    v = rom()[off(ARG_TABLE) + cmd - 0xA0]
    n = v & 3
    sizes = []
    for _ in range(n):
        sizes.append(2 if v & 0x80 else 1)
        v = (v << 1) & 0xFF
    return sizes


def read(base, pc, sizes):
    out = []
    for s in sizes:
        out.append(int.from_bytes(rom()[base + pc:base + pc + s], "big"))
        pc += s
    return out, pc


def compressed(base, pc):
    b = rom()[base + pc]
    if b & 0x80:
        return ((b & 0x7F) << 8) | rom()[base + pc + 1], pc + 2
    return b, pc + 1


class Walk:
    def __init__(self, sid, base, size):
        self.sid, self.base, self.size = sid, base, size
        self.seq = collections.Counter()
        self.chan = collections.Counter()
        self.layer = collections.Counter()
        self.chan_args = collections.defaultdict(set)
        self.seen_ch = set()
        self.seen_ly = set()
        self.dyn = 0
        self.dyn_tables = set()
        self.seq_tables = set()

    def flow(self, cmd, pc, a, stack):
        """control flow of 0xF2..0xFF: returns (next pcs, falls_through)"""
        sg = lambda x: x - 256 if x & 0x80 else x
        if cmd == 0xFF:
            return [], False
        if cmd == 0xFC:
            return [("call", a, pc)], False
        if cmd in (0xF5, 0xF9, 0xFA):
            return [("jump", a)], True
        if cmd == 0xFB:
            return [("jump", a)], False
        if cmd in (0xF2, 0xF3):
            return [("jump", pc + sg(a & 0xFF))], True
        if cmd == 0xF4:
            return [("jump", pc + sg(a & 0xFF))], False
        return [], True

    def script(self, start, level, counter, large0=False):
        """walk one script (sequence, channel or layer) from start; returns the channel/layer starts found"""
        starts = []
        tables, use_c5, use_98 = set(), False, False
        work = [(start, large0, ())]
        seen = set()
        while work:
            pc, large, rets = work.pop()
            while 0 <= pc < self.size:
                key = (pc, large, rets)
                if key in seen:
                    break
                seen.add(key)
                cmd = rom()[self.base + pc]
                pc += 1
                if level == "layer":
                    if cmd <= 0xC0:
                        pc = self.layer_note(cmd, pc, large)
                        counter["note"] += 1
                        continue
                    if cmd >= 0xF2:
                        sizes = arg_spec(cmd)
                        args, pc = read(self.base, pc, sizes)
                        counter[cmd] += 1
                        a = args[0] if args else 0
                        nxt, ft = self.flow(cmd, pc, a, rets)
                        if cmd == 0xFF:
                            if rets:
                                pc, rets = rets[-1], rets[:-1]
                                continue
                            break
                        if cmd in (0xFD, 0xFE):
                            break
                        if cmd == 0xFC:
                            work.append((a, large, rets + (pc,)))
                            continue
                        for n in nxt:
                            work.append((n[1], large, rets))
                        if not ft:
                            break
                        continue
                    counter[cmd] += 1
                    pc = self.layer_args(cmd, pc)
                    continue
                if level == "seq" and 0xC0 <= cmd < 0xF2:
                    counter[cmd] += 1
                    if cmd == 0xC6:
                        break
                    pc += SEQ_ARGS.get(cmd, 0)
                    continue
                if cmd >= 0xA0 and (level != "seq" or cmd >= 0xF2):
                    sizes = arg_spec(cmd)
                    args, pc = read(self.base, pc, sizes)
                    counter[cmd] += 1
                    for i, a in enumerate(args):
                        self.chan_args[(level, cmd, i)].add(a)
                    if cmd >= 0xF2:
                        a = args[0] if args else 0
                        if cmd == 0xFD:  # delay, compressed u16 follows
                            _, pc = compressed(self.base, pc) if level != "seq" or True else (0, pc)
                        nxt, ft = self.flow(cmd, pc, a, rets)
                        if cmd == 0xFF:
                            if rets:
                                pc, rets = rets[-1], rets[:-1]
                                continue
                            break
                        if cmd == 0xFC:
                            work.append((a, large, rets + (pc,)))
                            continue
                        for n in nxt:
                            work.append((n[1], large, rets))
                        if not ft:
                            break
                        continue
                    if level == "chan":
                        if cmd == 0xC4:
                            large = True
                        elif cmd == 0xC3:
                            large = False
                        elif cmd == 0xE8:
                            pc += 5
                        elif cmd == 0xC2:
                            tables.add(args[0])
                        elif cmd == 0xC5:
                            self.dyn += 1
                            use_c5 = True
                        elif cmd == 0xEA:
                            break
                    elif level == "seq":
                        if cmd == 0xFD:
                            pass
                    continue
                if level == "seq":
                    self.seq_low(cmd, pc, counter, starts)
                    pc = self.seq_low_len(cmd, pc)
                    if cmd == 0xFF:
                        break
                    continue
                # channel commands 0x00..0x9F
                if cmd >= 0x70:
                    hi = cmd & 0xF8
                    counter[hi] += 1
                    if hi == 0x88:
                        t, pc = read(self.base, pc, [2])
                        starts.append(("layer", t[0], large))
                    elif hi == 0x78:
                        t, pc2 = read(self.base, pc, [2])
                        s = t[0] - 0x10000 if t[0] & 0x8000 else t[0]
                        starts.append(("layer", pc2 + s, large))
                        pc = pc2
                    elif hi == 0x98:
                        self.dyn += 1
                        use_98 = True
                    continue
                hi = cmd & 0xF0
                counter[hi] += 1
                if hi == 0x20:
                    t, pc = read(self.base, pc, [2])
                    starts.append(("chan", t[0], large))
                elif hi in (0x30, 0x40):
                    pc += 1
        for t in tables:  # entries of a dynamic table (over-approximation: entries until one is out of range)
            for i in range(64):
                o = t + 2 * i
                if o + 2 > self.size:
                    break
                v = int.from_bytes(rom()[self.base + o:self.base + o + 2], "big")
                if v >= self.size:
                    break
                if use_98:
                    starts.append(("layer", v, large0))
                if use_c5:
                    starts.append(("chan", v, large0))
        return starts

    def seq_low(self, cmd, pc, counter, starts):
        hi = cmd & 0xF0
        counter[hi] += 1
        if hi in (0x90, 0xA0):
            t = int.from_bytes(rom()[self.base + pc:self.base + pc + 2], "big")
            if hi == 0xA0:
                t = pc + 2 + (t - 0x10000 if t & 0x8000 else t)
            starts.append(("chan", t, False))

    def seq_low_len(self, cmd, pc):
        hi = cmd & 0xF0
        if hi in (0x90, 0xA0):
            return pc + 2
        if hi == 0xB0:
            return pc + 3
        if hi == 0x60:
            return pc + 2
        return pc

    def layer_args(self, cmd, pc):
        if cmd == 0xF1:
            self.chan_args[("layer", cmd, 0)].add(rom()[self.base + pc])
        if cmd in (0xC1, 0xCA, 0xC9, 0xC2, 0xC6, 0xCF, 0xCD, 0xCE, 0xF1):
            return pc + 1
        if cmd == 0xC3:
            return compressed(self.base, pc)[1]
        if cmd == 0xC7:
            mode = rom()[self.base + pc]
            pc += 2
            return pc + 1 if mode & 0x80 else compressed(self.base, pc)[1]
        if cmd == 0xCB:
            return pc + 3
        if cmd == 0xF0:
            return pc + 2
        return pc

    def layer_note(self, cmd, pc, large):
        if cmd == 0xC0:
            return compressed(self.base, pc)[1]
        top = cmd & 0xC0
        if large:
            if top == 0x00:
                return compressed(self.base, pc)[1] + 2
            if top == 0x40:
                return compressed(self.base, pc)[1] + 1
            return pc + 2
        if top == 0x00:
            return compressed(self.base, pc)[1]
        return pc


def cmd_seq():
    seqs = table(0x80086420)
    total = {"seq": collections.defaultdict(set), "chan": collections.defaultdict(set), "layer": collections.defaultdict(set)}
    args = collections.defaultdict(set)
    nchan = nlayer = dyn = 0
    r = rom()
    for sid, (ra, size, med, cp, s1, s2, s3) in enumerate(seqs):
        if size == 0:  # an alias of another sequence
            ra, size = seqs[ra][0], seqs[ra][1]
        w = Walk(sid, SEQ_BASE + ra, size)
        pend = [("seq", 0, False)]
        done = set()
        while pend:
            kind, pc, large = pend.pop()
            if (kind, pc, large) in done:
                continue
            done.add((kind, pc, large))
            ctr = {"seq": w.seq, "chan": w.chan, "layer": w.layer}[kind]
            for s in w.script(pc, kind, ctr, large):
                pend.append(s)
        nchan += sum(1 for d in done if d[0] == "chan")
        nlayer += sum(1 for d in done if d[0] == "layer")
        dyn += w.dyn
        for lvl, ctr in (("seq", w.seq), ("chan", w.chan), ("layer", w.layer)):
            for c in ctr:
                total[lvl][c].add(sid)
        for k, v in w.chan_args.items():
            args[k] |= v
    print("sequences", len(seqs), "channel starts", nchan, "layer starts", nlayer, "dynamic-table starts (C2/C5, 0x98)", dyn)
    for lvl in ("seq", "chan", "layer"):
        print("--", lvl)
        for c in sorted(total[lvl], key=str):
            print("  ", c if isinstance(c, str) else "%02X" % c, len(total[lvl][c]), sorted(total[lvl][c])[:8])
    for key in sorted(args):
        if key[1] in (0xD0, 0xE6, 0xA4, 0xB0, 0xB3, 0xF1) and key[0] != "seq":
            print("%s cmd %02X arg %d values:" % (key[0], key[1], key[2]), sorted(args[key])[:20])


def cmd_gb():
    r = rom()
    recs = [struct.unpack(">BBHH", r[off(0x80092620) + i * 6:off(0x80092620) + i * 6 + 6]) for i in range(251)]
    args = {0xD8: 1, 0xD9: 1, 0xDA: 2, 0xDB: 1, 0xDC: 1, 0xDD: 1, 0xDE: 1, 0xE1: 2, 0xE2: 1, 0xE3: 1, 0xE4: 1, 0xE5: 1,
            0xE6: 2, 0xE7: 1, 0xE8: 1, 0xE9: 1, 0xEF: 1, 0xF0: 1, 0xFA: 1, 0xFD: 2}
    chans = collections.Counter()
    cmds = collections.defaultdict(set)
    for i, rec in enumerate(recs):
        hdr = u32(off(0x80094454) + 4 * rec[0])
        for k in range(((r[off(hdr)] >> 6) & 3) + 1):
            e = hdr + 8 * k
            ch = r[off(e)] & 7
            chans[ch] += 1
            p = off(u32(off(e + 4)))
            while True:
                c = r[p]
                p += 1
                if c == 0xFF:
                    cmds["FF"].add(i + 1)
                    break
                if c >= 0xD0:
                    cmds[c].add(i + 1)
                    p += args.get(c, 0) + (1 if c == 0xD8 and ch & 3 != 3 else 0)
                else:
                    p += 2 if ch & 3 == 3 else 3
    print("cry records 1..251 (func_80026068 starts record arg-1 for arg < 0xFC), channels started:", dict(chans))
    print("command bytes >= 0xD0 in their streams:", {(c if isinstance(c, str) else "%02X" % c): len(v) for c, v in cmds.items()})


if __name__ == "__main__":
    cmds = {"ops": cmd_ops, "tables": cmd_tables, "specs": cmd_specs, "fonts": cmd_fonts, "seq": cmd_seq, "gb": cmd_gb}
    if len(sys.argv) < 2 or sys.argv[1] not in cmds:
        print(__doc__)
        sys.exit(1)
    cmds[sys.argv[1]]()
