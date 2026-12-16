from romutil import load_rom
import sys, struct, collections, pickle
import os
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),".."))
import reachability as R
from geo_sizes import SIZES
rom=load_rom()
be32=lambda d,o: struct.unpack('>I',d[o:o+4])[0]
def walk(d,start,link,ops,seen):
    todo=[start]
    while todo:
        pc=todo.pop()
        while True:
            if pc in seen: break
            if pc<0 or pc+8>len(d): return False
            seen.add(pc); op=d[pc]
            if op>0x2A: return False
            ops[op]+=1
            if op in (0,2,3):
                t=be32(d,pc+4)
                if (t&0xFFF00000)!=link: return False
                t&=0xFFFFF
                if op==2: pc=t; continue
                todo.append(pc+8); pc=t; continue
            if op in (1,4): break
            if op in (0x27,0x2A): pc+=8; continue
            if op==0x12: break
            if op not in SIZES: return False
            pc+=SIZES[op]
    return True
res=[];cnt=collections.Counter()
for off,d in R.blobs_of(rom):
    if len(d)<0x100 or d[0]>>2!=2: continue
    link=(((be32(d,0)&0x03FFFFFF)<<2)|0x80000000)&0xFFF00000
    cands=set()
    for i in range(0x20,min(0x200,len(d)-24),4):
        w=be32(d,i)
        if w>>26!=0xF: continue
        for j in range(1,5):
            if i+4*j+4>len(d): break
            nx=be32(d,i+4*j)
            if (nx>>26) in (9,0xD) and ((nx>>21)&31)==((w>>16)&31):
                v=((w&0xFFFF)<<16)
                v=(v+struct.unpack('>h',struct.pack('>H',nx&0xFFFF))[0])&0xFFFFFFFF if nx>>26==9 else v|(nx&0xFFFF)
                cands.add(v)
    done=False
    for tl in cands:
        if (tl&0xFFF00000)!=link: continue
        t=tl&0xFFFFF
        if t+0x14>len(d): continue
        gc=d[t+3]
        if gc==0 or gc>60: continue
        lst=be32(d,t+8)
        if (lst&0xFFF00000)!=link or (lst&0xFFFFF)+4*gc>len(d): continue
        lst&=0xFFFFF
        ops=collections.Counter(); ok=True; seen=set()
        for i in range(gc):
            a=be32(d,lst+4*i)
            if (a&0xFFF00000)!=link: ok=False;break
            if not walk(d,a&0xFFFFF,link,ops,seen): ok=False;break
        if ok:
            res.append((off,len(d),gc,dict(ops))); done=True; break
    cnt['model' if done else 'other']+=1
print(cnt)
tot=collections.Counter()
for r in res:
    for k in r[3]: tot[k]+=1
print({hex(k):v for k,v in sorted(tot.items())})
for want in (0x2,0x10,0x11,0x12,0x13,0x15,0x19,0x20,0x26):
    print(hex(want),[(hex(r[0])) for r in res if want in r[3]][:12])
