from romutil import load_rom
import struct
r=load_rom()
def off(v): return v-0x80000400+0x1000
def table(v):
    o=off(v); n,u,ra=struct.unpack('>hhI',r[o:o+8])
    ents=[]
    for i in range(n):
        e=r[o+16+16*i:o+32+16*i]
        ra_,sz,med,cp,s1,s2,s3=struct.unpack('>IIbbHHH',e[:16])
        ents.append((ra_,sz,med,cp,s1,s2,s3))
    return n,u,ra,ents
if __name__=='__main__':
    n,u,ra,fonts=table(0x80085D60); print('fonts',n)
    for i,e in enumerate(fonts): print(i,e, 'bank1=%d bank2=%d'%(e[4]>>8,e[4]&0xff))
    n,u,ra,banks=table(0x80086330); print('banks',n,u)
    for i,e in enumerate(banks): print(i,e)
