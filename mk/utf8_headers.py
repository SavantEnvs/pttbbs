#!/usr/bin/env python3
"""Copies the headers of the BBS (include/*.h, pttbbs.conf) into a directory
as UTF-8, for C sources that are UTF-8: with the Big5 ones, a macro with a
text would put Big5 into them.

Usage: utf8_headers.py SRCROOT OUTDIR    (then: -I OUTDIR/include)
"""

import glob
import os
import sys

from clang_src import big5_to_big5_c, big5_to_utf8_c


def main() -> int:
    root, out = sys.argv[1:3]
    want = {}
    for path in sorted(glob.glob(os.path.join(root, "include", "*.h"))) + \
            [os.path.join(root, "pttbbs.conf")]:
        with open(path, "rb") as f:
            data = f.read()
        if any(c > 127 for c in data):
            try:
                data.decode("big5-hkscs")
            except UnicodeDecodeError as e:
                sys.stderr.write(f"{path}: error: not Big5: {e}\n")
                return 1
            # The filter takes 0x5c trail bytes escaped, as in the sources.
            data = big5_to_utf8_c(big5_to_big5_c(data))
        want[os.path.relpath(path, root)] = data
    os.makedirs(os.path.join(out, "include"), exist_ok=True)
    for path in glob.glob(os.path.join(out, "include", "*.h")):
        if os.path.relpath(path, out) not in want:
            os.unlink(path)
    for name, data in want.items():
        path = os.path.join(out, name)
        try:
            with open(path, "rb") as f:
                if f.read() == data:
                    continue
        except OSError:
            pass
        with open(path, "wb") as f:
            f.write(data)
    return 0


if __name__ == "__main__":
    sys.exit(main())
