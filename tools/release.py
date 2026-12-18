"""Verify both flash formats, then generate or check the factory HEX and hashes."""
from pathlib import Path
import argparse
import hashlib
import struct
import zlib

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "artifacts"
IMAGE = OUT / "thermostick-240.bin"
UPDATE = OUT / "FIRMWARE.BIN"
FACTORY = OUT / "ts240-install.hex"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(image, update):
    require(len(image)==0x16c00, "Invalid image size")
    for start,end in [(0,0x3000),(0x3000,0x5e80),(0x6000,0xfa80)]:
        sp,pc=struct.unpack_from("<II",image,start)
        require(sp==0x20004f00 and pc&1 and 0x08000000+start < pc < 0x08000000+end,"Invalid vectors")
    require(not any(image[0xfb00:0xfe00]),"Service area")
    for base,meta,magic,low,high,file in [
        (0x3000,0x5f80,0x33425354,1,31,(OUT/"LOADER.BIN").read_bytes()),
        (0x6000,0xfa80,0x33555354,104,176,update)]:
        m,count,crc=struct.unpack_from("<III",image,meta)
        require(m==magic and low<=count<=high,"Invalid manifest")
        app=(image[base:meta]+image[0xfe00:])[:count*384]
        verify_package(app,file,magic,count,crc)


def verify_package(app,update,magic,count,crc):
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


def factory(image, upgrade=False):
    # L0 flash reads zero after erase. Omit the reserved window and data EEPROM.
    lines = []
    for start, end in ([(0,0xFB00),(0xfe00,0x16c00),(0x17600,0x30000)] if upgrade else [(0, 0x16C00), (0x17600, 0x30000)]):
        for i in range(start, end, 32):
            if i == start or i % 65536 == 0:
                lines.append(record(4, 0, (0x800 + (i >> 16)).to_bytes(2, "big")))
            lines.append(record(0, i & 65535, image[i:i + 32].ljust(32, bytes(1))))
    return ("\r\n".join(lines + [record(1, 0, b"")]) + "\r\n").encode("ascii")


def check_migration(path, image):
    """Independently decode every address and byte before accepting the SWD file."""
    base = None
    content = bytearray()
    lines = path.read_text('ascii').splitlines()
    require(lines[-1] == ':00000001FF', 'Missing HEX terminator')
    for line in lines[:-1]:
        raw = bytes.fromhex(line[1:])
        require(line.startswith(':') and len(raw) == raw[0] + 5 and not sum(raw) % 256,
                'Invalid HEX record')
        address = int.from_bytes(raw[1:3], 'big')
        if raw[3] == 4:
            require(raw[0] == 2 and address == 0, 'Invalid extended address')
            base = int.from_bytes(raw[4:-1], 'big') << 16
        else:
            require(raw[3]==0 and base is not None, "Invalid HEX type")
            offset=base+address-0x08000000
            end=offset+raw[0]
            require(0<=offset<end<=0xfb00 or 0xfe00<=offset<end<=0x16c00 or
                    0x17600<=offset<end<=0x30000,"Outside migration window")
            require(raw[4:-1]==image[offset:end].ljust(raw[0],bytes(1)),"HEX mismatch")
            content.extend(raw[4:-1])
    require(len(content)==0x30000-0xd00, "Missing pages")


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
    migration = OUT / "ts240-migrate.hex"
    if args.write:
        migration.write_bytes(factory(image, True))
    require(migration.read_bytes() == factory(image, True), "Migration HEX mismatch")
    check_migration(migration, image)
    hashes = "".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n"
                     for p in (UPDATE, FACTORY, IMAGE, migration, OUT/"LOADER.BIN"))
    manifest = OUT / "SHA256SUMS"
    if args.write:
        manifest.write_bytes(hashes.encode())
    require(manifest.read_text() == hashes, "Release hashes changed")
    print(hashes)


if __name__ == "__main__":
    main()
