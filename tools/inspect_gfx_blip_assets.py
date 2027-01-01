#!/usr/bin/env python3
"""Read-only inventory of exported radar symbols and external images in a GFX movie."""

from __future__ import annotations

import argparse
import json
import re
import struct
from collections import Counter, defaultdict
from pathlib import Path


class GfxParseError(ValueError):
    pass


def _c_string(data: bytes, pos: int, end: int) -> tuple[str, int]:
    stop = data.find(b"\0", pos, end)
    if stop < 0:
        raise GfxParseError("unterminated string")
    return data[pos:stop].decode("latin-1"), stop + 1


def _tags(data: bytes):
    if len(data) < 12 or data[:3] != b"GFX":
        raise GfxParseError("expected a GFX header")
    declared = struct.unpack_from("<I", data, 4)[0]
    if declared != len(data):
        raise GfxParseError(f"declared length {declared} != actual length {len(data)}")
    nbits = data[8] >> 3
    pos = 8 + (5 + 4 * nbits + 7) // 8 + 4
    while pos + 2 <= len(data):
        offset = pos
        head = struct.unpack_from("<H", data, pos)[0]
        pos += 2
        code, length = head >> 6, head & 0x3F
        if length == 0x3F:
            if pos + 4 > len(data):
                raise GfxParseError("truncated long tag length")
            length = struct.unpack_from("<I", data, pos)[0]
            pos += 4
        end = pos + length
        if end > len(data):
            raise GfxParseError(f"tag {code} at {offset} overruns GFX")
        yield code, data[pos:end], offset
        pos = end
        if code == 0:
            return
    raise GfxParseError("missing End tag")


def _name_table(payload: bytes) -> list[dict]:
    if len(payload) < 2:
        raise GfxParseError("truncated name table")
    count = struct.unpack_from("<H", payload, 0)[0]
    pos, records = 2, []
    for _ in range(count):
        if pos + 2 > len(payload):
            raise GfxParseError("truncated character ID")
        char_id = struct.unpack_from("<H", payload, pos)[0]
        pos += 2
        name, pos = _c_string(payload, pos, len(payload))
        records.append({"character_id": char_id, "name": name})
    return records


def _external_image(payload: bytes) -> dict:
    if len(payload) < 12:
        raise GfxParseError("truncated external-image tag 1009")
    image_id, fmt, width, height = struct.unpack_from("<IHHH", payload, 0)
    pos = 10
    name_len = payload[pos]
    pos += 1
    if pos + name_len + 1 > len(payload):
        raise GfxParseError("truncated external-image symbol name")
    name = payload[pos:pos + name_len].decode("latin-1")
    pos += name_len
    file_len = payload[pos]
    pos += 1
    if pos + file_len > len(payload):
        raise GfxParseError("truncated external-image filename")
    filename = payload[pos:pos + file_len].decode("latin-1")
    return {
        "texture_id": image_id,
        "format_code": fmt,
        "declared_width": width,
        "declared_height": height,
        "symbol_name": name,
        "file_name": filename,
    }


def _placed_character(code: int, payload: bytes) -> dict | None:
    """Read the character ID and depth from supported PlaceObject tags."""
    if code == 4 and len(payload) >= 4:  # PlaceObject
        character_id, depth = struct.unpack_from("<HH", payload, 0)
        return {"depth": depth, "character_id": character_id}
    if code == 26 and len(payload) >= 5:  # PlaceObject2
        flags = payload[0]
        depth = struct.unpack_from("<H", payload, 1)[0]
        if flags & 0x02:
            return {"depth": depth, "character_id": struct.unpack_from("<H", payload, 3)[0]}
    if code == 70 and len(payload) >= 6:  # PlaceObject3
        flags = payload[0]
        depth = struct.unpack_from("<H", payload, 2)[0]
        if flags & 0x02:
            return {"depth": depth, "character_id": struct.unpack_from("<H", payload, 4)[0]}
    return None


def _read_bits(data: bytes, bit_offset: int, count: int) -> tuple[int, int]:
    value = 0
    for _ in range(count):
        byte_index = bit_offset // 8
        if byte_index >= len(data):
            raise GfxParseError("truncated bit-packed record")
        bit_index = 7 - (bit_offset % 8)
        value = (value << 1) | ((data[byte_index] >> bit_index) & 1)
        bit_offset += 1
    return value, bit_offset


def _read_signed_bits(data: bytes, bit_offset: int, count: int) -> tuple[int, int]:
    if count == 0:
        return 0, bit_offset
    value, bit_offset = _read_bits(data, bit_offset, count)
    if value & (1 << (count - 1)):
        value -= 1 << count
    return value, bit_offset


def _read_matrix(data: bytes, pos: int) -> tuple[dict, int]:
    bit_offset = pos * 8
    has_scale, bit_offset = _read_bits(data, bit_offset, 1)
    scale_x = scale_y = 1.0
    if has_scale:
        count, bit_offset = _read_bits(data, bit_offset, 5)
        scale_x, bit_offset = _read_signed_bits(data, bit_offset, count)
        scale_y, bit_offset = _read_signed_bits(data, bit_offset, count)
        scale_x /= 65536.0
        scale_y /= 65536.0

    has_rotate, bit_offset = _read_bits(data, bit_offset, 1)
    rotate_skew_0 = rotate_skew_1 = 0.0
    if has_rotate:
        count, bit_offset = _read_bits(data, bit_offset, 5)
        rotate_skew_0, bit_offset = _read_signed_bits(data, bit_offset, count)
        rotate_skew_1, bit_offset = _read_signed_bits(data, bit_offset, count)
        rotate_skew_0 /= 65536.0
        rotate_skew_1 /= 65536.0

    translate_bits, bit_offset = _read_bits(data, bit_offset, 5)
    translate_x, bit_offset = _read_signed_bits(data, bit_offset, translate_bits)
    translate_y, bit_offset = _read_signed_bits(data, bit_offset, translate_bits)
    next_pos = (bit_offset + 7) // 8
    return ({
        "scale_x": scale_x,
        "scale_y": scale_y,
        "rotate_skew_0": rotate_skew_0,
        "rotate_skew_1": rotate_skew_1,
        "translate_x_twips": translate_x,
        "translate_y_twips": translate_y,
        "translate_x_pixels": translate_x / 20.0,
        "translate_y_pixels": translate_y / 20.0,
    }, next_pos)


def _placement_matrix(code: int, payload: bytes) -> dict | None:
    try:
        if code == 4:
            return _read_matrix(payload, 4)[0]
        if code == 26 and len(payload) >= 3 and payload[0] & 0x04:
            pos = 3 + (2 if payload[0] & 0x02 else 0)
            return _read_matrix(payload, pos)[0]
        if code == 70 and len(payload) >= 4 and payload[0] & 0x04:
            pos = 4
            flags1, flags2 = payload[0], payload[1]
            if flags2 & 0x08 and (flags1 & 0x02 or flags2 & 0x10):
                _, pos = _c_string(payload, pos, len(payload))
            if flags1 & 0x02:
                pos += 2
            return _read_matrix(payload, pos)[0]
    except (GfxParseError, IndexError, struct.error):
        return None
    return None


def _read_cxform(
    data: bytes, pos: int, with_alpha: bool
) -> tuple[dict, int]:
    """Decode an SWF CXFORM/CXFORMWITHALPHA record."""
    bit_offset = pos * 8
    has_add, bit_offset = _read_bits(data, bit_offset, 1)
    has_mult, bit_offset = _read_bits(data, bit_offset, 1)
    bit_count, bit_offset = _read_bits(data, bit_offset, 4)
    channels = ["red", "green", "blue", "alpha"] if with_alpha else [
        "red", "green", "blue"
    ]
    multipliers = {name: 256 for name in channels}
    add_terms = {name: 0 for name in channels}
    if has_mult:
        for name in channels:
            multipliers[name], bit_offset = _read_signed_bits(
                data, bit_offset, bit_count
            )
    if has_add:
        for name in channels:
            add_terms[name], bit_offset = _read_signed_bits(
                data, bit_offset, bit_count
            )
    next_pos = (bit_offset + 7) // 8
    return ({
        "has_multiply_terms": bool(has_mult),
        "has_add_terms": bool(has_add),
        "channel_order": channels,
        "multiply_raw_8_8": multipliers,
        "multiply": {name: value / 256.0 for name, value in multipliers.items()},
        "add_terms": add_terms,
    }, next_pos)


