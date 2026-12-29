#!/usr/bin/env python3
"""Add the shaders a device's compiler made, read from its request log, to the precompile corpus.

usage: bazel run //tools/gpu:requestharvest -- <shader-requests>... --build <IPSW build> [--corpus <corpus.log>]
                                                [--dry-run]

A device keeps every request its shader compiler answered in /private/var/Switch/shaders/requests, in release builds
too (drivers/TegraGM20BMetal/compiler/compiler_log.h); //deploy:pull_logs copies it as <out>/shader-requests. Each is a
shader the pack lacked, so the CPU compiled it while its app waited. A corpus line moves that work to the build host.

A request names its functions' libraries and carries the key the runtime looked for (compile_request.cpp, SWCREQ08).
tools/gpu/logharvest.py makes a render state's line of it and tools/gpu/kernelharvest.py a kernel's, with their rules on
what a line can hold. A Core Animation state's request has no label: it takes the one the corpus has for the same
state, and is left out where there is none. An app's own shaders are left out, as the pack holds the system's alone.
"""

import argparse
import re
import struct
import sys
from collections import Counter
from collections.abc import Iterator
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import kernelharvest
import logharvest

LOG_MAGIC, REQUEST_MAGIC = b'SWCLOG02', b'SWCREQ08'
LOG_HEADER_BYTES, RECORD_MARK = 64, 0x51455257
# pipeline_fields.h PipelineFields, all uint64_t: 9 of its own, 7 of the tessellator, 8 colours of 9, 31 attributes of 6
FIELDS_BYTES = 8 * (9 + 7 + 8 * 9 + 31 * 6)
RENDER, KERNEL, FACTS = 0, 1, 2
CORPUS_LABEL = re.compile(r' label=(\S+)')
QUARTZCORE = '/QuartzCore.framework/'
STATE = '0' * 16


@dataclass(frozen=True)
class Stage:
    tag: str
    function: str
    specialized: bool
    library: str  # '': a library the app made or holds


@dataclass(frozen=True)
class Request:
    kind: int
    key: str
    stages: tuple[Stage, ...]


@dataclass
class Report:
    added: Counter = field(default_factory=Counter)
    present: Counter = field(default_factory=Counter)
    left: Counter = field(default_factory=Counter)
    keys: list[str] = field(default_factory=list)  # of the system states left out


class Reader:
    """cache_io.h Reader: little-endian values, and texts headed by their u32 length."""

    def __init__(self, data: bytes) -> None:
        self.data, self.at = data, 0

    def take(self, size: int) -> bytes:
        if size > len(self.data) - self.at:
            raise ValueError('a request cut short')
        self.at += size
        return self.data[self.at - size : self.at]

    def value(self, form: str) -> int:
        return struct.unpack('<' + form, self.take(struct.calcsize('<' + form)))[0]

    def text(self) -> bytes:
        return self.take(self.value('I'))


def requests(data: bytes) -> Iterator[bytes]:
    """Give each request of a log (compiler_log.cpp scan): a head that does not fit ends it."""
    if data[:8] != LOG_MAGIC:
        raise ValueError(f'not a shader request log of layout {LOG_MAGIC.decode()}')
    at = LOG_HEADER_BYTES
    while at + 8 <= len(data):
        size, mark = struct.unpack_from('<II', data, at)
        if mark != RECORD_MARK or size > len(data) - at - 8:
            return
        yield data[at + 8 : at + 8 + size]
        at += 8 + size


def parse(data: bytes) -> Request:
    """Read a request up to its libraries (compile_request.cpp decodeRequest)."""
    r = Reader(data)
    if r.take(8) != REQUEST_MAGIC:
        raise ValueError(f'a request of another layout than {REQUEST_MAGIC.decode()}')
    r.value('Q')  # the stack key
    kind = r.value('B')
    r.value('B')  # its form: a full or barrier form has its state's key
    key = r.text().decode()
    r.take(FIELDS_BYTES)
    stages = []
    for _ in range(r.value('I')):
        tag, function = r.text().decode(), r.text().decode()
        r.text(), r.text()  # its constants, which the key names, and its specialized name
        specialized, library = r.value('B') != 0, r.value('I')
        r.text()  # its function group
        stages.append((tag, function, specialized, library))
    libraries = []
    for _ in range(r.value('I')):
        path, system = r.text().decode(), r.value('B') != 0
        r.text(), r.value('Q')
        libraries.append(path if system else '')
    return Request(kind, key, tuple(Stage(t, f, s, libraries[library]) for t, f, s, library in stages))


def corpus_labels(corpus: list[str]) -> dict[str, str]:
    """Give the Core Animation label the corpus has for each state."""
    labels = {}
    for line in corpus:
        m = CORPUS_LABEL.search(line) if line.startswith('R ') else None
        if m and m[1].startswith(logharvest.CA_LABEL):
            labels.setdefault(logharvest.base_key(logharvest.make_pack.state_key(line)), m[1])
    return labels


