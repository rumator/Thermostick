"""Verify both flash formats, then generate or check the factory HEX and hashes."""
from pathlib import Path
import argparse
import hashlib
import struct
import zlib

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "artifacts"
IMAGE = OUT / "thermostick-223.bin"
UPDATE = OUT / "FIRMWARE.BIN"
FACTORY = OUT / "ts223-install.hex"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(image, update):
    require(len(image) == 0xFB00, "Invalid image size")
    for start, end in [(0, 0x2800), (0x2800, 0xFA80)]:
        sp, pc = struct.unpack_from("<II", image, start)
        require(sp == 0x20004F00 and pc & 1 and
                0x08000000 + start < pc < 0x08000000 + end, "Invalid vectors")
    magic, count, crc = struct.unpack_from("<3I", image, 0xFA80)
    require(magic == 0x31555354 and 1 <= count <= 140, "Invalid manifest")
    app = image[0x2800:0x2800 + count * 384]
    require(zlib.crc32(app) == crc and len(update) == count * 512, "Invalid application")
    for i in range(count):
        block = update[i * 512:(i + 1) * 512]
        page = app[i * 384:(i + 1) * 384]
        header = (magic, 0x073C0001, count, crc, i, zlib.crc32(page), 384, zlib.crc32(block[:28]))
        require(struct.unpack_from("<8I", block) == header and block[32:] == page + bytes(96),
                f"Bad update block {i}")


def record(kind, addr, data):
    raw = struct.pack(">BHB", len(data), addr, kind) + data
    return ":" + (raw + bytes([-sum(raw) & 255])).hex().upper()


def factory(image):
    # L0 flash reads zero after erase. Omit the reserved window and data EEPROM.
    lines = []
    for start, end in [(0, 0x16C00), (0x17600, 0x30000)]:
        for i in range(start, end, 32):
            if i == start or i % 65536 == 0:
                lines.append(record(4, 0, (0x800 + (i >> 16)).to_bytes(2, "big")))
            lines.append(record(0, i & 65535, image[i:i + 32].ljust(32, bytes(1))))
    return ("\r\n".join(lines + [record(1, 0, b"")]) + "\r\n").encode("ascii")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true", help="Regenerate factory image and hashes")
    args = parser.parse_args()
    image = IMAGE.read_bytes()
    verify(image, UPDATE.read_bytes())
    expected = factory(image)
    if args.write:
        FACTORY.write_bytes(expected)
    require(FACTORY.read_bytes() == expected, "Factory HEX mismatch")
    hashes = "".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n"
                     for p in (UPDATE, FACTORY, IMAGE))
    manifest = OUT / "SHA256SUMS"
    if args.write:
        manifest.write_bytes(hashes.encode())
    require(manifest.read_text() == hashes, "Release hashes changed")
    print(hashes)


if __name__ == "__main__":
    main()
