#!/usr/bin/env python3
"""Inject a read-only sprite-count method into the packaged minimap GFX."""
from __future__ import annotations
import argparse
import struct
from pathlib import Path

class GfxPatchError(ValueError):
    pass

def _cstring(data, pos, end):
    stop = data.find(b"\0", pos, end)
    if stop < 0:
        raise GfxPatchError("unterminated ActionScript string")
    return data[pos:stop].decode("latin-1"), stop + 1

def _tags(data):
    if len(data) < 16 or data[:3] != b"GFX":
        raise GfxPatchError("not a GFX/SWF file")
    if struct.unpack_from("<I", data, 4)[0] != len(data):
        raise GfxPatchError("inconsistent GFX file length")
    nbits = data[8] >> 3
    pos = 8 + (5 + 4 * nbits + 7) // 8 + 4
    while pos + 2 <= len(data):
        start = pos
        header = struct.unpack_from("<H", data, pos)[0]
        pos += 2
        code, size = header >> 6, header & 0x3F
        if size == 0x3F:
            size = struct.unpack_from("<I", data, pos)[0]
            pos += 4
        payload_start = pos
        end = pos + size
        if end > len(data):
            raise GfxPatchError("SWF tag exceeds file bounds")
        yield code, data[payload_start:end], start, payload_start, end
        pos = end
        if code == 0:
            if pos != len(data):
                raise GfxPatchError("unexpected data after SWF End tag")
            return
    raise GfxPatchError("missing SWF End tag")

def _pool(payload):
    count = struct.unpack_from("<H", payload, 0)[0]
    pos, values = 2, []
    for _ in range(count):
        value, pos = _cstring(payload, pos, len(payload))
        values.append(value)
    if pos != len(payload):
        raise GfxPatchError("invalid ActionScript constant pool")
    return values

def _push(payload, pool):
    pos, values = 0, []
    while pos < len(payload):
        kind = payload[pos]
        pos += 1
        if kind == 0:
            value, pos = _cstring(payload, pos, len(payload))
            values.append(("string", value))
        elif kind == 8:
            index = payload[pos]; pos += 1
            values.append(("string", pool[index] if index < len(pool) else ""))
        elif kind == 9:
            index = struct.unpack_from("<H", payload, pos)[0]; pos += 2
            values.append(("string", pool[index] if index < len(pool) else ""))
        elif kind == 4:
            values.append(("register", payload[pos])); pos += 1
        elif kind == 5:
            pos += 1
        elif kind == 1:
            pos += 4
        elif kind == 6:
            pos += 8
        elif kind == 7:
            pos += 4
        elif kind in (2, 3):
            pass
        else:
            raise GfxPatchError(f"unknown ActionPush value type {kind}")
        if pos > len(payload):
            raise GfxPatchError("ActionPush exceeds its record")
    return values

def _function_header(code, payload):
    pos = 0
    _, pos = _cstring(payload, pos, len(payload))
    count = struct.unpack_from("<H", payload, pos)[0]; pos += 2
    if code == 0x8E:
        pos += 3
        for _ in range(count):
            pos += 1
            _, pos = _cstring(payload, pos, len(payload))
    else:
        for _ in range(count):
            _, pos = _cstring(payload, pos, len(payload))
    if pos + 2 != len(payload):
        raise GfxPatchError("unexpected ActionScript function header")
    return pos, struct.unpack_from("<H", payload, pos)[0]

def _actions(data, inherited_pool):
    pos, pool, records = 0, list(inherited_pool), []
    while pos < len(data):
        start = pos
        code = data[pos]; pos += 1
        if code == 0:
            records.append({"start": start, "end": pos, "code": 0,
                            "payload": b"", "body": b"", "pool": list(pool)})
            break
        if code >= 0x80:
            size = struct.unpack_from("<H", data, pos)[0]; pos += 2
            payload = data[pos:pos + size]; pos += size
        else:
            payload = b""
        body, record_pool = b"", list(pool)
        if code == 0x88:
            pool = _pool(payload)
            record_pool = list(pool)
        elif code in (0x8E, 0x9B):
            _, size = _function_header(code, payload)
            body = data[pos:pos + size]
            if len(body) != size:
                raise GfxPatchError("truncated ActionScript function body")
            pos += size
        records.append({"start": start, "end": pos, "code": code,
                        "payload": payload, "body": body, "pool": record_pool})
    return records

def _is_blips_array(body, pool):
    records = _actions(body, pool)
    strings = []
    for record in records:
        if record["code"] == 0x96:
            strings.extend(v for k, v in _push(record["payload"], record["pool"])
                           if k == "string")
    if "Blips" not in strings or "getListOfBlips" not in strings or len(records) < 3:
        return False
    tail = records[-3:]
    if [r["code"] for r in tail] != [0x96, 0x1C, 0x3E]:
        return False
    return any(k == "string" and str(v).startswith("_loc")
               for k, v in _push(tail[0]["payload"], tail[0]["pool"]))

