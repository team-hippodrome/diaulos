from romutil import load_rom
import struct,sys,collections
r=load_rom()
def off(v): return v-0x80000400+0x1000
def b(v): return r[off(v)]
def w(v): return struct.unpack('>I',r[off(v):off(v)+4])[0]
args={0xD8:1,0xD9:1,0xDA:2,0xDB:1,0xDC:1,0xDD:1,0xDE:1,0xE1:2,0xE2:1,0xE3:1,0xE4:1,0xE5:1,0xE6:2,0xE7:1,0xE8:1,0xE9:1,0xEF:1,0xF0:1,0xFA:1,0xFD:2}
def parse(ptr,ch):
    cmds=collections.Counter()
    p=ptr;n=0
    while n<5000:
        n+=1
        c=b(p);p+=1
        if c==0xFF: cmds['FF']+=1;break
        if c>=0xD0:
            cmds[c]+=1
            a=args.get(c,0)
            if c==0xD8 and ch&3!=3:a=2
            p+=a
        else:
            p+= 2 if ch&3==3 else 3
    return cmds
tot=collections.defaultdict(set)
nrec=int(sys.argv[1]) if len(sys.argv)>1 else 300
for i in range(nrec):
    base=0x80092620+6*i
    seq=b(base); 
    hdr=w(0x80094454+4*seq)
    if not (0x80000000<hdr<0x80200000): print('bad',i,seq);break
    cnt=((b(hdr)>>6)&3)+1
    for k in range(cnt):
        e=hdr+8*k
        ch=b(e)&7
        try:
            for c,_ in parse(w(e+4),ch).items(): tot[c].add(i)
        except IndexError:
            print('ERR rec',i,'seq',seq,hex(e)); raise SystemExit
for c in sorted(tot,key=str): print(c if isinstance(c,str) else hex(c),len(tot[c]),[x+1 for x in sorted(tot[c])])
