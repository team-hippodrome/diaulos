from romutil import load_rom
import struct,sys
rom=load_rom()
D=0x83D90770
lo,hi=0x2E0000,0x3F5000
words=struct.unpack('>%dI'%((hi-lo)//4),rom[lo:hi])
def scan(addr):
    hiw=(addr+0x8000)>>16; low=addr&0xFFFF
    out=[]
    for i,w in enumerate(words):
        op=w>>26; imm=w&0xFFFF
        if op in (32,33,35,36,37,40,41,43,0x31,0x39) and imm==low:  # lb lh lw lbu lhu sb sh sw lwc1 swc1
            rs=(w>>21)&31
            # find lui rs with hi within 40 instrs back
            for k in range(i-1,max(0,i-60),-1):
                v=words[k]
                if v>>26==15 and ((v>>16)&31)==rs:
                    if (v&0xFFFF)==hiw:
                        out.append((lo+i*4+D,{35:'lw',43:'sw',40:'sb',41:'sh',32:'lb',33:'lh',36:'lbu',37:'lhu'}.get(op,op)))
                    break
                # rs overwritten by something else?
                if ((v>>11)&31)==rs and v>>26==0: break
    return out
for a in sys.argv[1:]:
    a=int(a,16)
    print(hex(a), scan(a))
    o=a-D
    print('  initial word', hex(struct.unpack('>I',rom[o:o+4])[0]))
