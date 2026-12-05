import hashlib
import json
from pathlib import Path
import stat
import sys
import tempfile
import unittest
from unittest import mock
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import sdk


class SDKTest(unittest.TestCase):
    def fixture(self, root):
        repo, source = root / "repo", root / "sdk"
        repo.mkdir()
        source.mkdir()
        metadata = {"version": "v0.1.0-preview.1", "repository": sdk.REPOSITORY,
                    "platform": "windows-x64", "abi_version": 1,
                    "production_security_release": False}
        (repo / "sdk-release.json").write_bytes(sdk.json_bytes(metadata))
        (repo / "README.md").write_text("Offline overview", encoding="utf-8")
        (repo / "docs").mkdir()
        (repo / "docs/guide.md").write_text("Development guide", encoding="utf-8")
        (repo / "docs/images").mkdir()
        (repo / "docs/images/native.jpg").write_bytes(b"jpeg-fixture")
        (repo / "docs/images/native.png").write_bytes(b"png-fixture")
        (repo / "include").mkdir()
        (repo / "include/radium_views.h").write_text("C header", encoding="utf-8")
        names = ["runtime/radium.dll", "runtime/icudtl.dat", "lib/radium_embed_sandbox.lib",
                 "lib/radium_embed_rust.lib", "include/radium_views.h", "client/radium_embed_client.cc",
                 "cmake/RadiumBinaryConfig.cmake", "licenses/CHROMIUM_LICENSE",
                 "licenses/CHROMIUM_THIRD_PARTY.html"]
        for name in names:
            path = source / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(b"C header" if name.endswith(".h") else b"fixture data")
        manifest = {"abi_version": 1, "platform": "windows-x64", "production_security_release": False,
                    "files": {name: sdk.entry(source / name) for name in names}}
        (source / "manifest.json").write_bytes(sdk.json_bytes(manifest))
        return repo, source

    def test_pack_offline_install_and_reproducibility(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            repo, source = self.fixture(root)
            with mock.patch.object(sdk, "ROOT", repo):
                first = sdk.pack(source, root / "one", "v0.1.0-preview.1")
                second = sdk.pack(source, root / "two", "v0.1.0-preview.1")
                self.assertEqual(sdk.entry(first), sdk.entry(second))
                checksum = first.with_name(first.name + ".sha256")
                sdk.install(root / "installed", "v0.1.0-preview.1", first, checksum)
                result = sdk.verify_directory(root / "installed")
                self.assertIn("docs/guide.md", result["files"])
                self.assertIn("docs/images/native.jpg", result["files"])
                self.assertIn("docs/images/native.png", result["files"])
                self.assertEqual((root / "installed/docs/images/native.jpg").read_bytes(), b"jpeg-fixture")
                self.assertEqual((root / "installed/docs/images/native.png").read_bytes(), b"png-fixture")
                self.assertIn("release-info.json", result["files"])
                self.assertEqual((root / "installed/runtime/radium.dll").read_bytes(), b"fixture data")
                with self.assertRaisesRegex(ValueError, "overwrite"):
                    sdk.pack(source, root / "one", "v0.1.0-preview.1")
                with self.assertRaisesRegex(ValueError, "exists"):
                    sdk.install(root / "installed", "v0.1.0-preview.1", first, checksum)

    def test_unlisted_private_files_and_modified_files_are_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            repo, source = self.fixture(Path(temporary))
            (source / "private-token.txt").write_text("not-a-real-token")
            with self.assertRaisesRegex(ValueError, "unlisted"):
                sdk.verify_directory(source, "manifest.json")
            (source / "private-token.txt").unlink()
            (source / "runtime/radium.dll").write_bytes(b"modified")
            with self.assertRaisesRegex(ValueError, "mismatch"):
                sdk.verify_directory(source, "manifest.json")

    def test_paths_and_versions(self):
        for name in ["../escape", "/absolute", "C:/x", "a\\b", "a//b", "./x", "NUL.txt", "x/CON", "bad. "]:
            with self.subTest(name=name), self.assertRaises(ValueError):
                sdk.safe_name(name)
        for tag in ["latest", "../v1", "v1", "v1.0.0/other", "v1.0.0?bad"]:
            with self.subTest(tag=tag), self.assertRaises(ValueError):
                sdk.version(tag)
        self.assertEqual(sdk.asset_name("v0.1.0-preview.1"), "ALLUI-SDK-v0.1.0-preview.1-windows-x64.zip")

    def test_checksum_and_version_mismatch_leave_no_install(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            repo, source = self.fixture(root)
            with mock.patch.object(sdk, "ROOT", repo):
                archive = sdk.pack(source, root / "out", "v0.1.0-preview.1")
            checksum = archive.with_name(archive.name + ".sha256")
            with self.assertRaisesRegex(ValueError, "metadata mismatch"):
                sdk.install(root / "wrong-version", "v0.1.0-preview.2", archive, checksum)
            self.assertFalse((root / "wrong-version").exists())
            checksum.write_text("0" * 64 + "  " + archive.name)
            with self.assertRaisesRegex(ValueError, "SHA256"):
                sdk.install(root / "bad-hash", "v0.1.0-preview.1", archive, checksum)
            self.assertFalse((root / "bad-hash").exists())

    def test_duplicate_symlink_and_traversal_archives_are_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            for label, names in [("traversal", ["../escape"]), ("duplicate", ["A", "a"])]:
                archive = root / (label + ".zip")
                with zipfile.ZipFile(archive, "w") as package:
                    for name in names:
                        package.writestr(name, b"data")
                with self.assertRaises(ValueError):
                    sdk.verify_archive(archive, "v0.1.0-preview.1")
            archive = root / "link.zip"
            with zipfile.ZipFile(archive, "w") as package:
                item = zipfile.ZipInfo("link")
                item.external_attr = (stat.S_IFLNK | 0o777) << 16
                package.writestr(item, b"target")
            with self.assertRaisesRegex(ValueError, "Non-file"):
                sdk.verify_archive(archive, "v0.1.0-preview.1")

    def test_network_install_uses_pinned_https_urls(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            repo, source = self.fixture(root)
            with mock.patch.object(sdk, "ROOT", repo):
                archive = sdk.pack(source, root / "out", "v0.1.0-preview.1")
            urls = []
            def fetch(url, destination):
                urls.append(url)
                incoming = archive.with_name(archive.name + ".sha256") if url.endswith(".sha256") else archive
                destination.write_bytes(incoming.read_bytes())
            with mock.patch.object(sdk, "fetch", side_effect=fetch):
                sdk.install(root / "downloaded", "v0.1.0-preview.1")
            self.assertEqual(len(urls), 2)
            self.assertTrue(all(url.startswith("https://github.com/xiaonaiquan/ALLUI/releases/download/v0.1.0-preview.1/") for url in urls))


if __name__ == "__main__":
    unittest.main()
