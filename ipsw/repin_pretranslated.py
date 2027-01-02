#!/usr/bin/env python3
"""Take this Mac's translation of an IPSW kind's user space as the pinned one.

Usage: bazel run //ipsw:repin_pretranslated --config=ios27

The image composer refuses a translation whose trust modules differ from ipsw/pretranslated/<kind>, because the kernel
trusts only those. Run this after a change to what goes into the translation (//translate/arm64e/native's splices or the
translator), then commit ipsw/pins.bzl with ipsw/pretranslated/<kind>.
"""

import argparse
import ast
import hashlib
import os
import sys
from pathlib import Path

# The os role's update list names System files by CDHash, so a new os translation needs a new list too, which
# //translate/arm64e/pretranslate makes from the decrypted image.
FIXED = ('os.trustcache', 'os.updates.json')


def repin(text: str, kind: str, digests: dict[str, str]) -> str:
    """Return pins.bzl's text with the kind's derived pretranslated digests replaced."""
    _, _, table = text.partition('IPSWS = ')
    pins = ast.literal_eval(table)[kind]['derived']['pretranslated']
    for name, digest in digests.items():
        old = f'"{name}": "{pins[name]}"'
        if text.count(old) != 1:
            raise SystemExit(
                f'ipsw/pins.bzl: {name} is pinned {text.count(old)} times with one digest; edit it by hand'
            )
        text = text.replace(old, f'"{name}": "{digest}"')
    return text


def main(argv: list[str] | None = None) -> None:
    """Copy the translation's trust modules and cache list over the pinned ones."""
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--kind', required=True)
    parser.add_argument('files', nargs='+', type=Path)
    args = parser.parse_args(argv)
    workspace = Path(os.environ.get('BUILD_WORKSPACE_DIRECTORY') or sys.exit('run with bazel run'))
    pinned = workspace / 'ipsw/pretranslated' / args.kind
    new = {path.name: path.read_bytes() for path in args.files}
    changed = {name: data for name, data in new.items() if (pinned / name).read_bytes() != data}
    for name in FIXED:
        if name in changed:
            raise SystemExit(f'{name} changed: run //translate/arm64e/pretranslate:translate_tree for the os role')
    if not changed:
        print('the pins already match this translation')
        return
    pins = workspace / 'ipsw/pins.bzl'
    text = repin(pins.read_text(), args.kind, {n: hashlib.sha256(d).hexdigest() for n, d in changed.items()})
    for name, data in changed.items():
        (pinned / name).write_bytes(data)
    pins.write_text(text)
    print('pinned: ' + ', '.join(sorted(changed)))


if __name__ == '__main__':
    main()
