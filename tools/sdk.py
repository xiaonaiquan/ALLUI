#!/usr/bin/env python3
"""Build, verify and download a versioned ALLUI SDK without engine sources."""

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
REPOSITORY = "xiaonaiquan/ALLUI"
MAX_BYTES = 2 * 1024 ** 3
VERSION = re.compile(r"v[0-9]+\.[0-9]+\.[0-9]+(?:-[A-Za-z0-9]+(?:[.-][A-Za-z0-9]+)*)?\Z")


def version(value):
    if not VERSION.fullmatch(value):
        raise ValueError("Invalid version tag: " + value)
    return value


def asset_name(tag):
    return "ALLUI-SDK-%s-windows-x64.zip" % version(tag)


def safe_name(name):
    path = PurePosixPath(name)
    if (not name or path.is_absolute() or str(path) != name or
            any(c in name for c in "\\:\x00") or ".." in path.parts or
            any(part.endswith((".", " ")) for part in path.parts)):
        raise ValueError("Unsafe package path: " + repr(name))
    for part in path.parts:
        stem = part.split(".")[0].upper()
        if stem in {"CON", "PRN", "AUX", "NUL", *("COM%d" % i for i in range(1, 10)),
                    *("LPT%d" % i for i in range(1, 10))}:
            raise ValueError("Reserved Windows path: " + name)
    return name


def digest(stream):
    return hashlib.file_digest(stream, "sha256").hexdigest()


def entry(path):
    with path.open("rb") as stream:
        return {"size": path.stat().st_size, "sha256": digest(stream)}


def json_bytes(value):
    return (json.dumps(value, ensure_ascii=False, indent=2) + "\n").encode("utf-8")


def check_entries(files):
    if not isinstance(files, dict) or not files:
        raise ValueError("Empty or invalid manifest")
    folded = set()
    total = 0
    for name, info in files.items():
        safe_name(name)
        if name.casefold() in folded:
            raise ValueError("Case-insensitive duplicate path: " + name)
        folded.add(name.casefold())
        if (not isinstance(info, dict) or not isinstance(info.get("size"), int) or
                info["size"] < 0 or not re.fullmatch(r"[0-9a-f]{64}", info.get("sha256", ""))):
            raise ValueError("Invalid manifest entry: " + name)
        total += info["size"]
    if total > MAX_BYTES:
        raise ValueError("Package exceeds 2 GiB unpacked size limit")


def all_files(directory):
    if directory.is_symlink():
        raise ValueError("SDK root must not be a symlink")
    found = {}
    for path in directory.rglob("*"):
        if path.is_symlink():
            raise ValueError("Links are not allowed: " + str(path))
        if path.is_file():
            found[safe_name(path.relative_to(directory).as_posix())] = path
    return found


def verify_directory(directory, manifest_name="package-manifest.json"):
    directory = Path(directory)
    manifest = json.loads((directory / manifest_name).read_text(encoding="utf-8"))
    files = manifest.get("files")
    check_entries(files)
    actual = all_files(directory)
    if set(actual) != set(files) | {manifest_name}:
        raise ValueError("Directory contains missing or unlisted files")
    for name, expected in files.items():
        if entry(actual[name]) != expected:
            raise ValueError("File size/hash mismatch: " + name)
    return manifest


