# mem.bin（eschalon_book_3.exe を 0x400000 から並べたもの。Book III は SteamStub なし）の逆アセンブル補助
import capstone, struct, re, sys, os
M=open(os.path.join(os.path.dirname(__file__),'..','work','mem.bin'),'rb').read()
B=0x400000
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def u32(a): return struct.unpack_from('<I',M,a-B)[0]
def bstr(a):
    # BlitzMax BBString: clas, refs, len, chars
    n=u32(a+8); return M[a-B+12:a-B+12+2*n].decode('utf-16le','replace')
def dis(a,n=40):
    for i in md.disasm(M[a-B:a-B+n*8],a):
        n-=1
        if n<0: break
        yield i
def show(a,n=40):
    for i in dis(a,n):
        extra=''
        for m in re.findall(r'0x[0-9a-f]{6,}',i.op_str):
            v=int(m,16)
            if 0x58d000<=v<0x6e5000:
                try:
                    if u32(v)==STRCLS: extra+=' ; "%s"'%bstr(v)[:60]
                except: pass
        print('%08x: %-8s %s%s'%(i.address,i.mnemonic,i.op_str,extra))
def xrefs(v,lo=0x401000,hi=0x58d000):
    p=struct.pack('<I',v); r=[]; s=lo-B
    while True:
        j=M.find(p,s,hi-B)
        if j<0: break
        r.append(j+B); s=j+1
    return r
def findstr(t):
    e=t.encode('utf-16le'); r=[]; s=0
    while True:
        j=M.find(e,s)
        if j<0: break
        a=j+B-12
        if u32(a+8)==len(t): r.append(a)
        s=j+1
    return r
# string class = most common value at a-12 of known string
STRCLS=0x59ad60
if __name__=='__main__':
    cmd=sys.argv[1]
    if cmd=='s':
        for a in findstr(sys.argv[2]):
            print(hex(a),[hex(x) for x in xrefs(a)])
    elif cmd=='d': show(int(sys.argv[2],16),int(sys.argv[3]) if len(sys.argv)>3 else 40)
    elif cmd=='x': print([hex(x) for x in xrefs(int(sys.argv[2],16))])
