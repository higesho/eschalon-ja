# exe（メモリダンプ）の incbin 登録 (bbIncbinAdd 0x465a81) を解析して work/incbin に書き出す
import sys, os, struct, re
sys.path.insert(0, os.path.dirname(__file__)); import bx

PAT = re.compile(rb'\xb8(....)\x2d(....)\x50\x68(....)\x68(....)\xe8(....)', re.S)

def table():
    M = bx.M; out = []
    for m in PAT.finditer(M, 0x6c000, 0xe3000):
        a = bx.B + m.start() + 21
        if a + 5 + struct.unpack('<i', m.group(5))[0] != 0x465a81: continue
        end, st, st2, nm = [struct.unpack('<I', m.group(k))[0] for k in (1, 2, 3, 4)]
        out.append((a, bx.bstr(nm), st, end - st))
    return out

if __name__ == '__main__':
    for a, name, st, n in table():
        print(hex(a), name, hex(st), n)
        open(os.path.join(os.path.dirname(__file__), '..', 'work', 'incbin', os.path.basename(name)), 'wb').write(bx.M[st - bx.B:st - bx.B + n])
