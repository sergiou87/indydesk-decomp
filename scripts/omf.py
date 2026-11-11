"""Zero-byte Microsoft OMF link declarations; no application code or data."""

import struct


def record(kind, body):
    data = bytes([kind]) + struct.pack("<H", len(body) + 1) + body
    return data + bytes([-sum(data) & 0xff])


def name(text):
    data = text.encode("ascii")
    if len(data) > 255:
        raise ValueError("OMF name exceeds 255 bytes: " + text)
    return bytes([len(data)]) + data


def index(value):
    if not 0 <= value <= 0x7fff:
        raise ValueError("OMF index out of range")
    return bytes([value]) if value < 0x80 else bytes([0x80 | value >> 8, value & 0xff])


def keeper(symbols):
    """External references retain required functions under /PACKFUNCTIONS."""
    output = bytearray(record(0x80, name("keeper")))
    body = b""
    for symbol in symbols:
        entry = name(symbol) + b"\0"
        if len(body) + len(entry) > 1000:
            output.extend(record(0x8c, body))
            body = b""
        body += entry
    if body:
        output.extend(record(0x8c, body))
    output.extend(record(0x8a, b"\0"))
    return bytes(output)


def segment_order(segments):
    """Empty public segment declarations select library segment order."""
    names = [None, ""]
    for segment, cls in segments:
        for text in (segment, cls):
            if text not in names:
                names.append(text)
    output = bytearray(record(0x80, name("segorder")))
    output.extend(record(0x96, b"".join(name(text) for text in names[1:])))
    for segment, cls in segments:
        output.extend(record(
            0x98, b"\x48\0\0" + index(names.index(segment))
            + index(names.index(cls)) + index(1),
        ))
    output.extend(record(0x8a, b"\0"))
    return bytes(output)
