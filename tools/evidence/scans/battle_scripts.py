from romutil import load_rom
import struct,collections,json
rom=load_rom()
D=0x83D90770
size={0:4,1:4,2:4,3:4,4:8,5:8,6:8,7:8,8:8,9:4,10:4,11:4,12:16,13:8,14:8,15:8,16:4,17:4}
def u32(v): return struct.unpack('>I',rom[v-D:v-D+4])[0]
def u16(v): return struct.unpack('>H',rom[v-D:v-D+2])[0]
scripts={}
for e in range(399):
    p=u32(0x84182154+4*e)
    if p==0: continue
    cmds=[]; q=p
    while True:
        c=rom[q-D]
        if c not in size: cmds.append(('BAD',c)); break
        cmds.append((c,q))
        if c==0: break
        q+=size[c]
        if len(cmds)>200: break
    scripts[e]=cmds
if __name__=='__main__':
    use=collections.defaultdict(list)
    for e,cm in scripts.items():
        for c,q in cm:
            use[c].append(e)
    for c in sorted(use,key=str): print(c,len(use[c]),sorted(set(use[c]))[:60])
    print(len(scripts))
