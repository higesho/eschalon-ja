import zlib,struct,sys,os
def read(path):
    d=open(path,'rb').read()
    n,csz,usz=struct.unpack_from('<III',d,8)
    idx=zlib.decompress(d[20:20+csz])
    base=20+csz
    out=[]
    for i in range(n):
        e=idx[i*272:(i+1)*272]
        c,off,u,fl=struct.unpack_from('<IIII',e)
        name=e[16:].split(b'\0')[0].decode()
        raw=d[base+off:base+off+c]
        out.append((name,fl,raw,u))
    return out
if __name__=='__main__':
    ents=read(sys.argv[1])
    od=sys.argv[2]
    for name,fl,raw,u in ents:
        data=zlib.decompress(raw) if fl==2 else raw
        assert len(data)==u,(name,fl)
        open(os.path.join(od,name),'wb').write(data)
        print(name,fl,len(raw),u)
