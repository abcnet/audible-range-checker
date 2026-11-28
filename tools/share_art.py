"""Artwork for the share image, used by both versions: a QR code of the web address and one cartoon face per
hearing-age band. tools/gen_strings.py writes it to src/share_gen.h, web/build_web.py into the web page.

QR code: a minimal encoder (byte mode, error correction level M, versions 1-6) written from the QR specification
(ISO/IEC 18004), so no third-party code is needed. Usage: python tools/share_art.py  (prints the QR code)
"""

URL = "https://abcnet.github.io/audible-range-checker/"

# ---------------------------------------------------------------- QR code
# Error correction level M, versions 1-6: (EC codewords per block, number of blocks)
_EC_M = {1: (10, 1), 2: (16, 1), 3: (26, 1), 4: (18, 2), 5: (24, 2), 6: (16, 4)}


def _raw_modules(ver):
    n = (16 * ver + 128) * ver + 64
    if ver >= 2:
        a = ver // 7 + 2
        n -= (25 * a - 10) * a - 55
    return n


def _gf_mul(x, y):
    z = 0
    for i in reversed(range(8)):
        z = (z << 1) ^ ((z >> 7) * 0x11D)
        z ^= ((y >> i) & 1) * x
    return z


def _rs_divisor(degree):
    res = [0] * (degree - 1) + [1]
    root = 1
    for _ in range(degree):
        for j in range(degree):
            res[j] = _gf_mul(res[j], root)
            if j + 1 < degree:
                res[j] ^= res[j + 1]
        root = _gf_mul(root, 2)
    return res


def _rs_remainder(data, div):
    res = [0] * len(div)
    for b in data:
        f = b ^ res.pop(0)
        res.append(0)
        for i, c in enumerate(div):
            res[i] ^= _gf_mul(c, f)
    return res


def _codewords(text):
    data = text.encode("utf-8")
    for ver in range(1, 7):
        ecl, nblk = _EC_M[ver]
        raw = _raw_modules(ver) // 8
        cap = raw - ecl * nblk
        if 4 + 8 + 8 * len(data) <= cap * 8:
            break
    else:
        raise ValueError("text too long")
    bits = [0, 1, 0, 0] + [(len(data) >> i) & 1 for i in reversed(range(8))]
    for b in data:
        bits += [(b >> i) & 1 for i in reversed(range(8))]
    bits += [0] * min(4, cap * 8 - len(bits))
    bits += [0] * (-len(bits) % 8)
    words = [int("".join(map(str, bits[i:i + 8])), 2) for i in range(0, len(bits), 8)]
    pad = 0xEC
    while len(words) < cap:
        words.append(pad)
        pad ^= 0xEC ^ 0x11
    # split into blocks, add error correction, interleave
    nshort = nblk - raw % nblk
    shortlen = raw // nblk
    div = _rs_divisor(ecl)
    blocks, k = [], 0
    for i in range(nblk):
        n = shortlen - ecl + (0 if i < nshort else 1)
        dat = words[k:k + n]
        k += n
        ec = _rs_remainder(dat, div)
        if i < nshort:
            dat = dat + [0]
        blocks.append(dat + ec)
    out = []
    for i in range(len(blocks[0])):
        for j, blk in enumerate(blocks):
            if i != shortlen - ecl or j >= nshort:
                out.append(blk[i])
    return ver, out


