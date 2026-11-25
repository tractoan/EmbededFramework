#!/usr/bin/env python3
"""MAVLink v1 tối giản, chỉ dùng thư viện chuẩn Python: nạp định nghĩa bản tin từ XML (v1: bỏ các trường sau
<extensions/>), tính CRC_EXTRA, đóng/mở khung. Dùng cho công cụ thử nghiệm (bringup_gcs.py) và để kiểm tra chéo
độ dài / CRC_EXTRA của mã C do mavgen sinh (communication/mavlink/dialects/bringup/generated) và bảng message của
giao thức (communication/mavlink/src/mavlink_v1.cpp) với XML:

    python3 tools/mavlink/mavlink_dialect.py --check
"""
import os
import re
import struct
import sys
import xml.etree.ElementTree as ET

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))

_TYPES = {  # kiểu -> (mã struct, kích thước)
    'char': ('s', 1), 'uint8_t': ('B', 1), 'int8_t': ('b', 1), 'uint16_t': ('H', 2), 'int16_t': ('h', 2),
    'uint32_t': ('I', 4), 'int32_t': ('i', 4), 'uint64_t': ('Q', 8), 'int64_t': ('q', 8),
    'float': ('f', 4), 'double': ('d', 8),
}


def x25(data, crc=0xFFFF):
    for b in data:
        t = (b ^ (crc & 0xFF)) & 0xFF
        t = (t ^ (t << 4)) & 0xFF
        crc = ((crc >> 8) ^ (t << 8) ^ (t << 3) ^ (t >> 4)) & 0xFFFF
    return crc


class Field:
    def __init__(self, name, typ, extension):
        self.name = name
        self.extension = extension
        m = re.match(r'(\w+?)(?:_mavlink_version)?(?:\[(\d+)\])?$', typ)
        self.base = m.group(1)
        self.array = int(m.group(2)) if m.group(2) else 0
        self.code, self.size = _TYPES[self.base]

    @property
    def wire_len(self):
        return self.size * max(self.array, 1)

    @property
    def fmt(self):
        if self.base == 'char':
            return '%ds' % max(self.array, 1)
        return ('%d' % self.array if self.array else '') + self.code


class MessageDef:
    def __init__(self, msgid, name, fields):
        self.id, self.name = msgid, name
        base = [f for f in fields if not f.extension]   # MAVLink v1: không có trường mở rộng
        self.wire = sorted(base, key=lambda f: f.size, reverse=True)   # sort ổn định = thứ tự trên dây
        crc = x25((name + ' ').encode())
        for f in sorted(base, key=lambda f: f.size, reverse=True):
            crc = x25((f.base + ' ').encode(), crc)
            crc = x25((f.name + ' ').encode(), crc)
            if f.array:
                crc = x25(bytes([f.array]), crc)
        self.crc_extra = (crc & 0xFF) ^ (crc >> 8)
        self.fmt = '<' + ''.join(f.fmt for f in self.wire)
        self.length = struct.calcsize(self.fmt)
        self.base_length = sum(f.wire_len for f in base)

    def pack(self, **values):
        args = []
        for f in self.wire:
            v = values.get(f.name, 0)
            if f.base == 'char':
                args.append(v.encode() if isinstance(v, str) else bytes(v))
            elif f.array:
                v = list(v) if v else []
                args.extend((v + [0] * f.array)[:f.array])
            else:
                args.append(v)
        return struct.pack(self.fmt, *args)

    def unpack(self, payload):
        payload = payload + bytes(self.length - len(payload)) if len(payload) < self.length else payload[:self.length]
        vals = list(struct.unpack(self.fmt, payload))
        out = {}
        for f in self.wire:
            if f.base == 'char':
                out[f.name] = vals.pop(0).split(b'\0', 1)[0].decode(errors='replace')
            elif f.array:
                out[f.name], vals = vals[:f.array], vals[f.array:]
            else:
                out[f.name] = vals.pop(0)
        return out


def load(*paths):
    defs = {}
    for path in paths:
        for msg in ET.parse(path).getroot().iter('message'):
            fields, ext = [], False
            for el in msg:
                if el.tag == 'extensions':
                    ext = True
                elif el.tag == 'field':
                    fields.append(Field(el.get('name'), el.get('type'), ext))
            d = MessageDef(int(msg.get('id')), msg.get('name'), fields)
            defs[d.id] = defs[d.name] = d
    return defs


