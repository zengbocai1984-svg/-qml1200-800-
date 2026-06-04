#!/usr/bin/env python3
import argparse
import math
import os
import re
import struct
from pathlib import Path

BYTES_PER_SECTOR = 512
SECTORS_PER_CLUSTER = 4
RESERVED_SECTORS = 1
FAT_COUNT = 2
ROOT_ENTRIES = 512
MEDIA = 0xF8
TOTAL_SECTORS = 65536
VOLUME_LABEL = "Volumn"


def sanitize_short_part(text):
    text = text.upper()
    text = re.sub(r"[^A-Z0-9_$~!#%&\-{}()@'`]", "_", text)
    return text or "FILE"


def is_83(name):
    if name in (".", ".."):
        return True
    if name.count(".") > 1:
        return False
    base, _, ext = name.partition(".")
    if not base or len(base) > 8 or len(ext) > 3:
        return False
    return sanitize_short_part(base) == base.upper() and sanitize_short_part(ext) == ext.upper()


def make_short_name(name, used):
    base, _, ext = name.rpartition(".")
    if not base:
        base = name
        ext = ""
    if is_83(name):
        candidate = (base.upper().ljust(8) + ext.upper().ljust(3)).encode("ascii")
        if candidate not in used:
            used.add(candidate)
            return candidate

    clean_base = sanitize_short_part(base)
    clean_ext = sanitize_short_part(ext)[:3]
    for index in range(1, 100):
        suffix = f"~{index}"
        stem = clean_base[: 8 - len(suffix)] + suffix
        candidate = (stem.ljust(8) + clean_ext.ljust(3)).encode("ascii")
        if candidate not in used:
            used.add(candidate)
            return candidate
    raise RuntimeError(f"cannot allocate short name for {name}")


def lfn_checksum(short_name):
    total = 0
    for value in short_name:
        total = (((total & 1) << 7) + (total >> 1) + value) & 0xFF
    return total


def lfn_entries(name, short_name):
    utf16 = name.encode("utf-16le") + b"\x00\x00"
    while len(utf16) % 26:
        utf16 += b"\xff\xff"
    chunks = [utf16[i : i + 26] for i in range(0, len(utf16), 26)]
    checksum = lfn_checksum(short_name)
    entries = []
    for idx in range(len(chunks), 0, -1):
        chunk = chunks[idx - 1]
        order = idx
        if idx == len(chunks):
            order |= 0x40
        entry = bytearray(32)
        entry[0] = order
        entry[1:11] = chunk[0:10]
        entry[11] = 0x0F
        entry[12] = 0
        entry[13] = checksum
        entry[14:26] = chunk[10:22]
        entry[26:28] = b"\x00\x00"
        entry[28:32] = chunk[22:26]
        entries.append(bytes(entry))
    return entries


def short_entry(short_name, attr, first_cluster, size):
    entry = bytearray(32)
    entry[0:11] = short_name
    entry[11] = attr
    entry[20:22] = struct.pack("<H", (first_cluster >> 16) & 0xFFFF)
    entry[26:28] = struct.pack("<H", first_cluster & 0xFFFF)
    entry[28:32] = struct.pack("<I", size)
    return bytes(entry)


class Node:
    def __init__(self, name, is_dir=False, data=b""):
        self.name = name
        self.is_dir = is_dir
        self.data = data
        self.children = []
        self.cluster = 0
        self.size = 0 if is_dir else len(data)


def add_file(parent, name, path):
    parent.children.append(Node(name, False, Path(path).read_bytes()))


def add_dir(parent, name):
    node = Node(name, True)
    parent.children.append(node)
    return node


def build_tree(source_root):
    root = Node("", True)
    source_root = Path(source_root)

    for name in ["bootlogo.bmp", "bootlogo-go.bmp", "bootlogo_mipi4.3.bmp", "fastbootlogo.bmp", "font24.sft", "font32.sft", "magic.bin", "test_config.fex"]:
        add_file(root, name, source_root / name)

    bat = add_dir(root, "bat")
    for name in [
        "bat0.bmp", "bat1.bmp", "bat2.bmp", "bat3.bmp", "bat4.bmp", "bat5.bmp",
        "bat6.bmp", "bat7.bmp", "bat8.bmp", "bat9.bmp", "bat10.bmp",
        "bat_blank.bmp", "bat_htmp.bmp", "bat_ltmp.bmp", "battery.bmp",
        "battery_charge.bmp", "bempty.bmp", "bootlogo.bmp", "low_pwr.bmp",
    ]:
        add_file(bat, name, source_root / "bat" / name)
    return root


def assign_clusters(node, next_cluster):
    if node.is_dir and node.name:
        entry_count = 2 + sum((0 if is_83(child.name) else math.ceil((len(child.name) + 1) / 13)) + 1 for child in node.children)
        node.size = max(BYTES_PER_SECTOR * SECTORS_PER_CLUSTER, math.ceil(entry_count * 32 / (BYTES_PER_SECTOR * SECTORS_PER_CLUSTER)) * BYTES_PER_SECTOR * SECTORS_PER_CLUSTER)
        node.cluster = next_cluster
        next_cluster += node.size // (BYTES_PER_SECTOR * SECTORS_PER_CLUSTER)
    elif not node.is_dir:
        node.cluster = next_cluster
        clusters = max(1, math.ceil(node.size / (BYTES_PER_SECTOR * SECTORS_PER_CLUSTER)))
        next_cluster += clusters

    for child in node.children:
        next_cluster = assign_clusters(child, next_cluster)
    return next_cluster


