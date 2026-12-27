#!/usr/bin/env python3
"""Makes the class path for hmi/build.sh from the firmware: MIBHMI.jar with the names and signatures of the classes of the radio, without any code.

Usage:  python tools/hmi-classpath.py <apps.tmp>/bin/vwjxe.ifs <new MIBHMI.jar>

vwjxe.ifs is a QNX image file system, packed in blocks with LZO1X. It holds the HMI of the radio as one J9 ROM image (JXE). This reads the class
headers in it and writes empty class files, which is all that javac needs. The jar comes from the firmware of the radio: keep it, do not pass it on.
Only checked with P0879D (vwjxe.ifs of STD2Nav_EU_VW). Needs only Python 3."""
import array, os, re, struct, sys, zipfile


def lzo1x(src, at, end):
    """One LZO1X block, written after the description of the stream format in the documentation of the Linux kernel."""
    out = bytearray()

    def more(n, bits):          # a length that does not fit into its field goes on in the next bytes
        nonlocal at
        if n:
            return n
        n = bits
        while src[at] == 0:
            n += 255
            at += 1
        n += src[at]
        at += 1
        return n

    state = 0                   # number of bytes copied unchanged after the last match, 4 = a long run
    if src[at] > 17:
        n = src[at] - 17
        at += 1
        out += src[at:at + n]
        at += n
        state = min(n, 4)
    while True:
        t = src[at]
        at += 1
        if t < 16:
            if state == 0:
                n = more(t, 15) + 3
                out += src[at:at + n]
                at += n
                state = 4
                continue
            low = t & 3
            distance = (src[at] << 2) + (t >> 2) + 1
            n = 2
            if state == 4:
                distance += 2048
                n = 3
            at += 1
        elif t >= 64:
            low = t & 3
            distance = (src[at] << 3) + ((t >> 2) & 7) + 1
            n = (t >> 5) + 1
            at += 1
        else:
            if t >= 32:
                n = more(t & 31, 31) + 2
                base = 1
            else:
                n = more(t & 7, 7) + 2
                base = 16384 + ((t & 8) << 11)
            word = src[at] | src[at + 1] << 8
            at += 2
            low = word & 3
            distance = (word >> 2) + base
            if t < 32 and distance == 16384:
                if at != end:
                    raise ValueError('block ends early')
                return out
        start = len(out) - distance
        if start < 0:
            raise ValueError('damaged block')
        if distance >= n:
            out += out[start:start + n]
        else:
            out += (out[start:] * (n // distance + 1))[:n]
        out += src[at:at + low]
        at += low
        state = low


def unpack(data):
    if data[:4] != b'\xeb\x7e\xff\x00':
        raise SystemExit('not a QNX image')
    at = struct.unpack_from('<I', data, 0x20)[0]        # size of the start part, it is not packed
    size = struct.unpack_from('<I', data, 0x2C)[0]      # size of the image, not packed
    out = bytearray(data[:at])
    while at + 2 <= len(data):
        n = struct.unpack_from('>H', data, at)[0]
        at += 2
        if n == 0:
            break
        out += lzo1x(data, at, at + n)
        at += n
    if len(out) < size:
        raise SystemExit('image is %d bytes long, %d expected' % (len(out), size))
    return bytes(out)


class Rom:
    def __init__(self, data):
        self.d = data

    def u(self, o):
        return struct.unpack_from('<I', self.d, o)[0]

    def ref(self, o):           # pointers are relative to their own place
        return o + struct.unpack_from('<i', self.d, o)[0] if self.u(o) else None

    def text(self, o):
        n = struct.unpack_from('<H', self.d, o)[0]
        return self.d[o + 2:o + 2 + n].decode('utf-8', 'replace')

    def parse(self, c):
        u, ref, text = self.u, self.ref, self.text
        k = dict(size=u(c), name=text(ref(c + 8)), sup=text(ref(c + 12)) if ref(c + 12) else None, mod=u(c + 16), methods=[], fields=[])
        p = ref(c + 24)
        k['interfaces'] = [text(ref(p + 4 * j)) for j in range(u(c + 20))]
        p = ref(c + 32)
        for _ in range(u(c + 28)):
            name, sig, m = text(ref(p)), text(ref(p + 4)), u(p + 8)
            p += 20 + 4 * (struct.unpack_from('<H', self.d, p + 14)[0] | self.d[p + 16] << 16)
            throws = []
            if m & 0x20000:
                caught, thrown = struct.unpack_from('<HH', self.d, p)
                q = p + 4 + 16 * caught
                throws = [text(ref(q + 4 * x)) for x in range(thrown)]
                p = q + 4 * thrown
            if m & 0x2000000:
                p += 4
            k['methods'].append((name, sig, m, throws))
        p = ref(c + 40)
        for _ in range(u(c + 36)):
            m = u(p + 8)
            k['fields'].append((text(ref(p)), text(ref(p + 4)), m))
            p += 12
            if m & 0x400000:
                p += 8 if m & 0x40000 else 4
            if m & 0x40000000:
                p += 4
        return k

    def good(self, c):
        try:
            if c < 0 or self.u(c) & 3 or not 0x40 < self.u(c) < 0x400000:
                return None
            k = self.parse(c)
        except (struct.error, IndexError, TypeError):
            return None
        fine = re.fullmatch(r'[\w/$\-]+', k['name']) and all(re.fullmatch(r'<?[\w$]+>?', m[0]) and m[1][:1] == '(' for m in k['methods'])
        return k if fine else None

    def classes(self):
        """The classes lie one behind the other. Every reference to the name java/lang/Object may be the super class of one: start there and go on."""
        name = b'java/lang/Object'
        p = self.d.find(struct.pack('<H', len(name)) + name)
        words = array.array('I', self.d[:len(self.d) // 4 * 4])
        if sys.byteorder == 'big':
            words.byteswap()
        out, seen = {}, set()
        for i, w in enumerate(words):
            if (i * 4 + w) & 0xFFFFFFFF != p:
                continue
            c = i * 4 - 12
            while c not in seen:
                k = self.good(c)
                if not k:
                    break
                seen.add(c)
                out.setdefault(k['name'], k)
                c += k['size']
        return out


def class_file(k, classes):
    pool, index = [], {}

    def add(b):
        if b not in index:
            pool.append(b)
            index[b] = len(pool)
        return index[b]

    def utf(t):
        b = t.encode()
        return add(b'\1' + struct.pack('>H', len(b)) + b)

    def cls(t):
        return add(b'\7' + struct.pack('>H', utf(t)))

    own = k['name']
    body = struct.pack('>HHH', k['mod'] & 0x0611 | 0x20, cls(own), cls(k['sup']) if k['sup'] else 0)
    body += struct.pack('>H', len(k['interfaces'])) + b''.join(struct.pack('>H', cls(x)) for x in k['interfaces'])
    body += struct.pack('>H', len(k['fields'])) + b''.join(struct.pack('>HHHH', m & 0xDF, utf(n), utf(g), 0) for n, g, m in k['fields'])
    methods = [m for m in k['methods'] if m[0] != '<clinit>']
    body += struct.pack('>H', len(methods))
    for n, g, m, throws in methods:
        body += struct.pack('>HHHH', m & 0xD3F, utf(n), utf(g), 1 if throws else 0)
        if throws:
            body += struct.pack('>HIH', utf('Exceptions'), 2 + 2 * len(throws), len(throws)) + b''.join(struct.pack('>H', cls(x)) for x in throws)
    pairs = [(own, x) for x in classes['inner'].get(own, [])]
    outer, _, last = own.rpartition('$')
    if outer in classes['all'] and not last.isdigit():
        pairs.append((outer, own))
    if pairs:
        table = b''.join(struct.pack('>HHHH', cls(x), cls(o), utf(x[len(o) + 1:]), classes['all'][x]['mod'] & 0x611 | 9) for o, x in pairs)
        body += struct.pack('>HHIH', 1, utf('InnerClasses'), 2 + len(table), len(pairs)) + table
    else:
        body += struct.pack('>H', 0)
    return b'\xca\xfe\xba\xbe' + struct.pack('>HHH', 0, 46, len(pool) + 1) + b''.join(pool) + body


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    if os.path.exists(sys.argv[2]):
        raise SystemExit('exists already: ' + sys.argv[2])
    with open(sys.argv[1], 'rb') as f:
        found = Rom(unpack(f.read())).classes()
    if not any(n.startswith('de/vw/mib/') for n in found):
        raise SystemExit('no classes found: another firmware?')
    inner = {}
    for name in found:
        outer, _, last = name.rpartition('$')
        if outer and not last.isdigit():
            inner.setdefault(outer, []).append(name)
    with zipfile.ZipFile(sys.argv[2], 'w', zipfile.ZIP_DEFLATED) as z:
        for name, k in found.items():
            z.writestr(name + '.class', class_file(k, {'all': found, 'inner': inner}))
    print('%s: %d classes' % (sys.argv[2], len(found)))


if __name__ == '__main__':
    main()
