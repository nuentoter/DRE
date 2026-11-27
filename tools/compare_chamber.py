#!/usr/bin/env python3
"""Compare two 8-bit RGB P6 chamber snapshots in stored channel space."""

import argparse
import json
import math
from pathlib import Path


def read_ppm(path):
    with path.open("rb") as file:
        def token():
            while True:
                char = file.read(1)
                if char == b"#":
                    file.readline()
                elif not char or not char.isspace():
                    break
            result = char
            while char and not char.isspace():
                char = file.read(1)
                if char and not char.isspace():
                    result += char
                if len(result) > 16:
                    raise ValueError("PPM header token is too long")
            return result, char

        magic, _ = token()
        if magic != b"P6":
            raise ValueError("expected a binary RGB P6 image")
        width = int(token()[0])
        height = int(token()[0])
        maximum, delimiter = token()
        if maximum != b"255" or not delimiter or not (1 <= width <= 4096 and 1 <= height <= 4096):
            raise ValueError("expected 8-bit channels and dimensions of 1..4096")
        if delimiter == b"\r" and file.peek(1)[:1] == b"\n":
            file.read(1)
        expected = 3 * width * height
        data = file.read(expected + 1)
        if len(data) != expected:
            raise ValueError("pixel payload has an unexpected length")
        return width, height, data


def compare(reference, candidate):
    width, height, a = read_ppm(reference)
    candidate_width, candidate_height, b = read_ppm(candidate)
    if (width, height) != (candidate_width, candidate_height):
        raise ValueError("image dimensions differ")
    maximum = sum_abs = sum_squared = different = 0
    for i in range(0, len(a), 3):
        r = abs(a[i] - b[i])
        g = abs(a[i + 1] - b[i + 1])
        blue = abs(a[i + 2] - b[i + 2])
        error = max(r, g, blue)
        if error:
            different += 1
            maximum = max(maximum, error)
            sum_abs += r + g + blue
            sum_squared += r * r + g * g + blue * blue
    return dict(width=width, height=height, max_channel_error=maximum, different_pixels=different,
                mean_absolute_channel_error=sum_abs / len(a), rms_channel_error=math.sqrt(sum_squared / len(a)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--max-channel-error", type=int, choices=range(256), metavar="0..255", default=0)
    args = parser.parse_args()
    try:
        result = compare(args.reference, args.candidate)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(json.dumps(result))
    return int(result["max_channel_error"] > args.max_channel_error)


if __name__ == "__main__":
    raise SystemExit(main())
