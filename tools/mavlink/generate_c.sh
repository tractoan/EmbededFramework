#!/usr/bin/env bash
# Sinh mã C MAVLink v1 của dialect bring-up bằng mavgen (pymavlink) vào communication/mavlink/dialects/bringup/generated.
# Chạy lại mỗi khi sửa tools/mavlink/bringup.xml hoặc common_subset.xml, rồi commit thư mục generated/.
#   pip install pymavlink        (hoặc: MAVGEN=/đường/dẫn/mavgen.py tools/mavlink/generate_c.sh)
# ctest "mavlink_dialect_check" đối chiếu độ dài / CRC_EXTRA trong mã sinh với XML (không cần pymavlink).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$ROOT/communication/mavlink/dialects/bringup/generated"
MAVGEN="${MAVGEN:-mavgen.py}"
rm -rf "$OUT"
"$MAVGEN" --lang=C --wire-protocol=1.0 -o "$OUT" "$ROOT/tools/mavlink/bringup.xml"
echo "generated: $OUT"
