#!/usr/bin/env python3
"""Nhúng giao diện web của hw_bringup vào firmware.

  python3 tools/web/build_web.py           sinh products/hw_bringup/web_assets.cpp từ products/hw_bringup/web/index.html
  python3 tools/web/build_web.py --check   kiểm tra file đã sinh khớp với nguồn + dialect (ctest web_assets_check)
  python3 tools/web/build_web.py --html F  chỉ ghi trang đã chèn dialect ra F (mở thử bằng trình duyệt, ?ws=ws://ip:port/mavlink)

Trang được chèn bảng dialect MAVLink v1 (common_subset.xml + bringup.xml: tên, CRC_EXTRA, trường theo thứ tự trên dây),
nén gzip rồi ghi thành mảng C++. Chỉ cần Python 3 (thư viện chuẩn). Kiểm tra so sánh nội dung ĐÃ GIẢI NÉN nên không phụ
thuộc phiên bản zlib.
"""
import gzip
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'mavlink'))
from mavlink_dialect import bringup_defs  # noqa: E402

SRC = os.path.join(ROOT, 'products', 'hw_bringup', 'web', 'index.html')
OUT = os.path.join(ROOT, 'products', 'hw_bringup', 'web_assets.cpp')
MARK = '/*@MAVLINK_DIALECT@*/null'


def dialect_js():
    defs = bringup_defs()
    table = {}
    for key, d in sorted((k, v) for k, v in defs.items() if isinstance(k, int)):
        table[str(d.id)] = [d.name, d.crc_extra, [[f.name, f.base, f.array] for f in d.wire]]
    return json.dumps(table, separators=(',', ':'))


def page():
    with open(SRC, encoding='utf-8') as f:
        html = f.read()
    if html.count(MARK) != 1:
        sys.exit('%s: expected exactly one %s' % (SRC, MARK))
    return html.replace(MARK, dialect_js()).encode('utf-8')


def render_cpp(raw):
    gz = gzip.compress(raw, compresslevel=9, mtime=0)
    lines = []
    for i in range(0, len(gz), 20):
        lines.append('    ' + ', '.join('0x%02x' % b for b in gz[i:i + 20]) + ',')
    return '''// SINH TỰ ĐỘNG bởi tools/web/build_web.py từ products/hw_bringup/web/index.html – KHÔNG sửa tay.
// Trang (đã chèn dialect MAVLink) nén gzip: %d byte -> %d byte.
#include "web_assets.hpp"

namespace bringup_web {

namespace {
alignas(4) const std::uint8_t kIndexGz[] = {
%s
};
}  // namespace

const comm::WebAsset kAssets[] = {
    {"/", "text/html; charset=utf-8", kIndexGz, sizeof(kIndexGz), true},
    {"/index.html", "text/html; charset=utf-8", kIndexGz, sizeof(kIndexGz), true},
};
const std::size_t kAssetCount = sizeof(kAssets) / sizeof(kAssets[0]);

}  // namespace bringup_web
''' % (len(raw), len(gz), '\n'.join(lines))


def embedded_page(cpp):
    m = re.search(r'kIndexGz\[\] = \{(.*?)\};', cpp, re.S)
    if not m:
        return None
    data = bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})', m.group(1)))
    try:
        return gzip.decompress(data)
    except OSError:
        return None


def main(argv):
    raw = page()
    if '--html' in argv:
        path = argv[argv.index('--html') + 1]
        with open(path, 'wb') as f:
            f.write(raw)
        print('wrote %s (%d bytes)' % (path, len(raw)))
        return 0
    if '--check' in argv:
        try:
            with open(OUT, encoding='utf-8') as f:
                cur = embedded_page(f.read())
        except OSError:
            cur = None
        if cur != raw:
            print('%s is out of date: run python3 tools/web/build_web.py' % os.path.relpath(OUT, ROOT))
            return 1
        print('web assets up to date (%d bytes page)' % len(raw))
        return 0
    cpp = render_cpp(raw)
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write(cpp)
    print('wrote %s (%d bytes page)' % (os.path.relpath(OUT, ROOT), len(raw)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
