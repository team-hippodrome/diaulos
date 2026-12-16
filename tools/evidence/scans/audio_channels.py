from romutil import load_rom
import sys,collections
import audio_tbl as tbl
r=tbl.r
n,u,ra,seqs=tbl.table(0x80086420)
SEQBASE=0x14D6660
FT=tbl.off(0x8008FC30)
def targ(cmd):
    v=r[FT+cmd-0xA0]; return v&3, v
def readargs(base,pc,cmd):
    v=r[FT+cmd-0xA0]; k=v&3; args=[]
    for i in range(k):
        if v&0x80: args.append(int.from_bytes(r[base+pc:base+pc+2],'big')); pc+=2
        else: args.append(r[base+pc]); pc+=1
        v=(v<<1)&0xff
    return args,pc
one={0xF1,0xDF,0xDE,0xDD,0xDC,0xDB,0xD9,0xD5,0xD3,0xD0,0xCE,0xCC,0xC9,0xC8}
two={0xD7,0xD6,0xD1,0xD2,0xCD,0xC2,0xC5,0xC3}
def c_args(cmd):
    if cmd in one: return 1
    if cmd in two: return 2
    if cmd in (0xDA,0xC7,0xEF): return 3
    if cmd==0xC4: return 2
    return 0
res=collections.defaultdict(lambda: collections.Counter())
def chan(sid,base,size,start):
    seen=set(); stack=[start]; starts=[]
    while stack:
        pc=stack.pop()
        while 0<=pc<size and pc not in seen:
            seen.add(pc); cmd=r[base+pc]; pc+=1
            if cmd==0xFD:
                pc+= 2 if r[base+pc]&0x80 else 1; continue
            if cmd>=0xA0:
                args,pc=readargs(base,pc,cmd)
                if cmd>=0xF2:
                    a=args[0] if args else 0
                    sg=lambda x:x-256 if x&0x80 else x
                    if cmd==0xFF: break
                    if cmd==0xFC: stack.append(pc); pc=a; continue
                    if cmd in (0xF5,0xF9,0xFA): stack.append(a); continue
                    if cmd==0xFB: pc=a; continue
                    if cmd in (0xF2,0xF3): stack.append(pc+sg(a&0xff)); continue
                    if cmd==0xF4: pc=pc+sg(a&0xff); continue
                if cmd==0xEA: break
                if cmd==0xE8: pc+=5
                res[sid][cmd]+=1
                continue
            if cmd>=0x70:
                if (cmd&0xF8) in (0x78,0x88): pc+=2
                res[sid][cmd&0xF8]+=1; continue
            hi=cmd&0xF0
            res[sid][hi]+=1
            if hi==0x20:
                starts.append(int.from_bytes(r[base+pc:base+pc+2],'big')); pc+=2
            elif hi in (0x30,0x40): pc+=1
    return starts
for sid,(roma,size,med,cp,s1,s2,s3) in enumerate(seqs):
    if size==0: roma,size=seqs[roma][0],seqs[roma][1]
    base=SEQBASE+roma
    # seq level: gather channel starts
    seen=set(); stack=[0]; chs=[]
    while stack:
        pc=stack.pop()
        while 0<=pc<size and pc not in seen:
            seen.add(pc); cmd=r[base+pc]; pc+=1
            if cmd==0xFD:
                pc+= 2 if r[base+pc]&0x80 else 1; continue
            if cmd>=0xF2:
                args,pc=readargs(base,pc,cmd); a=args[0] if args else 0
                sg=lambda x:x-256 if x&0x80 else x
                if cmd==0xFF: break
                if cmd==0xFC: stack.append(pc); pc=a; continue
                if cmd in (0xF5,0xF9,0xFA): stack.append(a); continue
                if cmd==0xFB: pc=a; continue
                if cmd in (0xF2,0xF3): stack.append(pc+sg(a&0xff)); continue
                if cmd==0xF4: pc=pc+sg(a&0xff); continue
                continue
            if cmd>=0xC0:
                if cmd==0xC6: break
                if cmd==0xFD: pass
                pc+=c_args(cmd); continue
            hi=cmd&0xF0
            if hi==0x90: chs.append(int.from_bytes(r[base+pc:base+pc+2],'big')); pc+=2
            elif hi==0xA0:
                o=int.from_bytes(r[base+pc:base+pc+2],'big'); o=o-65536 if o&0x8000 else o
                pc+=2; chs.append(pc+o)
            elif hi==0xB0: res[sid]['seqB0']+=1; pc+=3
            elif hi==0x60: res[sid]['seq60']+=1; pc+=2
            elif hi==0x80 or hi==0x70: pass
    todo=list(chs); done=set()
    while todo:
        s=todo.pop()
        if s in done: continue
        done.add(s); todo+=chan(sid,base,size,s)
tot=collections.Counter()
for sid,c in res.items():
    for k,v in c.items(): tot[k]+=v
print({hex(k) if isinstance(k,int) else k:v for k,v in sorted(tot.items(),key=lambda x:str(x[0]))})
for k in (0x10,0x60,'seq60',0xEB):
    print(k,[ (s,c[k]) for s,c in res.items() if c.get(k)][:20])
print('seqs with chan 0x10:',[(s,c[0x10]) for s,c in sorted(res.items()) if c.get(0x10)])

print('seqB0',[(s,c['seqB0']) for s,c in res.items() if c.get('seqB0')]); print('seq60',[(s,c['seq60']) for s,c in res.items() if c.get('seq60')]); print(len(res),'seqs scanned')