def bringup_defs():
    return load(os.path.join(HERE, 'common_subset.xml'), os.path.join(HERE, 'bringup.xml'))


class Codec:
    def __init__(self, defs, sysid=255, compid=190):
        self.defs, self.sysid, self.compid, self.seq = defs, sysid, compid, 0
        self.buf = bytearray()
        self.crc_errors = 0

    def encode(self, name, **values):
        d = self.defs[name]
        payload = d.pack(**values)   # v1: độ dài cố định
        hdr = struct.pack('<BBBBBB', 0xFE, len(payload), self.seq, self.sysid, self.compid, d.id)
        self.seq = (self.seq + 1) & 0xFF
        crc = x25(bytes([d.crc_extra]), x25(hdr[1:] + payload))
        return hdr + payload + struct.pack('<H', crc)

    def feed(self, data):
        """Trả danh sách (tên, dict trường, sysid, compid) của các bản tin hợp lệ."""
        self.buf += data
        out = []
        while True:
            i = self.buf.find(b'\xfe')
            if i < 0:
                self.buf.clear()
                return out
            del self.buf[:i]
            if len(self.buf) < 8:
                return out
            plen = self.buf[1]
            total = 6 + plen + 2
            if len(self.buf) < total:
                return out
            d = self.defs.get(self.buf[5])
            frame = bytes(self.buf[:total])
            if d is not None and d.length == plen:
                crc = x25(bytes([d.crc_extra]), x25(frame[1:6 + plen]))
                if struct.unpack_from('<H', frame, 6 + plen)[0] == crc:
                    out.append((d.name, d.unpack(frame[6:6 + plen]), frame[3], frame[4]))
                    del self.buf[:total]
                    continue
                self.crc_errors += 1
            del self.buf[:1]


def check():
    """So độ dài / CRC_EXTRA: XML <-> mã C mavgen đã commit <-> bảng message tự viết của giao thức v1."""
    defs = bringup_defs()
    errors, n = 0, 0

    def compare(name, length, crc, where):
        nonlocal errors, n
        n += 1
        d = defs.get(name)
        if d is None:
            print('%s: %s not in XML' % (where, name))
            errors += 1
        elif d.crc_extra != crc or d.length != length:
            print('%s: %s crc_extra=%d len=%d, XML crc_extra=%d len=%d' % (where, name, crc, length, d.crc_extra, d.length))
            errors += 1

    gen = os.path.join(ROOT, 'communication/mavlink/dialects/bringup/generated')
    seen = set()
    for sub in ('common_subset', 'bringup'):
        folder = os.path.join(gen, sub)
        for fn in sorted(os.listdir(folder)):
            if not fn.startswith('mavlink_msg_'):
                continue
            text = open(os.path.join(folder, fn), encoding='utf-8').read()
            m = re.search(r'#define MAVLINK_MSG_ID_([A-Z0-9_]+) (\d+)\n', text)
            name = m.group(1)
            length = int(re.search(r'#define MAVLINK_MSG_ID_%s_LEN (\d+)' % name, text).group(1))
            crc = int(re.search(r'#define MAVLINK_MSG_ID_%s_CRC (\d+)' % name, text).group(1))
            compare(name, length, crc, 'generated/' + sub)
            seen.add(name)
    missing = sorted(k for k in defs if isinstance(k, str) and k not in seen)
    if missing:
        print('not generated (run tools/mavlink/generate_c.sh): ' + ', '.join(missing))
        errors += len(missing)

    proto = open(os.path.join(ROOT, 'communication/mavlink/src/mavlink_v1.cpp'), encoding='utf-8').read()
    for camel, length, crc in re.findall(r'\{msgid::k(\w+), (\d+), (\d+)\}', proto):
        name = re.sub(r'(?<!^)(?=[A-Z])', '_', camel).upper()   # ParamRequestRead -> PARAM_REQUEST_READ
        compare(name, int(length), int(crc), 'mavlink_v1.cpp')
    print('checked %d message definitions, %d mismatch(es)' % (n, errors))
    return 1 if errors or n == 0 else 0


if __name__ == '__main__':
    if '--check' in sys.argv:
        sys.exit(check())
    for k, d in sorted((k, v) for k, v in bringup_defs().items() if isinstance(k, int)):
        print('%6d %-24s crc_extra=%3d len=%3d' % (d.id, d.name, d.crc_extra, d.length))