def _mask_bit(m, x, y):
    return [(x + y) % 2 == 0, y % 2 == 0, x % 3 == 0, (x + y) % 3 == 0, (x // 3 + y // 2) % 2 == 0,
            x * y % 2 + x * y % 3 == 0, (x * y % 2 + x * y % 3) % 2 == 0, ((x + y) % 2 + x * y % 3) % 2 == 0][m]


def _penalty(g):
    n, p = len(g), 0
    lines = [row for row in g] + [[g[y][x] for y in range(n)] for x in range(n)]
    for ln in lines:                                   # rule 1: runs of 5 or more
        run = 1
        for i in range(1, n + 1):
            if i < n and ln[i] == ln[i - 1]:
                run += 1
            else:
                if run >= 5:
                    p += run - 2
                run = 1
        s = "".join("1" if v else "0" for v in ln)     # rule 3: finder-like patterns
        p += 40 * (s.count("10111010000") + s.count("00001011101"))
    for y in range(n - 1):                             # rule 2: 2x2 blocks
        for x in range(n - 1):
            if g[y][x] == g[y][x + 1] == g[y + 1][x] == g[y + 1][x + 1]:
                p += 3
    dark = sum(map(sum, g))                            # rule 4: balance
    p += 10 * (abs(dark * 20 - n * n * 10) // (n * n))
    return p


def qr_matrix(text=URL):
    """Rows of 0/1 (1 = dark), without the quiet zone."""
    ver, words = _codewords(text)
    n = ver * 4 + 17
    g = [[0] * n for _ in range(n)]
    fn = [[False] * n for _ in range(n)]

    def put(x, y, v):
        g[y][x] = 1 if v else 0
        fn[y][x] = True

    for i in range(n):                                 # timing patterns
        put(6, i, i % 2 == 0)
        put(i, 6, i % 2 == 0)
    for cx, cy in ((3, 3), (n - 4, 3), (3, n - 4)):    # finder patterns + separators
        for dy in range(-4, 5):
            for dx in range(-4, 5):
                x, y = cx + dx, cy + dy
                if 0 <= x < n and 0 <= y < n:
                    put(x, y, max(abs(dx), abs(dy)) not in (2, 4))
    if ver >= 2:                                       # alignment pattern (one for versions 2-6)
        a = n - 7
        for dy in range(-2, 3):
            for dx in range(-2, 3):
                put(a + dx, a + dy, max(abs(dx), abs(dy)) != 1)
    for i in range(9):                                 # reserve format areas
        for x, y in ((8, i), (i, 8)):
            fn[y][x] = True
    for i in range(8):
        fn[8][n - 1 - i] = True
        fn[n - 1 - i][8] = True
    put(8, n - 8, True)                                # dark module

    i = 0                                              # data, in the zigzag order
    bits = [(w >> (7 - b)) & 1 for w in words for b in range(8)]
    right = n - 1
    while right >= 1:
        if right == 6:
            right = 5
        for vert in range(n):
            for j in range(2):
                x = right - j
                y = n - 1 - vert if ((right + 1) & 2) == 0 else vert
                if not fn[y][x] and i < len(bits):
                    g[y][x] = bits[i]
                    i += 1
        right -= 2

    def with_mask(m):
        h = [row[:] for row in g]
        for y in range(n):
            for x in range(n):
                if not fn[y][x] and _mask_bit(m, x, y):
                    h[y][x] ^= 1
        data = (0 << 3) | m                            # level M = 00
        rem = data
        for _ in range(10):
            rem = (rem << 1) ^ ((rem >> 9) * 0x537)
        f = ((data << 10) | rem) ^ 0x5412
        b = [(f >> k) & 1 for k in range(15)]
        for k in range(6):
            h[k][8] = b[k]
        h[7][8], h[8][8], h[8][7] = b[6], b[7], b[8]
        for k in range(9, 15):
            h[8][14 - k] = b[k]
        for k in range(8):
            h[8][n - 1 - k] = b[k]
        for k in range(8, 15):
            h[n - 15 + k][8] = b[k]
        return h

    return min((with_mask(m) for m in range(8)), key=_penalty)


# ---------------------------------------------------------------- faces
# One cartoon face per hearing-age band, index 0 = 70 and over ... 6 = under 20, drawn in a 200 x 200 box.
# Shapes: ("c", cx, cy, r, fill, stroke, width), ("e", cx, cy, rx, ry, fill), ("p", svg_path, fill, stroke, width)
# Colours are 0xAARRGGBB (alpha 0 = none). Paths use only absolute M, L, Q and Z.
SKIN, INK = 0xFFF6D2B0, 0xFF5F3B24
_BANDS = [  # background, hair, hair style, glasses, moustache, wrinkles
    (0xFFF1EFE8, 0xFFE4E2DA, "bald", True, True, True),
    (0xFFFBEAF0, 0xFFB4B2A9, "bald", False, True, False),
    (0xFFFAECE7, 0xFF5F5E5A, "bald", True, False, False),
    (0xFFFAEEDA, 0xFF3B2A20, "neat", True, False, False),
    (0xFFEEEDFE, 0xFF4A3426, "neat", False, False, False),
    (0xFFE6F1FB, 0xFF2C2C2A, "young", False, False, False),
    (0xFFE1F5EE, 0xFF3B2A20, "kid", False, False, False),
]


def _face(bg, hair, style, glasses, mus, wr):
    s = [("c", 100, 100, 96, bg, 0, 0), ("c", 42, 116, 12, SKIN, 0, 0), ("c", 158, 116, 12, SKIN, 0, 0),
         ("c", 100, 112, 60, SKIN, 0, 0)]
    if style == "kid":
        s += [("p", "M40 108 Q38 44 100 42 Q162 44 160 108 Q150 74 118 70 Q112 82 96 78 Q70 72 40 108 Z", hair, 0, 0),
              ("p", "M98 44 Q104 24 118 30", 0, hair, 6)]
    elif style == "young":
        s += [("p", "M40 110 Q36 40 104 40 Q166 44 160 110 Q154 80 140 70 Q100 92 58 74 Q46 88 40 110 Z", hair, 0, 0)]
    elif style == "neat":
        s += [("p", "M41 104 Q42 46 100 44 Q158 46 159 104 Q156 74 138 66 L84 66 Q60 70 41 104 Z", hair, 0, 0),
              ("p", "M84 66 Q90 56 100 46", 0, 0x22000000, 2)]
    else:
        edge = 0xFFB4B2A9 if hair == 0xFFE4E2DA else 0
        s += [("p", "M40 112 Q38 80 52 66 Q50 92 56 104 Z M160 112 Q162 80 148 66 Q150 92 144 104 Z", hair, edge, 1)]
    if wr:
        s += [("p", "M64 84 Q72 80 80 84 M120 84 Q128 80 136 84 M86 70 Q100 66 114 70", 0, 0xFFC99A78, 2),
              ("p", "M72 106 Q80 100 88 106 M112 106 Q120 100 128 106", 0, INK, 3.5)]
    elif style == "kid":
        s += [("c", 80, 106, 8, INK, 0, 0), ("c", 120, 106, 8, INK, 0, 0),
              ("c", 83, 103, 2.5, 0xFFFFFFFF, 0, 0), ("c", 123, 103, 2.5, 0xFFFFFFFF, 0, 0)]
    else:
        s += [("c", 80, 106, 5.5, INK, 0, 0), ("c", 120, 106, 5.5, INK, 0, 0)]
    if glasses:
        s += [("c", 80, 106, 14, 0, 0xFF444441, 3), ("c", 120, 106, 14, 0, 0xFF444441, 3),
              ("p", "M94 106 L106 106", 0, 0xFF444441, 3)]
    if style in ("kid", "young"):
        s += [("e", 66, 124, 9, 5, 0xFFF4C0D1), ("e", 134, 124, 9, 5, 0xFFF4C0D1)]
    if mus:
        s += [("p", "M80 130 Q90 122 100 128 Q110 122 120 130 Q110 134 100 131 Q90 134 80 130 Z",
               0xFFD3D1C7 if hair == 0xFFE4E2DA else hair, 0, 0)]
    if style == "kid":
        s += [("p", "M80 134 Q100 160 120 134 Z", 0xFF993C1D, 0, 0)]
    else:
        s += [("p", "M82 138 Q100 152 118 138", 0, INK, 3.5)]
    s += [("p", "M168 70 Q178 80 168 90 M178 62 Q196 80 178 98", 0, 0xFF1D9E75, 4)]  # sound waves
    return s


FACES = [_face(*b) for b in _BANDS]

if __name__ == "__main__":
    for row in qr_matrix():
        print("".join("##" if v else "  " for v in row))
