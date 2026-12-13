# 検索式フック用の下調べ（Steam 版 exe だけを使う）
#   python tools/sigtool.py refs        固定アドレスへの参照（call 先・即値）を code セクションから数える
import sys, struct, os
# ゲームのフォルダ\_jp\tools に置いて使う（Steam 版 1.05 の exe からパターンを作る）
EXE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'eschalon_book_1.exe')

def load(path):
    import pefile
    pe = pefile.PE(path, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    secs = {}
    for s in pe.sections:
        n = s.Name.rstrip(b'\0').decode(errors='replace')
        secs[n] = (base + s.VirtualAddress, s.get_data()[:s.Misc_VirtualSize] if s.SizeOfRawData else b'')
    return secs

def calls_to(code_va, code, target):
    out = []
    for i in range(len(code) - 5):
        if code[i] == 0xe8 and code_va + i + 5 + struct.unpack_from('<i', code, i + 1)[0] == target:
            out.append(code_va + i)
    return out

def imm_refs(code_va, code, value):
    pat = struct.pack('<I', value); out = []; i = code.find(pat)
    while i >= 0:
        out.append(code_va + i); i = code.find(pat, i + 1)
    return out

if __name__ == '__main__':
    secs = load(EXE)
    cva, code = secs['code']
    T = {'FROMSHORTS': 0x462ab7, 'INSTR': 0x462d00, 'SLICE': 0x462dc2, 'READSTREAM': 0x4721af, 'MID': 0x48f598, 'LINE': 0x4786fe,
         'DIALOG': 0x4c4982, 'DRAWTEXT': 0x4788d4, 'TEXTWIDTH': 0x4790e6, 'LOADFONT': 0x47906c, 'PAKCREATE': 0x48d2f4,
         'READLINE': 0x46e70d, 'WRITELINE': 0x46e7e4, 'READSTR': 0x46e868, 'WRITESTR': 0x46e8b0}
    D = {'STRCLS': 0x4f1cb0, 'BBEMPTY': 0x4f1c90, 'BBNULL': 0x4f1ed0}
    for k, v in T.items():
        c = calls_to(cva, code, v)
        print('%-10s %08x calls=%d %s' % (k, v, len(c), ' '.join('%x' % x for x in c[:6])))
    for k, v in D.items():
        r = imm_refs(cva, code, v)
        print('%-10s %08x imm=%d %s' % (k, v, len(r), ' '.join('%x' % x for x in r[:6])))