def verify_archive(archive, tag):
    tag = version(tag)
    with zipfile.ZipFile(archive) as package:
        infos = package.infolist()
        names = [safe_name(info.filename) for info in infos]
        if len(names) != len({name.casefold() for name in names}):
            raise ValueError("Duplicate archive paths")
        if len(names) > 4096 or sum(info.file_size for info in infos) > MAX_BYTES:
            raise ValueError("Oversized archive")
        for info in infos:
            mode = info.external_attr >> 16
            if info.is_dir() or stat.S_ISLNK(mode) or (stat.S_IFMT(mode) not in (0, stat.S_IFREG)):
                raise ValueError("Non-file archive entry: " + info.filename)
        if package.getinfo("package-manifest.json").file_size > 2 * 1024 * 1024:
            raise ValueError("Oversized package manifest")
        if package.getinfo("release-info.json").file_size > 32768:
            raise ValueError("Oversized release metadata")
        manifest = json.loads(package.read("package-manifest.json"))
        files = manifest.get("files")
        check_entries(files)
        if set(names) != set(files) | {"package-manifest.json"}:
            raise ValueError("Archive contains missing or unlisted files")
        for info in infos:
            if info.filename == "package-manifest.json":
                continue
            expected = files[info.filename]
            with package.open(info) as stream:
                if info.file_size != expected["size"] or digest(stream) != expected["sha256"]:
                    raise ValueError("Archive file mismatch: " + info.filename)
        metadata = json.loads(package.read("release-info.json"))
        if (metadata.get("version") != tag or metadata.get("repository") != REPOSITORY or
                metadata.get("platform") != "windows-x64" or metadata.get("abi_version") != 1 or
                metadata.get("production_security_release") is not False):
            raise ValueError("Release metadata mismatch")
        return metadata


