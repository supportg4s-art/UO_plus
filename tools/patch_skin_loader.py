#!/usr/bin/env python3
"""UOPlus.dll: когда игрок открывает окно UO+ (или меню), подгружается UOPlus_skin.dll — лесной вид окон. Без исходников.

В местах, где создаются эти окна, стоит обращение к ячейке импорта CreateWindowExW (меню — TrackPopupMenu). Адрес ячейки
меняется на свою: в ней указатель на заглушку — LoadLibraryW(L"UOPlus_skin.dll"), GetProcAddress(…, №1)() и прежняя функция.
Нет файла скина — LoadLibraryW вернёт 0, и всё работает как раньше.
При запуске UO+ скин НЕ грузить: поток интерфейса и поток запуска взаимно ждут друг друга, и игра виснет (проверено 2026-12-22).

    python patch_skin_loader.py UOPlus.dll UOPlus_new.dll
"""
import struct, sys
import pefile

B = 0x6d380000   # ImageBase; адреса — из UOPlus.dll v70–v79
SITES = {        # RVA инструкции (FF 15 / A1 / 8B 2D …): длина кода до адреса
    'CreateWindowExW': [(0x6d3d733e - B, 1), (0x6d3d8377 - B, 2), (0x6d3d9456 - B, 2), (0x6d3e0249 - B, 2),
                        (0x6d418d78 - B, 2), (0x6d41fb50 - B, 2)],   # сетка и карта (создаются уже в игре)
    'CreateCompatibleDC': [(0x6d410a98 - B, 2), (0x6d4266d4 - B, 2)],   # первое рисование панели запасов и таймеров
    'TrackPopupMenu': [],   # заполняется поиском по коду
}


def align(x, a): return (x + a - 1) // a * a


def main(src, dst):
    pe = pefile.PE(src); base = pe.OPTIONAL_HEADER.ImageBase; img = pe.get_memory_mapped_image()
    assert base == B and all(s.Name.rstrip(b'\0') != b'.uoskin' for s in pe.sections), 'другая сборка или уже пропатчено'
    imp = {i.name.decode(): i.address - base for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports if i.name}
    rel = {e.rva for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type == 3}
    text = pe.sections[0]
    code = range(text.VirtualAddress, text.VirtualAddress + text.Misc_VirtualSize)
    fields = {n: [r + k for r, k in v] for n, v in SITES.items()}
    want = struct.pack('<I', base + imp['TrackPopupMenu'])
    fields['TrackPopupMenu'] = [r for r in rel if r in code and img[r:r + 4] == want and img[r - 2] in (0xff, 0x8b) or r in code and img[r:r + 4] == want and img[r - 1] == 0xa1]
    for n, v in fields.items():
        for r in v: assert r in rel and img[r:r + 4] == struct.pack('<I', base + imp[n]), (n, hex(r))
    sa, fa = pe.OPTIONAL_HEADER.SectionAlignment, pe.OPTIONAL_HEADER.FileAlignment
    last = pe.sections[-1]; sec = align(last.VirtualAddress + last.Misc_VirtualSize, sa); va = base + sec
    P = lambda x: struct.pack('<I', x)
    ll, gp = P(base + imp['LoadLibraryW']), P(base + imp['GetProcAddress'])
    body, fix, slot = bytearray(256), [], {}
    name_off = 208; nm = 'UOPlus_skin.dll'.encode('utf-16-le') + b'\0\0'; body[name_off:name_off + len(nm)] = nm
    for k, n in enumerate(fields):
        o = 16 + 64 * k; s = b''
        def ref(op, v):
            nonlocal s
            s += op; fix.append(o + len(s)); s += v
        ref(b'\x68', P(va + name_off)); ref(b'\xff\x15', ll)              # LoadLibraryW(имя)
        s += b'\x85\xc0\x74\x0f' + b'\x6a\x01\x50'; ref(b'\xff\x15', gp)  # нет файла — дальше; GetProcAddress(dll, №1)
        s += b'\x85\xc0\x74\x02\xff\xd0'; ref(b'\xff\x25', P(base + imp[n]))   # вызвать её; прежняя функция
        assert len(s) <= 64; body[o:o + len(s)] = s
        body[4 * k:4 * k + 4] = P(va + o); fix.append(4 * k); slot[n] = va + 4 * k
    d = pe.OPTIONAL_HEADER.DATA_DIRECTORY[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_BASERELOC']]
    old = img[d.VirtualAddress:d.VirtualAddress + d.Size]
    ents = [(3 << 12) | f for f in sorted(fix)]; ents += [0] * (len(ents) % 2)
    rl = old + struct.pack('<II', sec, 8 + 2 * len(ents)) + struct.pack('<%dH' % len(ents), *ents)
    roff = len(body); body += rl; vs = len(body); raw = bytes(body) + b'\0' * (-len(body) % fa)
    data = bytearray(open(src, 'rb').read()); rp = align(len(data), fa); data += b'\0' * (rp - len(data)) + raw
    so = last.get_file_offset() + 40
    assert so + 40 <= pe.OPTIONAL_HEADER.SizeOfHeaders and data[so:so + 40] == b'\0' * 40
    data[so:so + 40] = struct.pack('<8sIIIIIIHHI', b'.uoskin', vs, sec, len(raw), rp, 0, 0, 0, 0, 0x60000020)
    struct.pack_into('<H', data, pe.FILE_HEADER.get_file_offset() + 2, pe.FILE_HEADER.NumberOfSections + 1)
    oh = pe.OPTIONAL_HEADER.get_file_offset()
    struct.pack_into('<I', data, oh + 56, align(sec + vs, sa)); struct.pack_into('<I', data, oh + 64, 0)
    struct.pack_into('<II', data, oh + 96 + 40, sec + roff, len(rl))
    for n, v in fields.items():
        for r in v: struct.pack_into('<I', data, pe.get_offset_from_rva(r), slot[n])
    open(dst, 'wb').write(data)
    print(f'{dst}: секция .uoskin RVA {sec:#x}, мест: ' + ', '.join(f'{n} {len(v)}' for n, v in fields.items()))


if __name__ == '__main__': main(sys.argv[1], sys.argv[2])
