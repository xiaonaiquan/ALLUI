#!/usr/bin/env python3
"""Validate assets, create a draft GitHub prerelease, optionally publish it."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

# Keep a downloaded SDK immutable when importing its companion tool.
sys.dont_write_bytecode = True

import sdk


def gh_program():
    program = shutil.which("gh")
    fallback = Path(os.environ.get("ProgramFiles", "C:/Program Files")) / "GitHub CLI/gh.exe"
    if not program and fallback.is_file():
        program = str(fallback)
    if not program:
        raise ValueError("Install the official GitHub CLI and run gh auth login")
    return program


def run(command):
    return subprocess.run(command, check=True, capture_output=True, text=True, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", required=True)
    parser.add_argument("--assets", required=True, type=Path)
    parser.add_argument("--publish", action="store_true", help="Publish after verifying the uploaded draft")
    args = parser.parse_args()
    tag = sdk.version(args.version)
    archive = args.assets / sdk.asset_name(tag)
    checksum = args.assets / (archive.name + ".sha256")
    info = args.assets / "release-info.json"
    sdk.verify_checksum(archive, checksum)
    metadata = sdk.verify_archive(archive, tag)
    if json.loads(info.read_text(encoding="utf-8")) != metadata:
        raise ValueError("Standalone metadata does not match archive")
    if json.loads((sdk.ROOT / "sdk-release.json").read_text(encoding="utf-8")) != metadata:
        raise ValueError("Repository version configuration differs from archive")
    gh = gh_program()
    run([gh, "auth", "status"])
    permission = run([gh, "api", "repos/" + sdk.REPOSITORY, "--jq", ".permissions.push"]).stdout.strip()
    if permission != "true":
        raise ValueError("Current GitHub account cannot publish to " + sdk.REPOSITORY)
    run([gh, "api", "repos/%s/git/ref/tags/%s" % (sdk.REPOSITORY, tag)])
    existing = subprocess.run([gh, "release", "view", tag, "--repo", sdk.REPOSITORY],
                              capture_output=True, text=True)
    if existing.returncode == 0:
        raise ValueError("Release already exists; refusing to replace an immutable version")
    notes = sdk.ROOT / "docs/releases" / (tag + ".md")
    assets = [archive, checksum, info]
    run([gh, "release", "create", tag, "--repo", sdk.REPOSITORY, "--verify-tag", "--draft",
         "--prerelease", "--title", "ALLUI SDK " + tag, "--notes-file", str(notes),
         *map(str, assets)])
    uploaded = json.loads(run([gh, "release", "view", tag, "--repo", sdk.REPOSITORY,
                               "--json", "assets,isDraft,isPrerelease,url"]).stdout)
    actual = {item["name"]: item["size"] for item in uploaded["assets"]}
    if actual != {path.name: path.stat().st_size for path in assets} or not uploaded["isDraft"] or not uploaded["isPrerelease"]:
        raise ValueError("Draft verification failed; inspect the draft before publishing")
    if args.publish:
        run([gh, "release", "edit", tag, "--repo", sdk.REPOSITORY, "--draft=false", "--prerelease"])
        uploaded = json.loads(run([gh, "release", "view", tag, "--repo", sdk.REPOSITORY,
                                   "--json", "tagName,isDraft,isPrerelease,url"]).stdout)
        if uploaded["isDraft"] or not uploaded["isPrerelease"] or uploaded["tagName"] != tag:
            raise ValueError("Public release confirmation failed; inspect the release state")
    print(uploaded["url"])
    print("Published prerelease" if args.publish else "Draft uploaded; review before publishing")


if __name__ == "__main__":
    main()
