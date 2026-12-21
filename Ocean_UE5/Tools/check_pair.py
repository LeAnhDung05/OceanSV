"""Compare dimensions from two PNG headers. Return 1 on mismatch, 2 on input error."""
from pathlib import Path
import argparse
import struct
import zlib

def read_size(file):
    with Path(file).open("rb") as f:
        header=f.read(33)
    if len(header)!=33 or header[:16]!=b'\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR':
        raise ValueError(f"Không đọc được đầu PNG của {file}")
    if zlib.crc32(header[12:29])!=int.from_bytes(header[29:33],"big"):
        raise ValueError(f"IHDR sai CRC trong {file}")
    size=struct.unpack(">II",header[16:24])
    if not min(size):
        raise ValueError("Kích thước không hợp lệ")
    return size

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("before")
    ap.add_argument("after")
    args=ap.parse_args()
    try:
        a,b=read_size(args.before),read_size(args.after)
    except (ValueError,OSError) as exc:
        ap.error(str(exc))
    print(f"A = {a[0]} x {a[1]} | B = {b[0]} x {b[1]}")
    if a!=b:
        print("Khác kích thước. Hãy chụp lại cùng độ phân giải.")
        return 1
    print("Cùng kích thước. Cần kiểm tra thêm camera, thời tiết, AA và tỉ lệ dựng.")
    return 0

if __name__=="__main__":
    raise SystemExit(main())
