import contextlib
import io
import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import publish
import sdk
import test_sdk


class PublishTest(unittest.TestCase):
    def exercise(self, should_publish, invalid_assets=False, existing=False):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            repo, source = test_sdk.SDKTest().fixture(root)
            assets = root / "assets"
            calls = []
            with mock.patch.object(sdk, "ROOT", repo):
                archive = sdk.pack(source, assets, "v0.1.0-preview.1")
                uploaded = {"tagName": "v0.1.0-preview.1", "assets": [{"name": path.name, "size": path.stat().st_size}
                            for path in assets.iterdir()], "isDraft": True,
                            "isPrerelease": True, "url": "https://github.com/xiaonaiquan/ALLUI/releases/test"}
                if invalid_assets:
                    uploaded["assets"][0]["size"] += 1
                published = False
                def run(command):
                    nonlocal published
                    calls.append(command)
                    value = ""
                    if command[1:3] == ["api", "repos/" + sdk.REPOSITORY]:
                        value = "true"
                    if command[1:3] == ["release", "view"]:
                        value = json.dumps(dict(uploaded, isDraft=not published,
                            url="https://github.com/xiaonaiquan/ALLUI/releases/tag/v0.1.0-preview.1" if published else uploaded["url"]))
                    if command[1:3] == ["release", "edit"]:
                        published = True
                    return SimpleNamespace(stdout=value)
                arguments = ["publish.py", "--version", "v0.1.0-preview.1", "--assets", str(assets)]
                if should_publish:
                    arguments.append("--publish")
                with mock.patch.object(sys, "argv", arguments), mock.patch.object(publish, "gh_program", return_value="gh"), \
                     mock.patch.object(publish, "run", side_effect=run), \
                     mock.patch.object(publish.subprocess, "run", return_value=SimpleNamespace(returncode=0 if existing else 1)), \
                     contextlib.redirect_stdout(io.StringIO()):
                    if invalid_assets or existing:
                        with self.assertRaises(ValueError):
                            publish.main()
                    else:
                        publish.main()
            return calls

    def test_default_is_draft_and_never_public(self):
        calls = self.exercise(False)
        create = next(command for command in calls if command[1:3] == ["release", "create"])
        self.assertIn("--draft", create)
        self.assertIn("--prerelease", create)
        self.assertFalse(any(command[1:3] == ["release", "edit"] for command in calls))

    def test_publish_only_after_uploaded_asset_validation(self):
        calls = self.exercise(True)
        self.assertEqual(calls[-3][1:3], ["release", "view"])
        self.assertEqual(calls[-2][1:3], ["release", "edit"])
        self.assertIn("--draft=false", calls[-2])
        self.assertEqual(calls[-1][1:3], ["release", "view"])
        self.assertIn("tagName,isDraft,isPrerelease,url", calls[-1])

    def test_invalid_upload_and_existing_release_are_not_published(self):
        for calls in [self.exercise(True, invalid_assets=True), self.exercise(True, existing=True)]:
            self.assertFalse(any(command[1:3] == ["release", "edit"] for command in calls))


if __name__ == "__main__":
    unittest.main()
