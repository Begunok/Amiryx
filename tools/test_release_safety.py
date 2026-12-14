"""Regression tests for generated C++ and relocatable macOS dependencies."""
import copy
import json
import os
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile
from html.parser import HTMLParser
from pathlib import Path

from build_manual import build, markup, raw_literal
from macos_bundle_checks import compare_frameworks, dylib_info, read_version, validate_dependencies
from prepare_macos_intel_sdl import RELEASES, fetch, source_key, unpack
from test_macos_install import clean_runtime_environment


class ManualTests(unittest.TestCase):
    def test_cpp_terminators_rejected_before_output(self):
        for lang in ('en', 'ru'):
            for body in (')GUIDE"', 'prefix)GUIDE"; static_assert(false); R"GUIDE(suffix', '```lua\nunfinished'):
                with self.subTest(lang=lang, body=body), tempfile.TemporaryDirectory() as folder:
                    root=Path(folder)
                    for directory in ('src/editor', 'docs/manual', 'docs/en', 'docs/ru'):
                        (root/directory).mkdir(parents=True)
                    header=root/'src/editor/editor_guide_data.h'
                    header.write_text('unchanged')
                    topic={language:dict(title='Title',body='Safe «text»') for language in ('en','ru')}
                    topics=[copy.deepcopy(topic),copy.deepcopy(topic)]
                    topics[-1][lang]['body']=body
                    (root/'docs/manual/topics.json').write_text(json.dumps(topics))
                    with self.assertRaises(ValueError):build(root)
                    self.assertEqual(header.read_text(),'unchanged')
                    self.assertFalse((root/'docs/en/index.html').exists())
        self.assertEqual(raw_literal('Quotes " and \\ and Русский\n)GUIDE'), 'R"GUIDE(Quotes " and \\ and Русский\n)GUIDE)GUIDE"')

    def test_lists_and_code_remain_structured_and_escaped(self):
        class Structure(HTMLParser):
            stack=[]
            def handle_starttag(self,tag,attrs):
                if tag=='li':assert self.stack[-1]=='ul'
                self.stack.append(tag)
            def handle_endtag(self,tag):
                assert self.stack.pop()==tag
        rendered=markup('- one\n- <two>\n\nParagraph\n### Heading\n- three\n```lua\nprint("<tag>")\n```')
        parser=Structure();parser.feed(rendered);self.assertEqual(parser.stack,[])
        self.assertIn('&lt;two&gt;',rendered);self.assertIn('&lt;tag&gt;',rendered)
        self.assertEqual(rendered.count('<li>'),3)


class MacSdlTests(unittest.TestCase):
    def test_bad_release_digest_stops_before_extraction(self):
        with tempfile.TemporaryDirectory() as folder:
            for url, digest in RELEASES:
                archive = Path(folder) / url.rsplit('/', 1)[1]
                archive.write_bytes(b'wrong release')
                with self.assertRaisesRegex(ValueError, 'SHA256 mismatch'):
                    unpack(archive, digest, Path(folder))

    def test_installed_editor_does_not_inherit_lookup_paths(self):
        contaminated = dict(DYLD_LIBRARY_PATH='/opt/homebrew/lib', PATH='/usr/local/bin',
                            DYLD_FALLBACK_FRAMEWORK_PATH='/outside', AMIRYX_MAC_SDL_PREFIX='/ci/sdl')
        with patch.dict(os.environ, contaminated, clear=True):
            self.assertEqual(clean_runtime_environment(), dict(PATH='/usr/bin:/bin:/usr/sbin:/sbin'))

    def test_restored_bytes_are_not_trusted(self):
        with tempfile.TemporaryDirectory() as folder:
            cache = Path(folder)
            (cache / RELEASES[0][0].rsplit('/', 1)[1]).write_bytes(b"not the pinned release")
            with self.assertRaisesRegex(ValueError, 'SHA256 mismatch'):
                fetch(cache / 'src', cache)
            self.assertFalse((cache / 'src').exists())

    def test_key_is_order_independent_and_tracks_toolchain(self):
        meta = dict(image="image", os="24H241", arch="x86_64", clang="17", sdk="15.5",
                    xcode="16.4", cmake="4.4.3", pkgconf="3.0.6", target="15.0")
        key = source_key(meta)
        self.assertEqual(key, source_key(dict(reversed(list(meta.items())))))
        for field in meta:
            self.assertNotEqual(key, source_key({**meta, field: "changed"}))

    def test_pair_needs_both_names_install_ids_and_versions(self):
        commands = """Load command 4
          cmd LC_ID_DYLIB
         name @loader_path/libSDL3.dylib (offset 24)
      current version 401.22.0
compatibility version 401.0.0
Load command 5
          cmd LC_LOAD_DYLIB
         name /usr/lib/libSystem.B.dylib (offset 24)
      current version 1351.0.0
compatibility version 1.0.0
"""
        sdl3 = dylib_info(commands)
        self.assertEqual(sdl3, ('@loader_path/libSDL3.dylib', '401.0.0', '401.22.0'))
        with self.assertRaises(ValueError):
            dylib_info(commands.replace('LC_ID_DYLIB', 'LC_LOAD_DYLIB'))
        arm = {'liblua.dylib': ('@executable_path/../Frameworks/liblua.dylib', '5.4.0', '5.4.9'),
               'libSDL3.dylib': sdl3, 'libSDL2-2.0.0.dylib':
               ('@executable_path/../Frameworks/libSDL2-2.0.0.dylib', '3201.0.0', '3201.74.0')}
        compare_frameworks(arm, dict(arm))
        for changed in [{}, dict(arm, extra=sdl3)]:
            with self.assertRaises(ValueError):
                compare_frameworks(arm, changed)
        for name in arm:
            for index in range(3):
                values = list(arm[name])
                values[index] = 'unexpected'
                changed = dict(arm)
                changed[name] = tuple(values)
                with self.assertRaises(ValueError):
                    compare_frameworks(changed, arm)
                with self.assertRaises(ValueError):
                    compare_frameworks(changed, changed)


