#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Build a versioned Gazebo Jetty bundle from the locked Linux SDK."""

import argparse
import gzip
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parent.parent
RUNTIME_PACKAGES = (
    "libabseil", "libgcc", "libgz-common", "libgz-gui", "libgz-math", "libgz-msgs",
    "libgz-plugin", "libgz-rendering", "libgz-sim", "libgz-transport", "libprotobuf",
    "libstdcxx", "qt6-main", "tinyxml2",
)


def locked_runtime(prefix):
    lock = (ROOT / "pixi.lock").read_text(encoding="utf-8")
    packages = {}
    for name in RUNTIME_PACKAGES:
        filename = rf"{re.escape(name)}-(\d[^/\s-]*)-([^/\s]+)\.conda"
        entries = set(re.findall(r"conda-forge/linux-64/" + filename + r"(?=\s|$)", lock))
        if len(entries) != 1:
            raise ValueError(f"The lockfile must identify a single linux-64 {name} package")
        version, build = entries.pop()
        record = prefix / "conda-meta" / f"{name}-{version}-{build}.json"
        data = json.loads(record.read_text(encoding="utf-8"))
        if (data["name"], data["version"], data["build"]) != (name, version, build):
            raise ValueError(f"{prefix} does not match the lockfile for {name}")
        packages[name] = f"{version} {build}"
    return packages


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prefix", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=ROOT / "dist")
    args = parser.parse_args()
    version = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
    if not re.fullmatch(r"(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-(?:alpha|beta|rc)\.[1-9]\d*)?", version):
        raise ValueError(f"Invalid release version: {version}")
    if git("status", "--porcelain"):
        raise ValueError("Commit the source before building a release bundle.")
    commit = git("rev-parse", "HEAD")
    timestamp = int(git("show", "-s", "--format=%ct", commit))
    prefix = args.prefix.resolve()
    runtime = locked_runtime(prefix)
    stem = f"gazebo-jetty-plugins-{version}-linux-x86_64"
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    archive = output / (stem + ".tar.gz")
    checksum = output / (archive.name + ".sha256")
    if archive.exists() or checksum.exists():
        raise FileExistsError(f"A bundle for {version} already exists in {output}")

    with tempfile.TemporaryDirectory() as temporary:
        work = Path(temporary)
        build = work / "build"
        stage = work / "stage"
        bundle = work / stem
        bundle.mkdir()
        subprocess.run(["cmake", "-S", str(ROOT), "-B", str(build), "-G", "Ninja",
                        "-DCMAKE_BUILD_TYPE=Release", f"-DCMAKE_PREFIX_PATH={prefix}"], check=True)
        subprocess.run(["cmake", "--build", str(build), "--parallel", "2"], check=True)
        subprocess.run(["cmake", "--install", str(build), "--prefix", str(stage)], check=True)
        files = {
            "libEntityContextMenu.so": stage / "tail-orbit/libEntityContextMenu.so",
            "libGazeboZhCn.so": stage / "zh-cn/libGazeboZhCn.so",
            "install.sh": ROOT / "packaging/install.sh",
            "rollback.sh": ROOT / "packaging/rollback.sh",
            "jetty_plugins.py": ROOT / "packaging/jetty_plugins.py",
            "gz-jetty-zh": ROOT / "packaging/gz-jetty-zh",
            "stock-gui.config": ROOT / "packaging/stock-gui.config",
            "plugin.config": ROOT / "plugins/zh-cn/plugin.config",
            "README.md": ROOT / "packaging/README.md",
            "LICENSE": ROOT / "LICENSE",
            "Tail-Orbit.md": ROOT / "plugins/tail-orbit/README.md",
            "Simplified-Chinese.md": ROOT / "plugins/zh-cn/README.md",
            "AdvancedLiftDrag.md": ROOT / "upstream/advanced-lift-drag/README.md",
        }
        for name, source in files.items():
            shutil.copy2(source, bundle / name)
        manifest = {
            "version": version,
            "source_commit": commit,
            "platform": "linux-x86_64",
            "runtime_packages": runtime,
            "sha256": {name: hashlib.sha256((bundle / name).read_bytes()).hexdigest()
                       for name in sorted(files)},
        }
        (bundle / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

        def normalize(entry):
            entry.uid = entry.gid = 0
            entry.uname = entry.gname = ""
            entry.mtime = timestamp
            return entry

        packed = work / archive.name
        with packed.open("wb") as stream, gzip.GzipFile(filename="", fileobj=stream, mtime=timestamp) as zipped:
            with tarfile.open(mode="w", fileobj=zipped) as tar:
                tar.add(bundle, arcname=stem, filter=normalize)

        with archive.open("xb") as stream, packed.open("rb") as source:
            shutil.copyfileobj(source, stream)
        with checksum.open("x", encoding="utf-8") as stream:
            stream.write(f"{hashlib.sha256(archive.read_bytes()).hexdigest()}  {archive.name}\n")
    print(archive)
    print(checksum)


if __name__ == "__main__":
    main()
