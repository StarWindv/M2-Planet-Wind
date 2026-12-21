import argparse
import json
import pathlib
import struct
import sys

BLOCK = 4096
SSD_MAGIC = 0x445353444E495752
FS_MAGIC = b"WINDFS01"
DIR_START = 0x40
DIR_ENTRY_SIZE = 64
MAX_NAME = 39


def compute_superblock_block(app_bytes: bytes) -> int:
    if app_bytes[:8] != b"RWINDIMG":
        raise SystemExit("bad RWINDIMG magic")
    segcount = struct.unpack_from("<I", app_bytes, 12)[0]
    max_end = 32 + segcount * 32
    for i in range(segcount):
        base = 32 + i * 32
        length, file_offset = struct.unpack_from("<QQ", app_bytes, base + 8)
        flags = struct.unpack_from("<I", app_bytes, base + 24)[0]
        if flags & 16:
            end = file_offset + length
            if end > max_end:
                max_end = end
    block = (max_end + BLOCK - 1) // BLOCK
    if block == 0:
        block = 1
    return block


def pack_name(name: str) -> bytes:
    raw = name.encode("utf-8")
    if len(raw) > MAX_NAME:
        raise SystemExit(f"file name too long for directory entry: {name}")
    return raw + b"\0" * (40 - len(raw))


def cmd_build(args):
    app_path = pathlib.Path(args.app)
    boot_path = pathlib.Path(args.bootloader)
    out_dir = pathlib.Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    app_bytes = app_path.read_bytes()
    sb_block = compute_superblock_block(app_bytes)
    if len(app_bytes) > sb_block * BLOCK:
        # trailing padding past the computed segment end is not loaded;
        # the superblock takes precedence on that block boundary
        app_bytes = app_bytes[: sb_block * BLOCK]

    inputs = []
    for spec in args.input or []:
        name, _, path = spec.partition("=")
        if not name or not path:
            raise SystemExit(f"bad --input {spec!r}, expected NAME=PATH")
        inputs.append((name, pathlib.Path(path).read_bytes().replace(b"\r\n", b"\n")))
    outputs = list(args.output or [])

    data_cursor = sb_block + 1
    entries = []
    file_writes = []
    for name, data in inputs:
        blocks = (len(data) + BLOCK - 1) // BLOCK
        start = data_cursor
        data_cursor += blocks
        entries.append((name, start, len(data), 1))
        file_writes.append((start, data))
    for name in outputs:
        entries.append((name, 0, 0, 1))
    if len(entries) > 31:
        raise SystemExit("too many files for flat directory (max 31)")

    next_free = data_cursor
    total_data_blocks = next_free + args.extra_blocks

    sb = bytearray(BLOCK)
    sb[0:8] = FS_MAGIC
    struct.pack_into("<QQQQQQ", sb, 0x08, 1, BLOCK, len(args.arg or []), 0x800, len(entries), next_free)
    for i, (name, start, size, used) in enumerate(entries):
        off = DIR_START + i * DIR_ENTRY_SIZE
        sb[off:off + 40] = pack_name(name)
        struct.pack_into("<QQQ", sb, off + 40, start, size, used)
    off = 0x800
    for arg in args.arg or []:
        raw = arg.encode("utf-8") + b"\0"
        if off + len(raw) > BLOCK:
            raise SystemExit("argv strings exceed superblock")
        sb[off:off + len(raw)] = raw
        off += len(raw)

    cfg = bytearray(2048)
    struct.pack_into("<QQQ", cfg, 0, args.memory_size, 0x200, 0x200)
    boot_bytes = str(boot_path).replace("\\", "/").encode("utf-8")
    cfg[0x20:0x20 + len(boot_bytes)] = boot_bytes

    total_blocks = total_data_blocks + 1
    metadata = bytearray(BLOCK)
    struct.pack_into("<QIIQQQ", metadata, 0, SSD_MAGIC, 1, BLOCK, total_blocks, 1, total_data_blocks)

    (out_dir / "config.bin").write_bytes(cfg)
    disk_path = out_dir / "ssd.img"
    with disk_path.open("wb") as disk:
        disk.write(metadata)
        disk.write(app_bytes)
        used_app_bytes = len(app_bytes)
        if used_app_bytes < sb_block * BLOCK:
            disk.write(b"\0" * (sb_block * BLOCK - used_app_bytes))
        disk.seek((1 + sb_block) * BLOCK)
        disk.write(sb)
        for start, data in file_writes:
            disk.seek((1 + start) * BLOCK)
            disk.write(data)
        disk.truncate(total_blocks * BLOCK)

    manifest = {
        "sb_block": sb_block,
        "memory_size": args.memory_size,
        "next_free_block": next_free,
        "total_data_blocks": total_data_blocks,
        "outputs": outputs,
    }
    (out_dir / "manifest.json").write_text(json.dumps(manifest))
    print(f"wrote {out_dir} app={len(app_bytes)} sb_block={sb_block} files={len(entries)} next_free={next_free}")


def cmd_extract(args):
    out_dir = pathlib.Path(args.out_dir)
    manifest = json.loads((out_dir / "manifest.json").read_text())
    disk = (out_dir / "ssd.img").read_bytes()
    sb_off = (1 + manifest["sb_block"]) * BLOCK
    sb = disk[sb_off:sb_off + BLOCK]
    file_count = struct.unpack_from("<Q", sb, 0x28)[0]
    for i in range(31):
        off = DIR_START + i * DIR_ENTRY_SIZE
        name = sb[off:off + 40].split(b"\0", 1)[0].decode("utf-8", "replace")
        start, size, used = struct.unpack_from("<QQQ", sb, off + 40)
        if used and name == args.name:
            data = disk[(1 + start) * BLOCK:(1 + start) * BLOCK + size]
            pathlib.Path(args.dest).write_bytes(data)
            print(f"extracted {name} size={len(data)} to {args.dest}")
            return
    raise SystemExit(f"file not found in disk: {args.name}")


def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="cmd", required=True)

    build = sub.add_parser("build")
    build.add_argument("--app", required=True)
    build.add_argument("--bootloader", required=True)
    build.add_argument("--out-dir", required=True)
    build.add_argument("--memory-size", type=lambda x: int(x, 0), default=0x10000000)
    build.add_argument("--arg", action="append", default=[])
    build.add_argument("--input", action="append", default=[])
    build.add_argument("--output", action="append", default=[])
    build.add_argument("--extra-blocks", type=lambda x: int(x, 0), default=16384)
    build.set_defaults(func=cmd_build)

    extract = sub.add_parser("extract")
    extract.add_argument("--out-dir", required=True)
    extract.add_argument("--name", required=True)
    extract.add_argument("--dest", required=True)
    extract.set_defaults(func=cmd_extract)

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
