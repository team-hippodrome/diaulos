from romutil import load_rom
import sys,re,struct,collections,subprocess
import os
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),".."))
import reachability as R
ROOT=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..",".."))
imgs,parts,lfuncs,syms=R.load_lift(ROOT+"/src/port/generated")
rom=load_rom()
def rom_of(v):
    for vram,size,prom,image in parts:
        if vram<=v<vram+size: return imgs[image][2]+prom+(v-vram)
    return None
from geo_sizes import SIZES
SIZES=SIZES
def rd(v,n=4):
    o=rom_of(v)
    return None if o is None else rom[o:o+n]
def walk(start):
    ops=collections.Counter(); seen=set(); todo=[start]
    while todo:
        pc=todo.pop()
        while True:
            if pc in seen: break
            seen.add(pc)
            w=rd(pc,8)
            if not w or len(w)<8: return None
            op=w[0]
            if op>0x2A: return None
            ops[op]+=1
            if op in (0,2,3):
                t=struct.unpack('>I',w[4:])[0]
                if op==2: pc=t; continue
                todo.append(pc+8); pc=t; continue
            if op in (1,4): break
            if op in (0x27,0x2A): pc+=8; continue
            if op==0x12: break
            if op not in SIZES: return None
            pc+=SIZES[op]
    return ops
if __name__=='__main__':
    out=subprocess.check_output("grep -rhoE 'process_geo_layout\\([^;]*\\)' %s/game/src"%ROOT,shell=True).decode()
    names=set(re.findall(r'D_([0-9A-F]{8})',out))|{'80094C64','80094CF8'}
    tot=collections.Counter(); bad=[]
    for n in sorted(names):
        v=int(n,16); ops=walk(v)
        if ops is None: bad.append(n); continue
        print(n,{hex(k):c for k,c in sorted(ops.items())})
    print('bad',bad)