def owner(request: Request) -> str:
    """Give the name a request is counted under: its first stage's framework or bundle."""
    m = re.search(r'/([^/]+)\.(?:framework|bundle|appex|app)/', request.stages[0].library)
    return m[1] if m else Path(request.stages[0].library).name


def render_boot(request: Request, labels: dict[str, str]) -> logharvest.Boot:
    """Give the request as the one state of a boot, as logharvest.py reads it from a log."""
    base = logharvest.base_key(logharvest.without_cache_tails(request.key))
    name = owner(request), STATE
    boot = logharvest.Boot(made={name: ('missed', '')}, totals={name: 1})
    boot.parts[name][1] = f'label={labels.get(base, "-")} {request.key}'
    return boot


def kernel_of(request: Request) -> kernelharvest.Kernel | None:
    stage = request.stages[0]
    if request.kind == KERNEL:
        m = kernelharvest.KEY.match(request.key)
        return m and kernelharvest.kernel_of(m, stage.function, m['constants'], stage.library, stage.specialized)
    m = kernelharvest.FACTS_KEY.match(request.key)
    return m and kernelharvest.Kernel(
        function=stage.function,
        air=m['air'],
        constants=m['constants'],
        max=m['max'],
        tgm=m['tgm'],
        tg=kernelharvest.FACTS_ONLY_TG,
        mem='',
        tex='',
        smp='',
        region=False,
        lib=stage.library,
        spec=stage.specialized,
    )


def asked(logs: list[bytes], report: Report) -> list[Request]:
    """Give the logs' requests, one for each key: a state's forms share its key."""
    found = {}
    for data in logs:
        for raw in requests(data):
            try:
                request = parse(raw)
            except ValueError as error:
                report.left['the log', str(error)] += 1
                continue
            found.setdefault((request.kind, request.key), request)
    return list(found.values())


def harvest(logs: list[bytes], corpus: list[str], build: str, precompile: Path) -> tuple[list[str], Report]:
    report, new, kernels = Report(), [], kernelharvest.Boot()
    libraries = logharvest.Libraries(build, corpus, precompile / 'archives' / f'{build}.tsv')
    held, labels = logharvest.in_corpus(corpus, build), corpus_labels(corpus)
    for request in asked(logs, report):
        if request.kind not in (RENDER, KERNEL, FACTS):
            continue
        if not all(stage.library for stage in request.stages):
            report.left['apps', "an app's own shader"] += 1
            continue
        if request.kind != RENDER:
            if kernel := kernel_of(request):
                kernels.kernels.setdefault((owner(request), kernel))
            else:
                report.left[owner(request), 'a kernel key no line holds (a region dispatch)'] += 1
                report.keys.append(request.key)
            continue
        name_libraries(libraries, request)
        before = report.left.total()
        found = logharvest.harvest_boot(render_boot(request, labels), build, libraries, held, report)
        new += found
        if report.left.total() > before:
            report.keys.append(request.key)
    lines, made = kernelharvest.harvest({'requests': kernels}, corpus, build, [])
    for total, part in ((report.added, made.added), (report.present, made.present), (report.left, made.left)):
        total.update(part)
    return new + lines, report


def name_libraries(libraries: logharvest.Libraries, request: Request) -> None:
    """Have `libraries` answer the paths the request names for its own functions."""
    for stage in request.stages:
        if QUARTZCORE in stage.library:
            continue
        libraries.functions[stage.function] = {stage.library}
        if m := logharvest.FRAMEWORK_PATH.fullmatch(' lib=' + stage.library):
            libraries.paths[m[2]] = m[1]


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('logs', nargs='+', type=Path)
    parser.add_argument('--build', required=True, help='the OS build the device ran (a log does not say)')
    parser.add_argument('--corpus', type=Path, default=logharvest.PROJECT / logharvest.PRECOMPILE / 'corpus.log')
    parser.add_argument('--dry-run', action='store_true', help='print the lines instead of adding them')
    args = parser.parse_args(argv)
    new, report = harvest(
        [log.read_bytes() for log in args.logs], args.corpus.read_text().splitlines(), args.build, args.corpus.parent
    )
    for name in sorted(set(report.added) | set(report.present)):
        print(f'{name}: {report.added[name]} added, {report.present[name]} already in the corpus')
    for (name, why), count in sorted(report.left.items()):
        print(f'{name}: {count} left out: {why}')
    for key in report.keys:
        print('left out:', key)
    if args.dry_run:
        print('\n'.join(new))
    elif new:
        with args.corpus.open('a') as f:
            f.write(''.join(line + '\n' for line in new))
    print(f'{args.corpus}: {len(new)} lines {"would be " if args.dry_run else ""}added')
    return 0


if __name__ == '__main__':
    sys.exit(main())