def build_directory(node, parent_cluster):
    used = set()
    entries = []
    if node.name:
        entries.append(short_entry(b".          ", 0x10, node.cluster, 0))
        entries.append(short_entry(b"..         ", 0x10, parent_cluster, 0))

    for child in node.children:
        short = make_short_name(child.name, used)
        if not is_83(child.name):
            entries.extend(lfn_entries(child.name, short))
        entries.append(short_entry(short, 0x10 if child.is_dir else 0x20, child.cluster, child.size if not child.is_dir else 0))

    data = b"".join(entries)
    if node.name:
        data = data.ljust(node.size, b"\x00")
    else:
        data = data.ljust(ROOT_ENTRIES * 32, b"\x00")
    return data


def cluster_offset(first_data_sector, cluster):
    return (first_data_sector + (cluster - 2) * SECTORS_PER_CLUSTER) * BYTES_PER_SECTOR


def iter_nodes(node):
    yield node
    for child in node.children:
        yield from iter_nodes(child)


def write_cluster_chain(fat, start_cluster, size):
    clusters = max(1, math.ceil(size / (BYTES_PER_SECTOR * SECTORS_PER_CLUSTER)))
    for i in range(clusters):
        cluster = start_cluster + i
        fat[cluster] = 0xFFFF if i == clusters - 1 else cluster + 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args()

    root = build_tree(args.source)
    next_cluster = assign_clusters(root, 2)

    root_dir_sectors = (ROOT_ENTRIES * 32 + BYTES_PER_SECTOR - 1) // BYTES_PER_SECTOR
    fat_sectors = 1
    while True:
        data_sectors = TOTAL_SECTORS - RESERVED_SECTORS - FAT_COUNT * fat_sectors - root_dir_sectors
        cluster_count = data_sectors // SECTORS_PER_CLUSTER
        needed_fat_sectors = math.ceil((cluster_count + 2) * 2 / BYTES_PER_SECTOR)
        if needed_fat_sectors == fat_sectors:
            break
        fat_sectors = needed_fat_sectors
    first_root_sector = RESERVED_SECTORS + FAT_COUNT * fat_sectors
    first_data_sector = first_root_sector + root_dir_sectors

    if next_cluster >= cluster_count:
        raise RuntimeError("too many files for FAT16 image")

    image = bytearray(TOTAL_SECTORS * BYTES_PER_SECTOR)

    boot = bytearray(BYTES_PER_SECTOR)
    boot[0:3] = b"\xEB\x3C\x90"
    boot[3:11] = b"MSDOS5.0"
    boot[11:13] = struct.pack("<H", BYTES_PER_SECTOR)
    boot[13] = SECTORS_PER_CLUSTER
    boot[14:16] = struct.pack("<H", RESERVED_SECTORS)
    boot[16] = FAT_COUNT
    boot[17:19] = struct.pack("<H", ROOT_ENTRIES)
    boot[19:21] = struct.pack("<H", 0)
    boot[21] = MEDIA
    boot[22:24] = struct.pack("<H", fat_sectors)
    boot[24:26] = struct.pack("<H", 0)
    boot[26:28] = struct.pack("<H", 0)
    boot[28:32] = struct.pack("<I", 0)
    boot[32:36] = struct.pack("<I", TOTAL_SECTORS)
    boot[36] = 0x80
    boot[38] = 0x29
    boot[39:43] = struct.pack("<I", 0x20260604)
    boot[43:54] = VOLUME_LABEL.encode("ascii").ljust(11)
    boot[54:62] = b"FAT16   "
    boot[510:512] = b"\x55\xAA"
    image[0:BYTES_PER_SECTOR] = boot

    fat = [0] * (cluster_count + 2)
    fat[0] = 0xFFF8
    fat[1] = 0xFFFF
    for node in iter_nodes(root):
        if node.name:
            write_cluster_chain(fat, node.cluster, node.size)

    fat_bytes = bytearray(fat_sectors * BYTES_PER_SECTOR)
    for idx, value in enumerate(fat):
        if idx * 2 + 2 <= len(fat_bytes):
            fat_bytes[idx * 2: idx * 2 + 2] = struct.pack("<H", value)
    for fat_index in range(FAT_COUNT):
        start = (RESERVED_SECTORS + fat_index * fat_sectors) * BYTES_PER_SECTOR
        image[start:start + len(fat_bytes)] = fat_bytes

    root_data = build_directory(root, 0)
    root_offset = first_root_sector * BYTES_PER_SECTOR
    image[root_offset:root_offset + len(root_data)] = root_data

    for node in iter_nodes(root):
        if not node.name:
            continue
        offset = cluster_offset(first_data_sector, node.cluster)
        if node.is_dir:
            data = build_directory(node, 0)
        else:
            data = node.data.ljust(math.ceil(node.size / (BYTES_PER_SECTOR * SECTORS_PER_CLUSTER)) * BYTES_PER_SECTOR * SECTORS_PER_CLUSTER, b"\x00")
        image[offset:offset + len(data)] = data

    Path(args.output).write_bytes(image)
    print(f"wrote {args.output}: {len(image)} bytes, clusters used {next_cluster - 2}, fat sectors {fat_sectors}")


if __name__ == "__main__":
    main()
