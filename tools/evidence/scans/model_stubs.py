from romutil import load_rom
import sys, os, re, collections
import os
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),".."))
import reachability as R
ROOT=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..",".."))
gen=ROOT+"/src/port/generated"
imgs, parts, lfuncs, syms = R.load_lift(gen)
rom=load_rom()
def vram_of(rom_off):
    for vram,size,prom,image in parts:
        base=imgs[image][2]+prom
        if base<=rom_off<base+size: return vram+rom_off-base
imgs_d={n:o for n,v,o in imgs}
# find j-stubs in 0x81000000..0x81000400: locate by parts
stubs={}
for vram,size,prom,image in parts:
    if 0x81000000<=vram<0x81100000:
        base=imgs[image][2]+prom
        print(hex(vram),hex(size),hex(base))
base=0x15e8b0
name_of={a:n for a,n in lfuncs}
stub={}
for off in range(0,0x400,8):
    w=int.from_bytes(rom[base+off:base+off+4],"big")
    if (w&0xFC000000)==0x08000000:
        t=0x80000000|((w&0x03FFFFFF)<<2)
        t=(w&0x03FFFFFF)<<2 | 0x80000000
        # targets are 0x81xxxxxx etc: recover by checking name_of
        for hi in (0x80000000,0x81000000,0x82000000,0x83000000):
            pass
        stub[0x81000000+off]=w
import pickle
scans=[("rom",rom)]+[("yay0@%s"%(hex(o) if o>=0 else "nested"),d) for o,d in R.blobs_of(rom)]
print(len(scans),"scans")
words={tag:R.words_of(b) for tag,b in scans}
want=set(stub)
hits=collections.defaultdict(list)
for tag,w in words.items():
    for i,x in enumerate(w):
        if x in want: hits[x].append((tag,i*4))
pickle.dump((stub,dict(hits)),open("hits.pkl","wb"))
for s,w in sorted(stub.items()):
    t=(w&0x03FFFFFF)<<2
    cands=[name_of.get(t|h) for h in (0x80000000,0x81000000,0x8000000,0)]
    n=[c for c in cands if c]
    h=hits.get(s,[])
    print(hex(s),n[:1],len(h),h[:4])
