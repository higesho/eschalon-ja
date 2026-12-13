# 検索式フック用の下調べ（Steam 版 exe 1.021 だけを使う）
#   python tools/sigtool.py        固定アドレスへの参照（call 先・即値）を code セクションから数える
import sys, struct, os
EXE = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', 'eschalon_book_3.exe'))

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
    T = {'FROMSHORTS': 0x4c4ba0, 'CONTAINS': 0x4c4090, 'SLICE': 0x4c5130, 'REPLACE': 0x561d5b, 'READSTREAM': 0x585f6f,
         'READSTREAM2': 0x58c18f, 'LOADTEXT': 0x587a15, 'LINE': 0x57587a, 'DIALOG': 0x531f8d, 'DRAWTEXT': 0x575a4a,
         'TEXTWIDTH': 0x57659f, 'LOADFONT': 0x576525, 'READLINE': 0x58b7c9, 'WRITELINE': 0x58b895, 'READSTR': 0x58b919,
         'WRITESTR': 0x58b961}
    D = {'STRCLS': 0x59ad60, 'BBEMPTY': 0x59ad40, 'BBNULL': 0x59cc80}
    for k, v in T.items():
        c = calls_to(cva, code, v)
        print('%-11s %08x calls=%d %s' % (k, v, len(c), ' '.join('%x' % x for x in c[:6])))
    for k, v in D.items():
        r = imm_refs(cva, code, v)
        print('%-11s %08x imm=%d %s' % (k, v, len(r), ' '.join('%x' % x for x in r[:6])))
