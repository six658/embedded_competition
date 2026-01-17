#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Recv NV21 stream sent by Hi3561 and save as RGB png.
依赖: pip install numpy opencv-python
"""

import os, socket, struct, time, pathlib
import numpy as np
import cv2

PORT      = 6000
SAVE_DIR  = pathlib.Path(r"D:\AI-3516\safety")
HEADER_SZ = 12           # 'Y420' + uint32 w + uint32 h (network order)

SAVE_DIR.mkdir(exist_ok=True)

def recv_exact(sock, size: int) -> bytes:
    buf = b''
    while len(buf) < size:
        chunk = sock.recv(size - len(buf))
        if not chunk:
            raise ConnectionError("socket closed prematurely")
        buf += chunk
    return buf

def save_nv21_to_png(buf: bytes, w: int, h: int):
    ts  = time.strftime("%Y%m%d_%H%M%S")
    png = SAVE_DIR / f"{ts}.png"

    # 将 bytes→numpy→BGR→RGB
    yuv = np.frombuffer(buf, dtype=np.uint8)
    yuv = yuv.reshape((h * 3 // 2, w))           # NV21: Y plane + VU plane
    bgr = cv2.cvtColor(yuv, cv2.COLOR_YUV2BGR_NV21)
    rgb = cv2.cvtColor(bgr, cv2.COLOR_BGR2RGB)

    cv2.imwrite(str(png), cv2.cvtColor(rgb, cv2.COLOR_RGB2BGR))
    print(f"[+] saved {png}  ({w}×{h})")

def main():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("", PORT))
    s.listen(5)
    print(f"[i] listening on 0.0.0.0:{PORT}")

    while True:
        conn, addr = s.accept()
        print(f"[>] connected from {addr}")
        try:
            header = recv_exact(conn, HEADER_SZ)
            if header[:4] != b"Y420":
                print("[!] invalid header, drop")
                conn.close(); continue

            w, h = struct.unpack("!II", header[4:])
            nbytes = w * h * 3 // 2
            payload = recv_exact(conn, nbytes)
            save_nv21_to_png(payload, w, h)
        except Exception as e:
            print(f"[!] error: {e}")
        finally:
            conn.close()

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nBye")