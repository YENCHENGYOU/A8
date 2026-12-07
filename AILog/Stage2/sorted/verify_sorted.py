# read-only check that a table file is in nondecreasing order of one INT or STRING attribute,
# across all pages.  usage: verify_sorted.py file.bin attIndex int|string numPages
import struct, sys
path, att, typ, npages = sys.argv[1], int(sys.argv[2]), sys.argv[3], int(sys.argv[4])
PS = 131072
prev = None; n = 0; bad = 0; pagesWithRecs = 0; distinct = 0
with open(path, 'rb') as f:
    for p in range(npages):
        page = f.read(PS)
        if len(page) < PS: print('short page', p); break
        ptype, used = struct.unpack_from('<QQ', page, 0)
        assert ptype == 0, ('page type', p, ptype)
        off = 16; had = False
        while off < used:
            rsz = struct.unpack_from('<h', page, off)[0]
            a = off + 2
            for _ in range(att):
                a += struct.unpack_from('<h', page, a)[0]
            alen = struct.unpack_from('<h', page, a)[0]
            v = struct.unpack_from('<i', page, a + 2)[0] if typ == 'int' else page[a+2:a+alen-1].decode()
            if prev is not None and v < prev:
                bad += 1
                if bad <= 3: print('ORDER VIOLATION page', p, 'offset', off, prev, '>', v)
            if prev is None or v != prev: distinct += 1
            prev = v; n += 1; had = True
            off += rsz
        pagesWithRecs += had
    rest = f.read()
print('records', n, 'violations', bad, 'distinct keys', distinct, 'pages', npages, 'pages with records', pagesWithRecs, 'trailing bytes', len(rest))