def _placement_color_transform(code: int, payload: bytes) -> dict | None:
    try:
        if code == 4:
            _, pos = _read_matrix(payload, 4)
            return _read_cxform(payload, pos, False)[0]
        if code == 26 and len(payload) >= 3 and payload[0] & 0x08:
            flags = payload[0]
            pos = 3 + (2 if flags & 0x02 else 0)
            if flags & 0x04:
                _, pos = _read_matrix(payload, pos)
            return _read_cxform(payload, pos, True)[0]
        if code == 70 and len(payload) >= 4 and payload[0] & 0x08:
            flags1, flags2 = payload[0], payload[1]
            pos = 4
            if flags2 & 0x08 and (flags1 & 0x02 or flags2 & 0x10):
                _, pos = _c_string(payload, pos, len(payload))
            if flags1 & 0x02:
                pos += 2
            if flags1 & 0x04:
                _, pos = _read_matrix(payload, pos)
            return _read_cxform(payload, pos, True)[0]
    except (GfxParseError, IndexError, struct.error):
        return None
    return None


def _read_rect(data: bytes, pos: int) -> tuple[dict, int]:
    bit_offset = pos * 8
    count, bit_offset = _read_bits(data, bit_offset, 5)
    x_min, bit_offset = _read_signed_bits(data, bit_offset, count)
    x_max, bit_offset = _read_signed_bits(data, bit_offset, count)
    y_min, bit_offset = _read_signed_bits(data, bit_offset, count)
    y_max, bit_offset = _read_signed_bits(data, bit_offset, count)
    return ({
        "x_min_twips": x_min,
        "x_max_twips": x_max,
        "y_min_twips": y_min,
        "y_max_twips": y_max,
    }, (bit_offset + 7) // 8)


def _read_swf_color(
    payload: bytes, pos: int, color_size: int
) -> tuple[dict, int]:
    if pos + color_size > len(payload):
        raise GfxParseError("truncated fill-style color")
    values = payload[pos:pos + color_size]
    return ({
        "red": values[0],
        "green": values[1],
        "blue": values[2],
        "alpha": values[3] if color_size == 4 else 255,
    }, pos + color_size)


def _read_fill_style_entry(
    code: int, payload: bytes, pos: int, fill_index: int, style_table_index: int,
    global_fill_base: int = 0,
) -> tuple[dict, int]:
    color_size = 4 if code in (32, 83) else 3
    if pos >= len(payload):
        raise GfxParseError("truncated fill-style entry")
    fill_type = payload[pos]
    pos += 1
    result = {
        "fill_index": fill_index,
        "style_table_index": style_table_index,
        "global_fill_index": global_fill_base + fill_index + 1,
        "fill_type": fill_type,
    }
    if fill_type == 0x00:
        result["kind"] = "solid"
        result["color"], pos = _read_swf_color(payload, pos, color_size)
    elif fill_type in (0x10, 0x12, 0x13):
        result["kind"] = {
            0x10: "linear_gradient",
            0x12: "radial_gradient",
            0x13: "focal_gradient",
        }[fill_type]
        result["gradient_matrix"], pos = _read_matrix(payload, pos)
        if pos >= len(payload):
            raise GfxParseError("truncated gradient fill")
        gradient_header = payload[pos]
        pos += 1
        gradient_count = gradient_header & 0x0F
        result["spread_mode"] = (gradient_header >> 6) & 0x03
        result["interpolation_mode"] = (gradient_header >> 4) & 0x03
        records = []
        for _ in range(gradient_count):
            if pos >= len(payload):
                raise GfxParseError("truncated gradient ratio")
            ratio = payload[pos]
            pos += 1
            color, pos = _read_swf_color(payload, pos, color_size)
            records.append({"ratio": ratio, "color": color})
        result["gradient_records"] = records
        if fill_type == 0x13:
            if pos + 2 > len(payload):
                raise GfxParseError("truncated focal-gradient point")
            result["focal_point_8_8"] = struct.unpack_from("<h", payload, pos)[0]
            result["focal_point"] = result["focal_point_8_8"] / 256.0
            pos += 2
    elif fill_type in (0x40, 0x41, 0x42, 0x43):
        if pos + 2 > len(payload):
            raise GfxParseError("truncated bitmap fill character ID")
        bitmap_id = struct.unpack_from("<H", payload, pos)[0]
        pos += 2
        matrix, pos = _read_matrix(payload, pos)
        result["kind"] = {
            0x40: "repeating_bitmap",
            0x41: "clipped_bitmap",
            0x42: "non_smoothed_repeating_bitmap",
            0x43: "non_smoothed_clipped_bitmap",
        }[fill_type]
        result["bitmap_character_id"] = bitmap_id
        result["bitmap_matrix"] = matrix
    else:
        raise GfxParseError(f"unsupported fill-style type 0x{fill_type:02X}")
    if pos > len(payload):
        raise GfxParseError("fill-style data exceeds DefineShape payload")
    return result, pos



def _read_fill_style_array(
    code: int, payload: bytes, pos: int, style_table_index: int,
    global_fill_base: int = 0,
) -> tuple[list[dict], int, int]:
    if pos >= len(payload):
        raise GfxParseError("missing ShapeWithStyle fill-style array")
    count = payload[pos]
    pos += 1
    if count == 0xFF and code >= 22:
        if pos + 2 > len(payload):
            raise GfxParseError("truncated extended fill-style count")
        count = struct.unpack_from("<H", payload, pos)[0]
        pos += 2
    fills = []
    for fill_index in range(count):
        fill, pos = _read_fill_style_entry(
            code, payload, pos, fill_index, style_table_index, global_fill_base
        )
        fills.append(fill)
    return fills, pos, count


def _read_line_style_array(
    code: int, payload: bytes, pos: int, style_table_index: int = 0,
    global_line_base: int = 0,
) -> tuple[list[dict], int, int]:
    if pos >= len(payload):
        raise GfxParseError("missing ShapeWithStyle line-style array")
    count = payload[pos]
    pos += 1
    if count == 0xFF and code >= 22:
        if pos + 2 > len(payload):
            raise GfxParseError("truncated extended line-style count")
        count = struct.unpack_from("<H", payload, pos)[0]
        pos += 2

    line_styles = []
    color_size = 4 if code in (32, 83) else 3
    for line_index in range(count):
        if pos + 2 > len(payload):
            raise GfxParseError("truncated line-style width")
        width_twips = struct.unpack_from("<H", payload, pos)[0]
        pos += 2
        style = {
            "line_index": line_index,
            "style_table_index": style_table_index,
            "global_line_index": global_line_base + line_index + 1,
            "width_twips": width_twips,
        }
        if code == 83:
            if pos + 2 > len(payload):
                raise GfxParseError("truncated LineStyle2 flags")
            flags = struct.unpack_from("<H", payload, pos)[0]
            pos += 2
            start_cap_style = (flags >> 14) & 0x03
            join_style = (flags >> 12) & 0x03
            has_fill = bool(flags & 0x0800)
            style.update({
                "kind": "line_style2",
                "start_cap_style": start_cap_style,
                "join_style": join_style,
                "has_fill": has_fill,
                "no_horizontal_scale": bool(flags & 0x0400),
                "no_vertical_scale": bool(flags & 0x0200),
                "pixel_hinting": bool(flags & 0x0100),
                "reserved_bits": (flags >> 3) & 0x1F,
                "no_close": bool(flags & 0x0004),
                "end_cap_style": flags & 0x03,
            })
            if join_style == 2:
                if pos + 2 > len(payload):
                    raise GfxParseError("truncated LineStyle2 miter limit")
                style["miter_limit_8_8"] = struct.unpack_from("<H", payload, pos)[0]
                style["miter_limit"] = style["miter_limit_8_8"] / 256.0
                pos += 2
            if has_fill:
                style["fill_style"], pos = _read_fill_style_entry(
                    code, payload, pos, 0, style_table_index
                )
            else:
                style["color"], pos = _read_swf_color(payload, pos, 4)
        else:
            style["kind"] = "line_style"
            style["color"], pos = _read_swf_color(payload, pos, color_size)
        if pos > len(payload):
            raise GfxParseError("line-style data exceeds DefineShape payload")
        line_styles.append(style)
    return line_styles, pos, count


def _skip_line_style_array(code: int, payload: bytes, pos: int) -> int:
    _, pos, _ = _read_line_style_array(code, payload, pos)
    return pos



def _bitmap_pixel_point(matrix: dict, shape_point: dict) -> dict:
    """Invert an SWF BitmapMatrix to map shape twips back to bitmap pixels."""
    a = float(matrix["scale_x"])
    b = float(matrix["rotate_skew_0"])
    c = float(matrix["rotate_skew_1"])
    d = float(matrix["scale_y"])
    determinant = a * d - b * c
    if abs(determinant) < 1e-12:
        raise GfxParseError("singular bitmap fill matrix")
    dx = float(shape_point["x_twips"]) - float(matrix["translate_x_twips"])
    dy = float(shape_point["y_twips"]) - float(matrix["translate_y_twips"])
    return {
        "x": (d * dx - c * dy) / determinant,
        "y": (-b * dx + a * dy) / determinant,
    }


def _quadratic_curve_extrema_points(start: dict, control: dict, end: dict) -> list[dict]:
    """Return endpoints plus any interior x/y extrema of a quadratic Bezier."""
    points = [start, end]
    for axis in ("x", "y"):
        denominator = start[axis] - 2.0 * control[axis] + end[axis]
        if abs(denominator) < 1e-12:
            continue
        t = (start[axis] - control[axis]) / denominator
        if 0.0 < t < 1.0:
            inverse = 1.0 - t
            points.append({
                "x": inverse * inverse * start["x"]
                    + 2.0 * inverse * t * control["x"]
                    + t * t * end["x"],
                "y": inverse * inverse * start["y"]
                    + 2.0 * inverse * t * control["y"]
                    + t * t * end["y"],
            })
    return points


def _attach_bitmap_fill_uv_usage(fill: dict, usage: dict) -> None:
    """Attach texture-pixel paths and bounds derived from the SWF BitmapMatrix."""
    matrix = fill["bitmap_matrix"]
    usage["bitmap_character_id"] = fill["bitmap_character_id"]
    usage["fill_type"] = fill["fill_type"]
    usage["bitmap_matrix"] = matrix
    usage["bitmap_resource_kind"] = fill.get("bitmap_resource_kind", "unresolved")
    if "external_image" in fill:
        usage["external_image"] = fill["external_image"]

    bounds_points = []
    try:
        for edge in usage["edges"]:
            mapped = {
                "start": _bitmap_pixel_point(matrix, edge["start"]),
                "end": _bitmap_pixel_point(matrix, edge["end"]),
            }
            if "control" in edge:
                mapped["control"] = _bitmap_pixel_point(matrix, edge["control"])
                bounds_points.extend(_quadratic_curve_extrema_points(
                    mapped["start"], mapped["control"], mapped["end"]
                ))
            else:
                bounds_points.extend((mapped["start"], mapped["end"]))
            edge["bitmap_pixels"] = mapped
    except GfxParseError:
        usage["bitmap_uv_mapping_status"] = "singular_bitmap_matrix"
        return

    if not bounds_points:
        usage["bitmap_uv_mapping_status"] = "no_bitmap_edges"
        return

    pixel_bounds = {
        "x_min": min(point["x"] for point in bounds_points),
        "x_max": max(point["x"] for point in bounds_points),
        "y_min": min(point["y"] for point in bounds_points),
        "y_max": max(point["y"] for point in bounds_points),
    }
    usage["bitmap_pixel_bounds"] = pixel_bounds
    usage["bitmap_uv_mapping_status"] = "computed"

    external = fill.get("external_image")
    if external is None:
        return
    width = int(external["declared_width"])
    height = int(external["declared_height"])
    if width <= 0 or height <= 0:
        return
    usage["texture_dimensions"] = {"width": width, "height": height}
    usage["normalized_uv_bounds"] = {
        "u_min": pixel_bounds["x_min"] / width,
        "u_max": pixel_bounds["x_max"] / width,
        "v_min": pixel_bounds["y_min"] / height,
        "v_max": pixel_bounds["y_max"] / height,
    }
    usage["within_declared_texture_bounds"] = (
        pixel_bounds["x_min"] >= 0.0
        and pixel_bounds["y_min"] >= 0.0
        and pixel_bounds["x_max"] <= width
        and pixel_bounds["y_max"] <= height
    )


def _shape_bitmap_fills(
    code: int, payload: bytes
) -> tuple[list[dict], list[dict]] | None:
    """Read bitmap fills and the shape edges that actually use those fills."""
    if code not in (2, 22, 32, 83):
        return None
    if len(payload) < 3:
        raise GfxParseError("truncated DefineShape record")
    pos = 2
    _, pos = _read_rect(payload, pos)
    if code == 83:
        _, pos = _read_rect(payload, pos)
        if pos >= len(payload):
            raise GfxParseError("truncated DefineShape4 flags")
        pos += 1

    fill_styles, pos, style_count = _read_fill_style_array(code, payload, pos, 0)
    line_styles, pos, line_style_count = _read_line_style_array(code, payload, pos, 0)
    bitmap_fills = [
        item for item in fill_styles if "bitmap_character_id" in item
    ]
    bitmap_fill_by_index = {
        item["global_fill_index"]: item for item in bitmap_fills
    }
    usage_by_index = {}
    line_style_by_index = {
        item["global_line_index"]: item for item in line_styles
    }
    line_usage_by_index = {}
    bit_offset = pos * 8
    num_fill_bits, bit_offset = _read_bits(payload, bit_offset, 4)
    num_line_bits, bit_offset = _read_bits(payload, bit_offset, 4)
    style_table_index = 0
    active_fill0 = 0
    active_fill1 = 0
    active_line_style = 0
    current_x = 0
    current_y = 0
    record_count = 0

    while bit_offset < len(payload) * 8:
        record_count += 1
        if record_count > 1000000:
            raise GfxParseError("shape record count exceeds safety limit")
        type_flag, bit_offset = _read_bits(payload, bit_offset, 1)
        if type_flag == 0:
            state_new_styles, bit_offset = _read_bits(payload, bit_offset, 1)
            state_line_style, bit_offset = _read_bits(payload, bit_offset, 1)
            state_fill_style1, bit_offset = _read_bits(payload, bit_offset, 1)
            state_fill_style0, bit_offset = _read_bits(payload, bit_offset, 1)
            state_move_to, bit_offset = _read_bits(payload, bit_offset, 1)
            if not any((state_new_styles, state_line_style, state_fill_style1,
                        state_fill_style0, state_move_to)):
                break
            if state_move_to:
                move_bits, bit_offset = _read_bits(payload, bit_offset, 5)
                current_x, bit_offset = _read_signed_bits(
                    payload, bit_offset, move_bits
                )
                current_y, bit_offset = _read_signed_bits(
                    payload, bit_offset, move_bits
                )
            if state_fill_style0:
                active_fill0, bit_offset = _read_bits(
                    payload, bit_offset, num_fill_bits
                )
            if state_fill_style1:
                active_fill1, bit_offset = _read_bits(
                    payload, bit_offset, num_fill_bits
                )
            if state_line_style:
                active_line_style, bit_offset = _read_bits(
                    payload, bit_offset, num_line_bits
                )
            if state_new_styles:
                bit_offset = ((bit_offset + 7) // 8) * 8
                style_pos = bit_offset // 8
                style_table_index += 1
                new_fill_styles, style_pos, new_style_count = _read_fill_style_array(
                    code, payload, style_pos, style_table_index, style_count
                )
                fill_styles.extend(new_fill_styles)
                new_bitmap_fills = [
                    item for item in new_fill_styles
                    if "bitmap_character_id" in item
                ]
                bitmap_fills.extend(new_bitmap_fills)
                bitmap_fill_by_index.update({
                    item["global_fill_index"]: item for item in new_bitmap_fills
                })
                style_count += new_style_count
                new_line_styles, style_pos, new_line_style_count = _read_line_style_array(
                    code, payload, style_pos, style_table_index, line_style_count
                )
                line_styles.extend(new_line_styles)
                line_style_by_index.update({
                    item["global_line_index"]: item for item in new_line_styles
                })
                line_style_count += new_line_style_count
                bit_offset = style_pos * 8
                num_fill_bits, bit_offset = _read_bits(payload, bit_offset, 4)
                num_line_bits, bit_offset = _read_bits(payload, bit_offset, 4)
        else:
            straight_flag, bit_offset = _read_bits(payload, bit_offset, 1)
            num_bits, bit_offset = _read_bits(payload, bit_offset, 4)
            num_bits += 2
            start = {"x_twips": current_x, "y_twips": current_y}
            if straight_flag:
                general_line, bit_offset = _read_bits(payload, bit_offset, 1)
                if general_line:
                    delta_x, bit_offset = _read_signed_bits(
                        payload, bit_offset, num_bits
                    )
                    delta_y, bit_offset = _read_signed_bits(
                        payload, bit_offset, num_bits
                    )
                else:
                    vertical_line, bit_offset = _read_bits(payload, bit_offset, 1)
                    delta, bit_offset = _read_signed_bits(
                        payload, bit_offset, num_bits
                    )
                    delta_x, delta_y = (
                        (0, delta) if vertical_line else (delta, 0)
                    )
                current_x += delta_x
                current_y += delta_y
                edge = {
                    "kind": "straight",
                    "start": start,
                    "end": {"x_twips": current_x, "y_twips": current_y},
                }
            else:
                control_dx, bit_offset = _read_signed_bits(
                    payload, bit_offset, num_bits
                )
                control_dy, bit_offset = _read_signed_bits(
                    payload, bit_offset, num_bits
                )
                anchor_dx, bit_offset = _read_signed_bits(
                    payload, bit_offset, num_bits
                )
                anchor_dy, bit_offset = _read_signed_bits(
                    payload, bit_offset, num_bits
                )
                control = {
                    "x_twips": current_x + control_dx,
                    "y_twips": current_y + control_dy,
                }
                current_x = control["x_twips"] + anchor_dx
                current_y = control["y_twips"] + anchor_dy
                edge = {
                    "kind": "curved",
                    "start": start,
                    "control": control,
                    "end": {"x_twips": current_x, "y_twips": current_y},
                }

            for side, style_index in (
                ("fill0", active_fill0), ("fill1", active_fill1)
            ):
                fill = bitmap_fill_by_index.get(style_index)
                if fill is None:
                    continue
                usage = usage_by_index.setdefault(style_index, {
                    "global_fill_index": style_index,
                    "style_table_index": fill["style_table_index"],
                    "fill_index": fill["fill_index"],
                    "edge_count": 0,
                    "straight_edge_count": 0,
                    "curved_edge_count": 0,
                    "edges": [],
                    "edges_truncated": False,
                })
                usage["edge_count"] += 1
                usage[f"{edge['kind']}_edge_count"] += 1
                if len(usage["edges"]) < 4096:
                    usage["edges"].append({**edge, "fill_side": side})
                else:
                    usage["edges_truncated"] = True

            line_style = line_style_by_index.get(active_line_style)
            if line_style is not None:
                line_usage = line_usage_by_index.setdefault(
                    active_line_style,
                    {
                        "global_line_index": active_line_style,
                        "style_table_index": line_style["style_table_index"],
                        "line_index": line_style["line_index"],
                        "width_twips": line_style["width_twips"],
                        "edge_count": 0,
                        "straight_edge_count": 0,
                        "curved_edge_count": 0,
                        "edges": [],
                        "edges_truncated": False,
                    },
                )
                line_usage["edge_count"] += 1
                line_usage[f"{edge['kind']}_edge_count"] += 1
                if len(line_usage["edges"]) < 4096:
                    line_usage["edges"].append(edge)
                else:
                    line_usage["edges_truncated"] = True

    return (
        bitmap_fills,
        list(usage_by_index.values()),
        fill_styles,
        line_styles,
        list(line_usage_by_index.values()),
    )

def _placement_depth(code: int, payload: bytes) -> int | None:
    if code == 4 and len(payload) >= 4:
        return struct.unpack_from("<H", payload, 2)[0]
    if code == 26 and len(payload) >= 3:
        return struct.unpack_from("<H", payload, 1)[0]
    if code == 70 and len(payload) >= 4:
        return struct.unpack_from("<H", payload, 2)[0]
    return None


def _timeline(tags):
    """Capture ordered display-list state at each ShowFrame boundary."""
    display_list = {}
    children, events, frames = [], [], []
    pending_labels = []
    frame_index = 1

    for code, payload, _ in tags:
        placed = _placed_character(code, payload) if code in (4, 26, 70) else None
        if code in (4, 26, 70):
            depth = _placement_depth(code, payload)
            if depth is None:
                continue
            if placed is not None:
                child = {"depth": placed["depth"], "character_id": placed["character_id"]}
                children.append(child)
                display_list[depth] = {
                    **child,
                    "matrix": _placement_matrix(code, payload),
                    "color_transform": _placement_color_transform(code, payload),
                    "updates": [],
                }
                events.append({
                    "type": "place",
                    "frame_index": frame_index,
                    "tag_code": code,
                    **child,
                })
            elif depth in display_list:
                update = {
                    "tag_code": code,
                    "payload_size": len(payload),
                    "flags": payload[0],
                    "flags2": payload[1] if code == 70 and len(payload) > 1 else None,
                    "matrix": _placement_matrix(code, payload),
                    "color_transform": _placement_color_transform(code, payload),
                }
                if update["matrix"] is not None:
                    display_list[depth]["matrix"] = update["matrix"]
                if update["color_transform"] is not None:
                    display_list[depth]["color_transform"] = update["color_transform"]
                display_list[depth]["updates"].append(update)
                events.append({
                    "type": "update",
                    "frame_index": frame_index,
                    "depth": depth,
                    **update,
                })
        elif code == 5 and len(payload) >= 4:
            character_id, depth = struct.unpack_from("<HH", payload, 0)
            current = display_list.get(depth)
            if current is not None and current["character_id"] == character_id:
                del display_list[depth]
            events.append({
                "type": "remove",
                "frame_index": frame_index,
                "tag_code": code,
                "depth": depth,
                "character_id": character_id,
            })
        elif code == 28 and len(payload) >= 2:
            depth = struct.unpack_from("<H", payload, 0)[0]
            display_list.pop(depth, None)
            events.append({
                "type": "remove",
                "frame_index": frame_index,
                "tag_code": code,
                "depth": depth,
            })
        elif code == 43 and payload:
            label, _ = _c_string(payload, 0, len(payload))
            pending_labels.append(label)
            events.append({
                "type": "frame_label",
                "frame_index": frame_index,
                "label": label,
            })
        elif code == 1:
            frames.append({
                "frame_index": frame_index,
                "labels": list(pending_labels),
                "display_list": [
                    {**item, "updates": list(item["updates"])}
                    for _, item in sorted(display_list.items())
                ],
            })
            events.append({"type": "show_frame", "frame_index": frame_index})
            pending_labels.clear()
            frame_index += 1

    if display_list and not frames:
        frames.append({
            "frame_index": frame_index,
            "labels": list(pending_labels),
            "display_list": [
                {**item, "updates": list(item["updates"])}
                for _, item in sorted(display_list.items())
            ],
        })
    return children, frames, events


def _sprite(payload: bytes) -> dict:
    if len(payload) < 4:
        raise GfxParseError("truncated DefineSprite")
    char_id, frames = struct.unpack_from("<HH", payload, 0)
    children, timeline_frames, timeline_events = _timeline(
        list(_nested_tags(payload, 4))
    )
    return {
        "character_id": char_id,
        "frame_count": frames,
        "children": children,
        "timeline_frames": timeline_frames,
        "timeline_events": timeline_events,
    }


def _blips_as_names(source: str) -> list[str]:
    return [
        match.group(2)
        for match in re.finditer(r"\.push\(\s*(['\"])(.*?)\1\s*\)", source, re.DOTALL)
    ]




def _constant_pool(payload: bytes) -> list[str]:
    if len(payload) < 2:
        raise GfxParseError("truncated ActionScript constant pool")
    count = struct.unpack_from("<H", payload, 0)[0]
    pos, values = 2, []
    for _ in range(count):
        value, pos = _c_string(payload, pos, len(payload))
        values.append(value)
    if pos != len(payload):
        raise GfxParseError("unexpected bytes after ActionScript constant pool")
    return values


def _push_action_strings(payload: bytes, pool: list[str]) -> list[str]:
    pos, values = 0, []
    while pos < len(payload):
        value_type = payload[pos]
        pos += 1
        if value_type == 0:
            value, pos = _c_string(payload, pos, len(payload))
            values.append(value)
        elif value_type == 8:
            if pos + 1 > len(payload):
                raise GfxParseError("truncated ActionPush CONSTANT8")
            index = payload[pos]
            pos += 1
            if index < len(pool):
                values.append(pool[index])
        elif value_type == 9:
            if pos + 2 > len(payload):
                raise GfxParseError("truncated ActionPush CONSTANT16")
            index = struct.unpack_from("<H", payload, pos)[0]
            pos += 2
            if index < len(pool):
                values.append(pool[index])
        elif value_type == 1:
            pos += 4
        elif value_type in (2, 3):
            pass
        elif value_type in (4, 5):
            pos += 1
        elif value_type == 6:
            pos += 8
        elif value_type == 7:
            pos += 4
        else:
            raise GfxParseError(f"unknown ActionPush value type {value_type}")
        if pos > len(payload):
            raise GfxParseError("ActionPush value overruns its record")
    return values


def _push_radar_strings(payload: bytes, pool: list[str]) -> list[str]:
    return [
        value for value in _push_action_strings(payload, pool)
        if value.startswith("radar_")
    ]


def _collect_function_strings(
    actions: bytes, inherited_pool: list[str] | None = None, depth: int = 0
) -> tuple[list[str], list[str]]:
    if depth > 16:
        raise GfxParseError("ActionScript function nesting exceeds safety limit")
    pool = list(inherited_pool or [])
    values, constant_values, action_count = [], [], 0
    pos = 0
    while pos < len(actions):
        code = actions[pos]
        pos += 1
        if code == 0:
            break
        if code >= 0x80:
            if pos + 2 > len(actions):
                raise GfxParseError("truncated ActionScript action header")
            length = struct.unpack_from("<H", actions, pos)[0]
            pos += 2
            end = pos + length
            if end > len(actions):
                raise GfxParseError("ActionScript action overruns its block")
            payload = actions[pos:end]
            pos = end
        else:
            payload = b""

        action_count += 1
        if action_count > 100000:
            raise GfxParseError("ActionScript action count exceeds safety limit")

        if code == 0x88:
            pool = _constant_pool(payload)
            constant_values.extend(pool)
        elif code == 0x96:
            values.extend(_push_action_strings(payload, pool))
        elif code in (0x8E, 0x9B):
            body_size = _function_body_header(code, payload)
            body_end = pos + body_size
            if body_end > len(actions):
                raise GfxParseError("ActionScript function body overruns its block")
            nested_values, nested_constants = _collect_function_strings(
                actions[pos:body_end], pool, depth + 1
            )
            values.extend(nested_values)
            constant_values.extend(nested_constants)
            pos = body_end
    return values, constant_values


def _nested_tags(payload: bytes, start: int = 0):
    pos = start
    while pos + 2 <= len(payload):
        offset = pos
        head = struct.unpack_from("<H", payload, pos)[0]
        pos += 2
        code, length = head >> 6, head & 0x3F
        if length == 0x3F:
            if pos + 4 > len(payload):
                raise GfxParseError("truncated nested tag length")
            length = struct.unpack_from("<I", payload, pos)[0]
            pos += 4
        end = pos + length
        if end > len(payload):
            raise GfxParseError(f"nested tag {code} at {offset} overruns its parent")
        yield code, payload[pos:end], offset
        pos = end
        if code == 0:
            return


def _collect_gfx_action_details(parsed_tags):
    action_strings, constant_strings, minimap_functions = set(), set(), []

    def visit(tags):
        for code, payload, _ in tags:
            if code == 12:
                values, constants = _collect_function_strings(payload)
                action_strings.update(values)
                constant_strings.update(constants)
                _, _, nested_constants = _collect_function_details(payload)
                constant_strings.update(nested_constants)
            elif code == 59 and len(payload) >= 2:
                sprite_id = struct.unpack_from("<H", payload, 0)[0]
                actions = payload[2:]
                values, constants = _collect_function_strings(actions)
                action_strings.update(values)
                constant_strings.update(constants)
                functions, _, nested_constants = _collect_function_details(actions)
                constant_strings.update(nested_constants)
                if sprite_id == 1488:
                    minimap_functions.extend(functions)
            elif code == 39 and len(payload) >= 4:
                visit(list(_nested_tags(payload, 4)))

    visit(parsed_tags)
    return action_strings, constant_strings, minimap_functions


def _function_definition_header(
    action_code: int, payload: bytes
) -> tuple[str, list[str], int]:
    pos = 0
    name, pos = _c_string(payload, pos, len(payload))
    if pos + 2 > len(payload):
        raise GfxParseError("truncated ActionDefineFunction parameter count")
    parameter_count = struct.unpack_from("<H", payload, pos)[0]
    pos += 2
    parameters = []
    if action_code == 0x8E:
        if pos + 3 > len(payload):
            raise GfxParseError("truncated ActionDefineFunction2 flags")
        pos += 3
        for _ in range(parameter_count):
            if pos + 1 > len(payload):
                raise GfxParseError("truncated ActionDefineFunction2 parameter")
            pos += 1
            parameter, pos = _c_string(payload, pos, len(payload))
            parameters.append(parameter)
    else:
        for _ in range(parameter_count):
            parameter, pos = _c_string(payload, pos, len(payload))
            parameters.append(parameter)
    if pos + 2 != len(payload):
        raise GfxParseError("invalid ActionScript function header size")
    body_size = struct.unpack_from("<H", payload, pos)[0]
    return name, parameters, body_size


def _collect_function_details(
    actions: bytes, inherited_pool: list[str] | None = None, depth: int = 0
):
    if depth > 16:
        raise GfxParseError("ActionScript function nesting exceeds safety limit")
    pool = list(inherited_pool or [])
    functions, tokens, constants = [], [], []
    pos, action_count = 0, 0
    action_names = {0x4E: "GetMember", 0x4F: "SetMember", 0x52: "CallMethod"}
    while pos < len(actions):
        code = actions[pos]
        pos += 1
        if code == 0:
            break
        if code >= 0x80:
            if pos + 2 > len(actions):
                raise GfxParseError("truncated ActionScript action header")
            length = struct.unpack_from("<H", actions, pos)[0]
            pos += 2
            end = pos + length
            if end > len(actions):
                raise GfxParseError("ActionScript action overruns its block")
            payload = actions[pos:end]
            pos = end
        else:
            payload = b""

        action_count += 1
        if action_count > 100000:
            raise GfxParseError("ActionScript action count exceeds safety limit")

        if code == 0x88:
            pool = _constant_pool(payload)
            constants.extend(pool)
        elif code == 0x96:
            tokens.extend(("push", value) for value in _push_action_strings(payload, pool))
        elif code in action_names:
            tokens.append(("op", action_names[code]))
        elif code in (0x8E, 0x9B):
            name, parameters, body_size = _function_definition_header(code, payload)
            body_end = pos + body_size
            if body_end > len(actions):
                raise GfxParseError("ActionScript function body overruns its block")
            nested_functions, nested_tokens, nested_constants = _collect_function_details(
                actions[pos:body_end], pool, depth + 1
            )
            functions.append({
                "name": name,
                "parameters": parameters,
                "tokens": nested_tokens,
            })
            functions.extend(nested_functions)
            constants.extend(nested_constants)
            pos = body_end
    return functions, tokens, constants


def _contains_action_subsequence(tokens, expected) -> bool:
    if not expected:
        return True
    width = len(expected)
    return any(tokens[index:index + width] == expected
               for index in range(len(tokens) - width + 1))


def _function_body_header(action_code: int, payload: bytes) -> int:
    pos = 0
    _, pos = _c_string(payload, pos, len(payload))
    if pos + 2 > len(payload):
        raise GfxParseError("truncated ActionDefineFunction parameter count")
    parameter_count = struct.unpack_from("<H", payload, pos)[0]
    pos += 2
    if action_code == 0x8E:
        if pos + 3 > len(payload):
            raise GfxParseError("truncated ActionDefineFunction2 flags")
        pos += 3
        for _ in range(parameter_count):
            if pos + 1 > len(payload):
                raise GfxParseError("truncated ActionDefineFunction2 parameter")
            pos += 1
            _, pos = _c_string(payload, pos, len(payload))
    else:
        for _ in range(parameter_count):
            _, pos = _c_string(payload, pos, len(payload))
    if pos + 2 != len(payload):
        raise GfxParseError("invalid ActionScript function header size")
    return struct.unpack_from("<H", payload, pos)[0]


def _collect_function_radar_strings(
    actions: bytes, inherited_pool: list[str] | None = None, depth: int = 0
) -> list[str]:
    if depth > 16:
        raise GfxParseError("ActionScript function nesting exceeds safety limit")
    pool = list(inherited_pool or [])
    pos, values, action_count = 0, [], 0
    while pos < len(actions):
        code = actions[pos]
        pos += 1
        if code == 0:
            break
        if code >= 0x80:
            if pos + 2 > len(actions):
                raise GfxParseError("truncated ActionScript action header")
            length = struct.unpack_from("<H", actions, pos)[0]
            pos += 2
            end = pos + length
            if end > len(actions):
                raise GfxParseError("ActionScript action overruns its block")
            payload = actions[pos:end]
            pos = end
        else:
            payload = b""

        action_count += 1
        if action_count > 100000:
            raise GfxParseError("ActionScript action count exceeds safety limit")

        if code == 0x88:
            pool = _constant_pool(payload)
        elif code == 0x96:
            values.extend(_push_radar_strings(payload, pool))
        elif code in (0x8E, 0x9B):
            body_size = _function_body_header(code, payload)
            body_end = pos + body_size
            if body_end > len(actions):
                raise GfxParseError("ActionScript function body overruns its block")
            values.extend(_collect_function_radar_strings(
                actions[pos:body_end], pool, depth + 1
            ))
            pos = body_end
    return values


def _extract_blips_array_from_gfx(parsed_tags) -> list[str] | None:
    candidates = []
    for code, payload, _ in parsed_tags:
        if code != 59 or len(payload) < 3:
            continue
        action_data = payload[2:]
        if not action_data or action_data[0] != 0x88:
            continue
        pool_length = struct.unpack_from("<H", action_data, 1)[0]
        pool_end = 3 + pool_length
        if pool_end > len(action_data):
            raise GfxParseError("Blips DoInitAction constant pool is truncated")
        pool = _constant_pool(action_data[3:pool_end])
        if not {"Blips", "getListOfBlips", "radar_higher"}.issubset(pool):
            continue
        names = _collect_function_radar_strings(action_data, [])
        if names:
            candidates.append(names)
    if len(candidates) == 1:
        return candidates[0]
    return None


def inspect_gfx_bytes(
    data: bytes,
    *,
    blips_as_source: str | None = None,
    atlas_files: list[str] | None = None,
) -> dict:
    parsed = list(_tags(data))
    counts = Counter(code for code, _, _ in parsed)
    exports, classes, images = [], [], []
    sprites, definitions = {}, {}
    bitmap_fills_by_shape, bitmap_fill_usage_by_shape, shape_fill_styles_by_shape, line_styles_by_shape, line_style_usage_by_shape, shape_fill_errors = {}, {}, {}, {}, {}, {}
    root_timeline_children, root_timeline_frames, root_timeline_events = _timeline(parsed)

    for code, payload, _ in parsed:
        if code == 56:
            exports.extend(_name_table(payload))
        elif code == 76:
            classes.extend(_name_table(payload))
        elif code == 1009:
            images.append(_external_image(payload))
        elif code == 39:
            item = _sprite(payload)
            sprites[item["character_id"]] = item
            definitions[item["character_id"]] = "sprite"
        elif code in (2, 22, 32, 46, 83, 84) and len(payload) >= 2:
            shape_id = struct.unpack_from("<H", payload, 0)[0]
            definitions[shape_id] = "shape"
            try:
                parsed_fills = _shape_bitmap_fills(code, payload)
                if parsed_fills is not None:
                    fills, fill_usage, all_fill_styles, all_line_styles, line_usage = parsed_fills
                    bitmap_fills_by_shape[shape_id] = fills
                    bitmap_fill_usage_by_shape[shape_id] = fill_usage
                    shape_fill_styles_by_shape[shape_id] = all_fill_styles
                    line_styles_by_shape[shape_id] = all_line_styles
                    line_style_usage_by_shape[shape_id] = line_usage
            except GfxParseError as exc:
                shape_fill_errors[shape_id] = str(exc)
        elif code in (6, 20, 21, 35, 36, 90) and len(payload) >= 2:
            definitions[struct.unpack_from("<H", payload, 0)[0]] = "bitmap"

    export_by_name = defaultdict(list)
    for item in exports:
        export_by_name[item["name"]].append(item["character_id"])

    external_images_by_id = {item["texture_id"]: item for item in images}
    for fills in bitmap_fills_by_shape.values():
        for fill in fills:
            bitmap_id = fill["bitmap_character_id"]
            if bitmap_id in external_images_by_id:
                fill["bitmap_resource_kind"] = "external_image"
                fill["external_image"] = external_images_by_id[bitmap_id]
            elif definitions.get(bitmap_id) == "bitmap":
                fill["bitmap_resource_kind"] = "embedded_bitmap"
            else:
                fill["bitmap_resource_kind"] = "unresolved"

    for shape_id, fills in bitmap_fills_by_shape.items():
        fills_by_index = {item["global_fill_index"]: item for item in fills}
        for usage in bitmap_fill_usage_by_shape.get(shape_id, []):
            fill = fills_by_index.get(usage["global_fill_index"])
            if fill is not None:
                _attach_bitmap_fill_uv_usage(fill, usage)

    radar_symbols = []
    for item in exports:
        if not item["name"].startswith("radar_"):
            continue
        entry = {
            "name": item["name"],
            "character_id": item["character_id"],
            "kind": definitions.get(item["character_id"], "external_or_unresolved"),
        }
        if item["character_id"] in sprites:
            entry["children"] = sprites[item["character_id"]]["children"]
        radar_symbols.append(entry)

    blip_names = (
        _blips_as_names(blips_as_source)
        if blips_as_source is not None
        else _extract_blips_array_from_gfx(parsed)
    )
    array = None
    if blip_names:
        occurrences = Counter()
        array = []
        for index, name in enumerate(blip_names):
            occurrences[name] += 1
            array.append({
                "array_index": index,
                "native_sprite_id": index,
                "symbol_name": name,
                "occurrence": occurrences[name],
                "export_character_ids": export_by_name.get(name, []),
            })

    action_strings, action_constant_strings, minimap_functions = _collect_gfx_action_details(parsed)
    action_evidence = action_strings | action_constant_strings
    blip_layer_ids = export_by_name.get("blipLayer", [])
    blip_container_ids = export_by_name.get("blipContainer", [])
    blip_container_contains_layer = any(
        any(child["character_id"] in blip_layer_ids for child in sprites.get(container_id, {}).get("children", []))
        for container_id in blip_container_ids
    )
    minimap_content_mask_references = {
        "CONTENT", "mapMask", "setMask", "SET_MASK", "MINIMAP_MASK"
    }.issubset(action_evidence)
    minimap_mask_evidence = sorted(
        action_evidence & {"CONTENT", "MINIMAP_MASK", "SET_MASK", "mapMask", "setMask"}
    )
    content_mask_assignment = [
        ("push", "TIMELINE"), ("op", "GetMember"),
        ("push", "mapMask"), ("op", "GetMember"),
        ("push", "CONTENT"), ("op", "GetMember"),
        ("push", "setMask"), ("op", "CallMethod"),
    ]
    set_mask_parameter_assignment = [
        ("push", "MINIMAP_MASK"), ("op", "SetMember")
    ]
    minimap_content_mask_assignment_present = any(
        _contains_action_subsequence(function["tokens"], content_mask_assignment)
        for function in minimap_functions
    )
    set_mask_parameter_assignment_present = any(
        function["parameters"] == ["maskMC"] and
        _contains_action_subsequence(function["tokens"], set_mask_parameter_assignment)
        for function in minimap_functions
    )

    atlas_refs = [x for x in images if "blips_texturesheet" in x["file_name"].lower()]
    repo_files = sorted(atlas_files or [])
    referenced = {x["file_name"].lower() for x in atlas_refs}
    tracked = {x.lower() for x in repo_files}
    warnings = [
        "This report does not extract atlas UV rectangles or fully decode the engine-to-Scaleform blip handoff.",
    ]
    if array is None:
        warnings.insert(
            0,
            "A unique Blips.getListOfBlips bytecode array was not found; native sprite IDs cannot be enumerated from this report.",
        )
    if "blips_texturesheet.dds" in referenced and "blips_texturesheet_ng_3.dds" in tracked:
        warnings.append(
            "GFX names blips_texturesheet.dds while the repository contains "
            "blips_texturesheet_ng_3.dds; equivalence is unverified."
        )

    exported_names_by_id = defaultdict(list)
    for item in exports:
        exported_names_by_id[item["character_id"]].append(item["name"])

    direct_shape_parents = defaultdict(list)
    for parent_id, sprite in sprites.items():
        parent_names = exported_names_by_id.get(parent_id, [])
        for child in sprite["children"]:
            if definitions.get(child["character_id"]) == "shape":
                direct_shape_parents[child["character_id"]].append({
                    "parent_sprite_character_id": parent_id,
                    "parent_sprite_export_names": parent_names,
                    "depth": child["depth"],
                })

    def identity_matrix():
        return {
            "scale_x": 1.0,
            "scale_y": 1.0,
            "rotate_skew_0": 0.0,
            "rotate_skew_1": 0.0,
            "translate_x_twips": 0,
            "translate_y_twips": 0,
            "translate_x_pixels": 0.0,
            "translate_y_pixels": 0.0,
        }

    def compose_matrices(parent: dict | None, local: dict | None):
        parent = parent or identity_matrix()
        local = local or identity_matrix()
        pa, pc = parent["scale_x"], parent["rotate_skew_0"]
        pb, pd = parent["rotate_skew_1"], parent["scale_y"]
        la, lc = local["scale_x"], local["rotate_skew_0"]
        lb, ld = local["rotate_skew_1"], local["scale_y"]
        tx = pa * local["translate_x_twips"] + pc * local["translate_y_twips"] + parent["translate_x_twips"]
        ty = pb * local["translate_x_twips"] + pd * local["translate_y_twips"] + parent["translate_y_twips"]
        tx_twips = round(tx)
        ty_twips = round(ty)
        return {
            "scale_x": pa * la + pc * lb,
            "scale_y": pb * lc + pd * ld,
            "rotate_skew_0": pa * lc + pc * ld,
            "rotate_skew_1": pb * la + pd * lb,
            "translate_x_twips": tx_twips,
            "translate_y_twips": ty_twips,
            "translate_x_pixels": tx_twips / 20.0,
            "translate_y_pixels": ty_twips / 20.0,
        }

    def compose_color_transforms(parent: dict | None, local: dict | None):
        """Compose SWF color transforms in parent-then-local display-list order."""
        if parent is None and local is None:
            return None
        channels = ("red", "green", "blue", "alpha")
        identity = {
            "multiply": {name: 1.0 for name in channels},
            "add_terms": {name: 0.0 for name in channels},
            "has_multiply_terms": False,
            "has_add_terms": False,
        }
        parent = parent or identity
        local = local or identity
        multiply, add_terms = {}, {}
        for name in channels:
            parent_multiply = parent["multiply"].get(name, 1.0)
            local_multiply = local["multiply"].get(name, 1.0)
            parent_add = parent["add_terms"].get(name, 0)
            local_add = local["add_terms"].get(name, 0)
            multiply[name] = parent_multiply * local_multiply
            add_terms[name] = parent_multiply * local_add + parent_add
        return {
            "channel_order": list(channels),
            "multiply": multiply,
            "add_terms": add_terms,
            "has_multiply_terms": (
                parent.get("has_multiply_terms", False)
                or local.get("has_multiply_terms", False)
            ),
            "has_add_terms": (
                parent.get("has_add_terms", False)
                or local.get("has_add_terms", False)
            ),
        }

    def shape_paths_from_sprite(
        sprite_id: int,
        path: list[dict],
        ancestors: set[int],
        parent_matrix: dict | None = None,
        parent_color_transform: dict | None = None,
    ):
        """Walk active per-frame DefineSprite display lists without looping on cycles."""
        if sprite_id in ancestors:
            return
        sprite = sprites.get(sprite_id)
        if sprite is None:
            return
        next_ancestors = ancestors | {sprite_id}
        for frame in sprite["timeline_frames"]:
            for child in frame["display_list"]:
                child_id = child["character_id"]
                world_matrix = compose_matrices(parent_matrix, child["matrix"])
                world_color_transform = compose_color_transforms(
                    parent_color_transform, child.get("color_transform")
                )
                step = {
                    "sprite_character_id": sprite_id,
                    "sprite_export_names": exported_names_by_id.get(sprite_id, []),
                    "frame_index": frame["frame_index"],
                    "depth": child["depth"],
                    "character_id": child_id,
                    "character_export_names": exported_names_by_id.get(child_id, []),
                    "character_kind": definitions.get(child_id, "external_or_unresolved"),
                    "updates": child["updates"],
                    "matrix": child["matrix"],
                    "world_matrix": world_matrix,
                    "color_transform": child.get("color_transform"),
                    "world_color_transform": world_color_transform,
                }
                next_path = path + [step]
                if definitions.get(child_id) == "shape":
                    yield next_path
                elif child_id in sprites:
                    yield from shape_paths_from_sprite(
                        child_id, next_path, next_ancestors, world_matrix,
                        world_color_transform
                    )

    root_timeline_nested_paths_by_shape = defaultdict(list)
    root_timeline_direct_shapes_by_id = defaultdict(list)
    for root_frame in root_timeline_frames:
        for child in root_frame["display_list"]:
            child_id = child["character_id"]
            if definitions.get(child_id) == "shape":
                root_timeline_direct_shapes_by_id[child_id].append({
                    "frame_index": root_frame["frame_index"],
                    "depth": child["depth"],
                    "matrix": child["matrix"],
                    "world_matrix": compose_matrices(None, child["matrix"]),
                    "color_transform": child.get("color_transform"),
                    "world_color_transform": compose_color_transforms(
                        None, child.get("color_transform")
                    ),
                })
            elif child_id in sprites:
                root_matrix = compose_matrices(None, child["matrix"])
                root_step = {
                    "root_timeline_frame_index": root_frame["frame_index"],
                    "depth": child["depth"],
                    "character_id": child_id,
                    "character_export_names": exported_names_by_id.get(child_id, []),
                    "matrix": child["matrix"],
                    "world_matrix": root_matrix,
                    "color_transform": child.get("color_transform"),
                    "world_color_transform": compose_color_transforms(
                        None, child.get("color_transform")
                    ),
                }
                root_color_transform = child.get("color_transform")
                for nested_path in shape_paths_from_sprite(
                    child_id, [], set(), root_matrix, root_color_transform
                ):
                    root_timeline_nested_paths_by_shape[
                        nested_path[-1]["character_id"]
                    ].append({
                        "root_timeline_frame_index": root_frame["frame_index"],
                        "root_sprite_character_id": child_id,
                        "root_sprite_export_names": exported_names_by_id.get(child_id, []),
                        "root_placement": root_step,
                        "placement_path": nested_path,
                    })

    nested_paths_by_shape = defaultdict(list)
    for parent_id in sorted(sprites):
        for shape_path in shape_paths_from_sprite(parent_id, [], set()):
            nested_paths_by_shape[shape_path[-1]["character_id"]].append({
                "root_sprite_character_id": parent_id,
                "root_sprite_export_names": exported_names_by_id.get(parent_id, []),
                "placement_path": shape_path,
            })

    shape_inventory = []
    for character_id, kind in sorted(definitions.items()):
        if kind != "shape":
            continue
        nested_paths = nested_paths_by_shape.get(character_id, [])
        root_direct_instances = root_timeline_direct_shapes_by_id.get(character_id, [])
        root_nested_paths = root_timeline_nested_paths_by_shape.get(character_id, [])
        root_usage_observed = bool(root_direct_instances or root_nested_paths)
        shape_inventory.append({
            "character_id": character_id,
            "export_names": exported_names_by_id.get(character_id, []),
            "direct_sprite_instances": direct_shape_parents.get(character_id, []),
            "nested_sprite_paths": nested_paths,
            "fill_styles": shape_fill_styles_by_shape.get(character_id, []),
            "line_styles": line_styles_by_shape.get(character_id, []),
            "line_style_usage": line_style_usage_by_shape.get(character_id, []),
            "bitmap_fills": bitmap_fills_by_shape.get(character_id, []),
            "bitmap_fill_usage": bitmap_fill_usage_by_shape.get(character_id, []),
            "bitmap_fill_parse_error": shape_fill_errors.get(character_id),
            "root_timeline_instances": root_direct_instances,
            "root_timeline_nested_paths": root_nested_paths,
            "root_timeline_usage_observed": root_usage_observed,
            "root_timeline_usage_status": (
                "observed" if root_usage_observed
                else "not_observed_in_parsed_root_timeline"
            ),
        })

    root_timeline_usage_observed_count = sum(
        item["root_timeline_usage_observed"] for item in shape_inventory
    )
    bitmap_fill_uv_mapping_count = sum(
        1
        for shape in shape_inventory
        for usage in shape["bitmap_fill_usage"]
        if "normalized_uv_bounds" in usage
    )
    external_texture_reference_counts = {}
    for fills in bitmap_fills_by_shape.values():
        for fill in fills:
            if fill.get("bitmap_resource_kind") == "external_image":
                texture_id = fill["bitmap_character_id"]
                external_texture_reference_counts[texture_id] = (
                    external_texture_reference_counts.get(texture_id, 0) + 1
                )
    external_texture_usage = [
        {
            "texture_id": texture_id,
            "file_name": external_images_by_id[texture_id]["file_name"],
            "declared_width": external_images_by_id[texture_id]["declared_width"],
            "declared_height": external_images_by_id[texture_id]["declared_height"],
            "bitmap_fill_reference_count": reference_count,
        }
        for texture_id, reference_count in sorted(
            external_texture_reference_counts.items()
        )
    ]
    fill_style_type_counts = {}
    for styles in shape_fill_styles_by_shape.values():
        for style in styles:
            fill_type = style["fill_type"]
            fill_style_type_counts[fill_type] = (
                fill_style_type_counts.get(fill_type, 0) + 1
            )

    return {
        "gfx_version": data[3],
        "file_size": len(data),
        "tag_counts": {str(k): counts[k] for k in sorted(counts)},
        "export_count": len(exports),
        "symbol_class_count": len(classes),
        "radar_symbol_count": len(radar_symbols),
        "radar_symbols": radar_symbols,
        "blip_layer_character_ids": blip_layer_ids,
        "blip_container_character_ids": blip_container_ids,
        "blip_container_contains_blip_layer": blip_container_contains_layer,
        "minimap_content_mask_references_present": minimap_content_mask_references,
        "minimap_content_mask_assignment_present": minimap_content_mask_assignment_present,
        "set_mask_parameter_assignment_present": set_mask_parameter_assignment_present,
        "minimap_content_mask_evidence": minimap_mask_evidence,
        "external_images": images,
        "shape_definition_count": len(shape_inventory),
        "shape_fill_style_count": sum(
            len(items) for items in shape_fill_styles_by_shape.values()
        ),
        "shape_line_style_count": sum(
            len(items) for items in line_styles_by_shape.values()
        ),
        "shape_line_style_usage_count": sum(
            len(items) for items in line_style_usage_by_shape.values()
        ),
        "root_timeline_usage_observed_shape_count": root_timeline_usage_observed_count,
        "shape_definitions_without_root_timeline_usage_observed": (
            len(shape_inventory) - root_timeline_usage_observed_count
        ),
        "shape_inventory": shape_inventory,
        "shape_usage_scope": "root and nested per-frame display-list snapshots, placement updates, removals, frame labels, and nested sprite ancestry are traced; shape definitions are explicitly marked when usage is observed or not observed in the parsed root timeline; local placement matrices are decoded and composed through nested sprite ancestors and root-timeline placements; local SWF color transforms are decoded and composed through nested sprite ancestors and root-timeline placements; shape fill inventories preserve solid RGBA colours, linear/radial/focal gradient matrices and stops, plus bitmap texture IDs and matrices; bitmap fill records also expose per-fill straight/curved edge geometry in local twip coordinates, and inverse-matrix texture-pixel paths with normalized UV bounds where external texture dimensions are known; parent placement transforms are not yet composed into UV paths, mask inheritance and complete renderer-state reconstruction remain unimplemented",
        "root_timeline_character_instances": root_timeline_children,
        "root_timeline_frames": root_timeline_frames,
        "root_timeline_events": root_timeline_events,
        "sprite_timeline_inventory": [
            {
                "character_id": sprite_id,
                "export_names": exported_names_by_id.get(sprite_id, []),
                "declared_frame_count": sprite["frame_count"],
                "timeline_frames": sprite["timeline_frames"],
                "timeline_events": sprite["timeline_events"],
            }
            for sprite_id, sprite in sorted(sprites.items())
        ],
        "blip_atlas_references": atlas_refs,
        "repository_atlas_files": repo_files,
        "unmatched_gfx_atlas_references": sorted(referenced - tracked),
        "unreferenced_repository_atlas_files": sorted(tracked - referenced),
        "blips_as_array": array,
        "native_sprite_id_mapping_established": array is not None,
        "native_sprite_id_mapping_source": (
            "compiled Blips.getListOfBlips ActionScript bytecode"
            if array is not None and blips_as_source is None
            else ("ordered Blips.as source array" if array is not None else None)
        ),
        "bitmap_fill_uv_mapping_count": bitmap_fill_uv_mapping_count,
        "uv_mapping_extracted": bitmap_fill_uv_mapping_count > 0,
        "shape_fill_style_type_counts": fill_style_type_counts,
        "bitmap_fill_external_texture_ids": sorted(
            external_texture_reference_counts
        ),
        "bitmap_fill_external_texture_reference_counts": (
            external_texture_reference_counts
        ),
        "bitmap_fill_external_texture_usage": external_texture_usage,
        "warnings": warnings,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("gfx", type=Path)
    parser.add_argument("--blips-as", type=Path)
    parser.add_argument("--atlas-dir", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    try:
        source = args.blips_as.read_text(encoding="utf-8-sig") if args.blips_as else None
        atlases = (
            [p.name for p in args.atlas_dir.iterdir() if p.is_file() and p.suffix.lower() == ".dds"]
            if args.atlas_dir and args.atlas_dir.is_dir() else []
        )
        report = inspect_gfx_bytes(
            args.gfx.read_bytes(), blips_as_source=source, atlas_files=atlases
        )
    except (OSError, GfxParseError) as error:
        parser.error(str(error))
    output = json.dumps(report, indent=2, ensure_ascii=False) + "\n"
    if args.output:
        args.output.write_text(output, encoding="utf-8")
    else:
        print(output, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