def _locate(data, method):
    matches = []
    for code, payload, tag_start, payload_start, payload_end in _tags(data):
        if code != 59 or len(payload) < 3:
            continue
        action_data = payload[2:]
        if not action_data or action_data[0] != 0x88:
            continue
        pool_size = struct.unpack_from("<H", action_data, 1)[0]
        pool_end = 3 + pool_size
        if pool_end > len(action_data):
            raise GfxPatchError("truncated minimap ActionScript constant pool")
        pool = _pool(action_data[3:pool_end])
        if not {"GET_ASSET_ARRAY", "Blips", "getListOfBlips"}.issubset(pool):
            continue
        records = _actions(action_data, [])
        for i, record in enumerate(records[:-2]):
            if record["code"] != 0x96:
                continue
            strings = [v for k, v in _push(record["payload"], record["pool"])
                       if k == "string"]
            if method == "GET_ASSET_ARRAY_COUNT" and method in strings:
                matches.append(("found", tag_start, payload_start, payload_end,
                                payload, records, i))
            if method != "GET_ASSET_ARRAY" or method not in strings or i == 0:
                continue
            fn, set_member = records[i + 1], records[i + 2]
            if (records[i - 1]["code"] == 0x96 and
                    records[i - 1]["payload"] == b"\x04\x02" and
                    fn["code"] in (0x8E, 0x9B) and set_member["code"] == 0x4F and
                    _is_blips_array(fn["body"], fn["pool"])):
                matches.append(("source", tag_start, payload_start, payload_end,
                                payload, records, i))
    return matches

def _action(code, payload=b""):
    return bytes([code]) + struct.pack("<H", len(payload)) + payload

def _tag(code, payload):
    if len(payload) < 63:
        return struct.pack("<H", (code << 6) | len(payload)) + payload
    return struct.pack("<HI", (code << 6) | 63, len(payload)) + payload

def patch_gfx_bytes(data):
    existing = _locate(data, "GET_ASSET_ARRAY_COUNT")
    if existing:
        if len(existing) != 1 or not verify_gfx_bytes(data):
            raise GfxPatchError("existing GET_ASSET_ARRAY_COUNT method is ambiguous or invalid")
        return data
    source = _locate(data, "GET_ASSET_ARRAY")
    if len(source) != 1 or source[0][0] != "source":
        raise GfxPatchError("could not uniquely locate Blips.getListOfBlips helper")
    _, tag_start, _, payload_end, payload, records, i = source[0]
    function = records[i + 1]
    body = function["body"]
    if not body or body[-1] != 0x3E:
        raise GfxPatchError("GET_ASSET_ARRAY does not end with ActionReturn")
    count_body = body[:-1] + _action(0x96, b"\x00length\x00") + b"\x4E\x3E"
    size_offset, _ = _function_header(function["code"], function["payload"])
    header = bytearray(function["payload"])
    struct.pack_into("<H", header, size_offset, len(count_body))
    new_method = (
        _action(0x96, b"\x04\x02") +
        _action(0x96, b"\x00GET_ASSET_ARRAY_COUNT\x00") +
        _action(function["code"], bytes(header)) + count_body + b"\x4F"
    )
    insert_at = 2 + records[i + 2]["end"]
    new_payload = payload[:insert_at] + new_method + payload[insert_at:]
    new_data = data[:tag_start] + _tag(59, new_payload) + data[payload_end:]
    result = bytearray(new_data)
    struct.pack_into("<I", result, 4, len(result))
    result = bytes(result)
    if not verify_gfx_bytes(result):
        raise GfxPatchError("patched GFX failed verification")
    return result

def verify_gfx_bytes(data):
    matches = _locate(data, "GET_ASSET_ARRAY_COUNT")
    if len(matches) != 1:
        return False
    _, _, _, _, _, records, i = matches[0]
    if i == 0 or i + 2 >= len(records):
        return False
    previous, function, set_member = records[i - 1], records[i + 1], records[i + 2]
    if (previous["code"] != 0x96 or previous["payload"] != b"\x04\x02" or
            function["code"] not in (0x8E, 0x9B) or set_member["code"] != 0x4F):
        return False
    return function["body"].endswith(_action(0x96, b"\x00length\x00") + b"\x4E\x3E")

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--verify", type=Path)
    args = parser.parse_args()
    if args.verify:
        if not verify_gfx_bytes(args.verify.read_bytes()):
            raise SystemExit("GFX is missing a valid GET_ASSET_ARRAY_COUNT method")
        print("Verified GET_ASSET_ARRAY_COUNT in minimap.gfx")
        return
    if not args.input or not args.output:
        parser.error("--input and --output are required unless --verify is used")
    output = patch_gfx_bytes(args.input.read_bytes())
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(output)
    print(f"Patched minimap GFX: {args.output} ({len(output)} bytes)")

if __name__ == "__main__":
    main()
