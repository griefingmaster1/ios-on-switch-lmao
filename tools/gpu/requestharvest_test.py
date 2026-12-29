"""requestharvest.py over a request log laid out as compiler_log.cpp and compile_request.cpp write one."""

import struct
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import logharvest
import requestharvest

METAL = Path(__file__).resolve().parents[2] / 'drivers/TegraGM20BMetal'
BUILD = '24B119'
RB = '/System/Library/PrivateFrameworks/RenderBox.framework/default.metallib'
CA = '/System/Library/Frameworks/QuartzCore.framework/default.metallib'
HEAD = 'samples=1 topo=0 ds=0/0 c0=80:15:0:1:0:0:1:0:0 '
COLOR = f'{HEAD} | v primitive__vertex  | f primitive_color_fragment #0:36:4501 | l RenderBox'
COPY = f'{HEAD} | v std_vert1_lph  | f inplace_copy_lph'
LABEL = 'com.apple.coreanimation.PBGRAXm_TipcA2Xhf_Isrc'
CORPUS = [f'R ok=1 label={LABEL} os={BUILD} {HEAD.rstrip()} | v std_vert1_lph  | f inplace_copy_lph  | ']
AIR = 'ab' * 32
KERNEL = f'kernel | {AIR} |  | max=0 tgm=0 | tg=8,8,1 | tgmem= | tex=0:80:2:1:1:02030405 | smp='


def text(value: str) -> bytes:
    return struct.pack('<I', len(value)) + value.encode()


def request(kind: int, key: str, stages: list[tuple[str, str]], path: str, form: int = 0) -> bytes:
    out = requestharvest.REQUEST_MAGIC + struct.pack('<QBB', 7, kind, form) + text(key)
    out += bytes(requestharvest.FIELDS_BYTES) + struct.pack('<I', len(stages))
    for tag, function in stages:
        out += text(tag) + text(function) + text('') + text(function) + struct.pack('<BI', 0, 0) + text('')
    system = path.startswith('/System/')
    out += struct.pack('<I', 1) + text(path) + struct.pack('<B', system)
    return out + text('' if system else 'MTLB') + struct.pack('<Q', 0) + bytes(16)


def log(*bodies: bytes) -> bytes:
    head = requestharvest.LOG_MAGIC.ljust(requestharvest.LOG_HEADER_BYTES, b'\0')
    return head + b''.join(struct.pack('<II', len(b), requestharvest.RECORD_MARK) + b for b in bodies)


def render(key: str, path: str, form: int = 0) -> bytes:
    vertex, fragment = (part.split()[1] for part in key.split(' | ')[1:3])
    return request(requestharvest.RENDER, key, [('v', vertex), ('f', fragment)], path, form)


class RequestHarvestTest(unittest.TestCase):
    def harvest(self, *bodies: bytes, corpus: list[str] = CORPUS) -> tuple[list[str], requestharvest.Report]:
        return requestharvest.harvest([log(*bodies)], corpus, BUILD, Path('/nonexistent'))

    def test_a_framework_state_becomes_a_line_that_gives_back_its_key_once(self):
        bodies = render(COLOR, RB), render(COLOR, RB, form=1)
        new, report = self.harvest(*bodies)
        self.assertEqual([logharvest.make_pack.state_key(line) for line in new], [COLOR])
        self.assertIn(f'lib={RB}', new[0])
        self.assertEqual(report.added['RenderBox'], 1)
        self.assertEqual(self.harvest(*bodies, corpus=CORPUS + new)[0], [])

    def test_a_core_animation_variant_takes_its_states_label_from_the_corpus(self):
        new, _ = self.harvest(render(COPY + ' | wtex=3:71', CA))
        self.assertEqual(len(new), 1)
        self.assertIn(f'label={LABEL} ', new[0])

    def test_a_core_animation_state_of_no_known_label_is_left_out_by_its_key(self):
        key = COPY.replace('c0=80', 'c0=81')
        new, report = self.harvest(render(key, CA))
        self.assertEqual((new, report.keys), ([], [key]))

    def test_a_kernel_becomes_a_dispatch_line(self):
        new, _ = self.harvest(request(requestharvest.KERNEL, KERNEL, [('k', 'blur')], CA))
        self.assertEqual(len(new), 1)
        self.assertTrue(new[0].startswith('D ok=1 tg=8,8,1 '))
        self.assertIn(f'| k blur lib={CA}', new[0])

    def test_an_apps_own_shader_is_left_out(self):
        new, report = self.harvest(render(COLOR, '/Applications/SwitchHWTest.app/default.metallib'))
        self.assertEqual((new, report.left.total(), report.keys), ([], 1, []))

    def test_a_torn_tail_ends_the_log(self):
        whole = log(render(COLOR, RB), render(COPY, CA))
        self.assertEqual(len(list(requestharvest.requests(whole))), 2)
        self.assertEqual(len(list(requestharvest.requests(whole[:-1]))), 1)

    def test_another_layout_is_refused(self):
        with self.assertRaises(ValueError):
            list(requestharvest.requests(b'SWCLOG03' + bytes(64)))
        _, report = self.harvest(b'SWCREQ09' + render(COLOR, RB)[8:])
        self.assertEqual(report.left.total(), 1)

    def test_the_layouts_are_the_drivers(self):
        for path, magic in (
            ('compile_request.cpp', requestharvest.REQUEST_MAGIC),
            ('compiler/compiler_log.cpp', requestharvest.LOG_MAGIC),
        ):
            self.assertIn(', '.join(f"'{c}'" for c in magic.decode()), (METAL / path).read_text(), path)

    def test_a_dry_run_leaves_the_corpus_as_it_was(self):
        with tempfile.TemporaryDirectory() as scratch:
            corpus, requests = Path(scratch) / 'corpus.log', Path(scratch) / 'shader-requests'
            corpus.write_text('\n'.join(CORPUS) + '\n')
            requests.write_bytes(log(render(COLOR, RB)))
            args = [str(requests), '--build', BUILD, '--corpus', str(corpus)]
            requestharvest.main([*args, '--dry-run'])
            self.assertEqual(corpus.read_text().splitlines(), CORPUS)
            requestharvest.main(args)
            self.assertEqual(len(corpus.read_text().splitlines()), 2)


if __name__ == '__main__':
    unittest.main()