def pack(sdk, output, tag):
    sdk, output = Path(sdk), Path(output)
    tag = version(tag)
    metadata = json.loads((ROOT / "sdk-release.json").read_text(encoding="utf-8"))
    if metadata["version"] != tag:
        raise ValueError("Tag must match sdk-release.json")
    upstream = verify_directory(sdk, "manifest.json")
    if (upstream.get("abi_version") != 1 or upstream.get("platform") != "windows-x64" or
            upstream.get("production_security_release") is not False):
        raise ValueError("Unsupported upstream SDK configuration")
    required = {"runtime/radium.dll", "runtime/icudtl.dat", "lib/radium_embed_sandbox.lib",
                "lib/radium_embed_rust.lib", "include/radium_views.h", "client/radium_embed_client.cc",
                "cmake/RadiumBinaryConfig.cmake", "licenses/CHROMIUM_LICENSE",
                "licenses/CHROMIUM_THIRD_PARTY.html"}
    if not required.issubset(upstream["files"]):
        raise ValueError("SDK lacks required engine/development/license files")
    for header in (ROOT / "include").glob("*.h"):
        if header.read_text(encoding="utf-8") != (sdk / "include" / header.name).read_text(encoding="utf-8"):
            raise ValueError("Public header snapshot differs from SDK: " + header.name)
    output.mkdir(parents=True, exist_ok=True)
    archive = output / asset_name(tag)
    checksum = output / (archive.name + ".sha256")
    info_path = output / "release-info.json"
    if any(path.exists() for path in (archive, checksum, info_path)):
        raise ValueError("Refusing to overwrite release assets; use a new directory/version")
    sources = all_files(sdk)
    if {"ALLUI-README.md", "release-info.json", "sdk-release.json", "package-manifest.json"} & set(sources):
        raise ValueError("Upstream SDK collides with reserved release metadata paths")
    for directory, pattern in (("docs", "*.md"), ("docs", "*.jpg"), ("docs", "*.png"),
                               ("tools", "*.py"), ("tests", "*.py")):
        for path in (ROOT / directory).rglob(pattern):
            if path.is_symlink():
                raise ValueError("Release source link is not allowed")
            name = path.relative_to(ROOT).as_posix()
            if name in sources:
                raise ValueError("Upstream SDK collides with release source: " + name)
            sources[name] = path
    sources["ALLUI-README.md"] = ROOT / "README.md"
    generated = {"release-info.json": json_bytes(metadata), "sdk-release.json": json_bytes(metadata)}
    files = {name: entry(path) for name, path in sources.items()}
    files.update({name: {"size": len(data), "sha256": hashlib.sha256(data).hexdigest()}
                  for name, data in generated.items()})
    check_entries(files)
    generated["package-manifest.json"] = json_bytes({"version": tag, "files": files})
    # Fixed ZIP metadata makes equivalent SDK inputs reproducible.
    with tempfile.NamedTemporaryFile(dir=output, suffix=".tmp", delete=False) as stream:
        temporary = Path(stream.name)
    try:
        with zipfile.ZipFile(temporary, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as package:
            for name in sorted(set(sources) | set(generated)):
                item = zipfile.ZipInfo(safe_name(name), date_time=(2026, 1, 1, 0, 0, 0))
                item.compress_type = zipfile.ZIP_DEFLATED
                item.external_attr = (stat.S_IFREG | 0o644) << 16
                with package.open(item, "w", force_zip64=True) as target:
                    if name in generated:
                        target.write(generated[name])
                    else:
                        with sources[name].open("rb") as source:
                            shutil.copyfileobj(source, target, 1024 * 1024)
        verify_archive(temporary, tag)
        temporary.rename(archive)
    finally:
        temporary.unlink(missing_ok=True)
    checksum.write_text(entry(archive)["sha256"] + "  " + archive.name + "\n", encoding="ascii")
    info_path.write_bytes(generated["release-info.json"])
    return archive


def verify_checksum(archive, checksum):
    line = Path(checksum).read_text(encoding="ascii").strip()
    expected = re.fullmatch(r"([0-9a-fA-F]{64})  (.+)", line)
    if not expected or expected[2] != Path(archive).name or entry(Path(archive))["sha256"] != expected[1].lower():
        raise ValueError("ZIP SHA256 mismatch or unexpected checksum filename")


def fetch(url, destination):
    request = urllib.request.Request(url, headers={"User-Agent": "ALLUI-SDK-downloader/1"})
    with urllib.request.urlopen(request, timeout=120) as response, destination.open("wb") as output:
        if not response.geturl().startswith("https://"):
            raise ValueError("Refusing non-HTTPS download redirect")
        total = 0
        while data := response.read(1024 * 1024):
            total += len(data)
            if total > MAX_BYTES:
                raise ValueError("Download exceeds size limit")
            output.write(data)


def install(destination, tag, archive=None, checksum=None):
    tag = version(tag)
    destination = Path(destination).absolute()
    if destination.exists() or destination.is_symlink():
        raise ValueError("Destination exists; choose a new SDK directory")
    if bool(archive) != bool(checksum):
        raise ValueError("Local install requires both --archive and --checksum")
    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="allui-install-", dir=destination.parent) as temporary:
        temporary = Path(temporary)
        if not archive:
            archive = temporary / asset_name(tag)
            checksum = temporary / (archive.name + ".sha256")
            base = "https://github.com/%s/releases/download/%s/" % (REPOSITORY, tag)
            fetch(base + archive.name + ".sha256", checksum)
            fetch(base + archive.name, archive)
        verify_checksum(archive, checksum)
        metadata = verify_archive(archive, tag)
        extracted = temporary / "sdk"
        extracted.mkdir()
        with zipfile.ZipFile(archive) as package:
            # All paths and file types were checked before any extraction.
            for info in package.infolist():
                target = extracted.joinpath(*PurePosixPath(info.filename).parts)
                target.parent.mkdir(parents=True, exist_ok=True)
                with package.open(info) as source, target.open("xb") as output:
                    shutil.copyfileobj(source, output, 1024 * 1024)
        verify_directory(extracted)
        extracted.rename(destination)
        return metadata


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    build = commands.add_parser("pack")
    build.add_argument("--sdk", required=True, type=Path)
    build.add_argument("--output", required=True, type=Path)
    build.add_argument("--version", required=True)
    check = commands.add_parser("verify")
    check.add_argument("--sdk", required=True, type=Path)
    download = commands.add_parser("download")
    download.add_argument("--version", required=True)
    download.add_argument("--destination", required=True, type=Path)
    download.add_argument("--archive", type=Path, help="Offline verification/install")
    download.add_argument("--checksum", type=Path)
    args = parser.parse_args()
    if args.command == "pack":
        print("Created:", pack(args.sdk, args.output, args.version))
    elif args.command == "verify":
        result = verify_directory(args.sdk)
        print("Verified %d package files" % len(result["files"]))
    else:
        result = install(args.destination, args.version, args.archive, args.checksum)
        print("Installed %s at %s" % (result["version"], args.destination))


if __name__ == "__main__":
    main()
