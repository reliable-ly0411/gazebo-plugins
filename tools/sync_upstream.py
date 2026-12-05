#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
from urllib.error import HTTPError
from urllib.parse import quote, urlencode
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parent.parent
REPO = "gazebosim/gz-sim"
GIT_URL = f"https://github.com/{REPO}.git"
TAG_PATTERN = re.compile(r"gz-sim10_(10)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)")
COMMIT_PATTERN = re.compile(r"[0-9a-f]{40}")
PLUGINS = {"advanced-lift-drag": "src/systems/advanced_lift_drag"}
LOCAL_DOCS = {"README.md"}


def download(url):
    request = Request(url, headers={"User-Agent": "gazebo-plugins-upstream-sync"})
    with urlopen(request, timeout=30) as response:
        return response.read()


def latest_tag():
    output = subprocess.check_output(
        ["git", "ls-remote", "--tags", "--refs", GIT_URL, "refs/tags/gz-sim10_10.*"],
        text=True, timeout=45,
    )
    versions = []
    for line in output.splitlines():
        _, ref = line.split()
        tag = ref.removeprefix("refs/tags/")
        if match := TAG_PATTERN.fullmatch(tag):
            versions.append((tuple(map(int, match.groups())), tag))
    if not versions:
        raise ValueError("No stable Gazebo Sim 10 tags found")
    return max(versions)[1]


def resolve_tag(tag):
    if not TAG_PATTERN.fullmatch(tag):
        raise ValueError(f"Expected a stable gz-sim10 tag, got {tag!r}")
    data = json.loads(download(f"https://api.github.com/repos/{REPO}/commits/{tag}"))
    commit = data["sha"]
    if not COMMIT_PATTERN.fullmatch(commit):
        raise ValueError(f"Unexpected upstream commit ID: {commit!r}")
    return commit


def snapshot(commit, source):
    query = urlencode({"ref": commit})
    url = f"https://api.github.com/repos/{REPO}/contents"
    result = {}

    def visit(directory):
        for entry in json.loads(download(f"{url}/{quote(directory)}?{query}")):
            path = entry["path"]
            relative = PurePosixPath(path).relative_to(source)
            if not relative.parts or ".." in relative.parts:
                raise ValueError(f"Unexpected upstream path: {path!r}")
            if entry["type"] == "dir":
                visit(path)
            elif entry["type"] == "file":
                content = upstream_file(commit, path)
                blob = f"blob {len(content)}\0".encode() + content
                if hashlib.sha1(blob).hexdigest() != entry["sha"]:
                    raise ValueError(f"Git blob does not match upstream metadata: {path}")
                result[str(relative)] = content
            else:
                raise ValueError(f"Unexpected upstream entry type for {path}")

    visit(source)
    if "CMakeLists.txt" not in result:
        raise ValueError(f"Missing upstream CMakeLists.txt in {source}")
    return result


def upstream_file(commit, path):
    return download(f"https://raw.githubusercontent.com/{REPO}/{commit}/{quote(path)}")


def write_snapshot(name, source, tag, commit, check):
    directory = ROOT / "upstream" / name
    files = snapshot(commit, source)
    metadata = {
        "repository": f"https://github.com/{REPO}",
        "tag": tag,
        "commit": commit,
        "path": source,
        "sha256": {path: hashlib.sha256(data).hexdigest()
                   for path, data in sorted(files.items())},
    }
    files["UPSTREAM.json"] = (json.dumps(metadata, indent=2) + "\n").encode()
    files["LICENSE"] = upstream_file(commit, "LICENSE")
    try:
        files["NOTICE"] = upstream_file(commit, "NOTICE")
    except HTTPError as error:
        if error.code != 404:
            raise

    existing = {path.relative_to(directory).as_posix(): path
                for path in directory.rglob("*")
                if path.is_file() and path.relative_to(directory).as_posix() not in LOCAL_DOCS}
    if check:
        if files.keys() != existing.keys() or any(
            existing[path].read_bytes() != data for path, data in files.items()
        ):
            raise ValueError(f"{name} differs from {tag} ({commit})")
    else:
        for path, data in files.items():
            target = directory / path
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        for stale in existing.keys() - files.keys():
            existing[stale].unlink()
    print(f"{name}: {tag} ({commit})")


def main():
    parser = argparse.ArgumentParser(description="Mirror selected Gazebo Sim 10 plugins.")
    parser.add_argument("--tag", help="Stable tag to mirror. Defaults to the newest Sim 10 tag.")
    parser.add_argument("--check", action="store_true", help="Verify the snapshot without writing.")
    args = parser.parse_args()
    tag = args.tag or latest_tag()
    commit = resolve_tag(tag)
    for name, source in PLUGINS.items():
        write_snapshot(name, source, tag, commit, args.check)


if __name__ == "__main__":
    main()