class MacDependencies(unittest.TestCase):
    def setUp(self):
        self.folder=tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.app=Path(self.folder.name)/'Amiryx.app'
        self.native=self.app/'Contents/MacOS/Amiryx'
        self.library=self.app/'Contents/Frameworks/lib sample.dylib'
        for path in (self.native,self.library):path.parent.mkdir(parents=True,exist_ok=True);path.touch()

    def check(self,dependency,commands='',native=None):
        validate_dependencies(native or self.native,self.app,f'native:\n\t{dependency} (compatibility version 1.0.0, current version 1.0.0)\n',commands)

    def test_external_absolute_and_relative_paths_rejected(self):
        for path in ('/opt/homebrew/lib/a.dylib','/usr/local/lib/a.dylib','/opt/local/lib/a.dylib',
                     '/Users/alice/lib a.dylib','/tmp/a.dylib','/private/tmp/a.dylib','/other/a.dylib',
                     '/usr/lib/../../tmp/a.dylib','relative.dylib','@loader_path/../../../escape.dylib'):
            with self.subTest(path=path),self.assertRaises(ValueError):self.check(path)

    def test_system_and_actual_bundle_dependencies_allowed(self):
        for path in ('/usr/lib/libSystem.B.dylib','/System/Library/Frameworks/Cocoa.framework/Versions/A/Cocoa',
                     '@loader_path/../Frameworks/lib sample.dylib','@executable_path/../Frameworks/lib sample.dylib'):
            self.check(path)
        commands='cmd LC_RPATH\n cmdsize 40\n path @loader_path/../Frameworks (offset 12)\n'
        self.check('@rpath/lib sample.dylib',commands)
        with self.assertRaises(ValueError):self.check('@rpath/missing.dylib',commands)
        with self.assertRaises(ValueError):self.check('/usr/lib/libSystem.B.dylib',commands.replace('@loader_path/../Frameworks','/tmp'))

    def test_dylib_identity_is_not_a_dependency(self):
        self.check('@rpath/lib sample.dylib','cmd LC_ID_DYLIB\n name @rpath/lib sample.dylib (offset 24)',self.library)

    def test_secondary_executable_paths_resolve_from_itself(self):
        worker=self.app/'Contents/Helpers/helper'
        worker.parent.mkdir(parents=True);worker.touch()
        library=worker.parent/'libhelper.dylib';library.touch()
        libraries='worker:\n @executable_path/libhelper.dylib (compatibility version 1.0.0)'
        validate_dependencies(worker,self.app,libraries,'',executable_path=worker)
        with self.assertRaises(ValueError):validate_dependencies(worker,self.app,libraries,'')

    def test_later_safe_rpath_cannot_hide_earlier_external_candidate(self):
        (self.app/'escape.dylib').touch()
        commands='cmd LC_RPATH\n path @loader_path/../.. (offset 12)\ncmd LC_RPATH\n path @loader_path/../Frameworks (offset 12)'
        with self.assertRaises(ValueError):self.check('@rpath/../../escape.dylib',commands)

    def test_version_errors_are_explicit(self):
        self.assertEqual(read_version('#define LUNORYX_VERSION "1.3.1"\n'),'1.3.1')
        for text in ('','#define OTHER "1.3.1"','#define LUNORYX_VERSION "bad"'):
            with self.assertRaises(ValueError):read_version(text)


class WindowsPackagingTests(unittest.TestCase):
    def test_native_package_does_not_copy_legacy_runtime(self):
        repository=Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            artifact=root/'input with spaces';artifact.mkdir()
            binary=bytearray(256)
            binary[:2]=b'MZ'
            struct.pack_into('<I',binary,0x3c,64)
            binary[64:68]=b'PE\0\0'
            struct.pack_into('<H',binary,68,0x8664)
            struct.pack_into('<H',binary,64+24+68,2)
            (artifact/'engine.exe').write_bytes(binary)
            for name in ('examples','docs','assets','licenses','Runtime'):
                (artifact/name).mkdir()
                (artifact/name/'fixture.txt').write_text(name)
            output=root/'output'
            subprocess.run([sys.executable,'tools/package_release.py',
                            '--artifact-dir',str(artifact),'--output-dir',str(output)],
                           cwd=repository,check=True,capture_output=True)
            with zipfile.ZipFile(output/'Amiryx-windows-x64.zip') as archive:
                self.assertEqual(archive.read('Amiryx/Amiryx.exe'),binary)
                self.assertFalse(any(name.startswith('Amiryx/Runtime/') for name in archive.namelist()))
                inventory=json.loads(archive.read('Amiryx/SBOM.cdx.json'))
                self.assertFalse(any(c.get('purl','').startswith('pkg:nuget/') for c in inventory['components']))


if __name__=='__main__':unittest.main()
