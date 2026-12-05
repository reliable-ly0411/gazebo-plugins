#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import stat
import subprocess
from urllib.parse import quote, urlencode
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parent.parent
MIRROR = ROOT / "upstream" / "advanced-lift-drag"
GAZEBO = "gazebosim/gz-sim"
PX4 = "PX4/PX4-Autopilot"
PX4_MODELS = "PX4/PX4-gazebo-models"
GAZEBO_TAG = re.compile(r"gz-sim10_(10)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)")
PX4_TAG = re.compile(r"v(1)\.(18)\.(0|[1-9][0-9]*)")
COMMIT = re.compile(r"[0-9a-f]{40}")
DEMO = "examples/worlds/advanced_lift_drag_system.sdf"
AVL = "tools/avl_automation"


def download(url):
    request = Request(url, headers={"User-Agent": "gazebo-plugins-upstream-sync"})
    with urlopen(request, timeout=30) as response:
        return response.read()


def github(repo, endpoint, **query):
    url = f"https://api.github.com/repos/{repo}/{endpoint}"
    return json.loads(download(f"{url}?{urlencode(query)}" if query else url))


def latest_tag(repo, pattern, glob):
    output = subprocess.check_output(
        ["git", "ls-remote", "--tags", "--refs", f"https://github.com/{repo}.git",
         f"refs/tags/{glob}"],
        text=True, timeout=45,
    )
    versions = []
    for line in output.splitlines():
        _, ref = line.split()
        tag = ref.removeprefix("refs/tags/")
        if match := pattern.fullmatch(tag):
            versions.append((tuple(map(int, match.groups())), tag))
    if not versions:
        raise ValueError(f"No stable {repo} tags matching {glob}")
    return max(versions)[1]


def validated_commit(commit):
    if not COMMIT.fullmatch(commit):
        raise ValueError(f"Unexpected upstream commit ID: {commit!r}")
    return commit


def resolve_tag(repo, tag, pattern):
    if not pattern.fullmatch(tag):
        raise ValueError(f"Unexpected stable tag for {repo}: {tag!r}")
    return validated_commit(github(repo, f"commits/{tag}")["sha"])


def upstream_file(repo, commit, path):
    return download(f"https://raw.githubusercontent.com/{repo}/{commit}/{quote(path)}")


def load_tree(repo, commit):
    result = github(repo, f"git/trees/{commit}", recursive=1)
    if result["truncated"]:
        raise ValueError(f"Incomplete upstream tree for {repo} at {commit}")
    return {entry["path"]: entry for entry in result["tree"]}


def snapshot(repo, commit, tree, source):
    files = {}
    for path, entry in tree.items():
        if path == source and entry["type"] == "blob":
            relative = PurePosixPath(path).name
        elif path.startswith(source + "/") and entry["type"] != "tree":
            relative = PurePosixPath(path).relative_to(source).as_posix()
        else:
            continue
        if ".." in PurePosixPath(relative).parts or entry["mode"] not in ("100644", "100755"):
            raise ValueError(f"Unexpected upstream entry: {path}")
        data = upstream_file(repo, commit, path)
        blob = f"blob {len(data)}\0".encode() + data
        if hashlib.sha1(blob).hexdigest() != entry["sha"]:
            raise ValueError(f"Git blob does not match upstream metadata: {path}")
        files[relative] = (data, int(entry["mode"], 8) & 0o777)
    if not files:
        raise ValueError(f"No upstream files at {repo}/{source}")
    return files


def write_snapshot(directory, repo, source, commit, tree, provenance, check):
    files = snapshot(repo, commit, tree, source)
    metadata = {
        "repository": f"https://github.com/{repo}",
        **provenance,
        "commit": commit,
        "path": source,
        "sha256": {path: hashlib.sha256(data).hexdigest()
                   for path, (data, _) in sorted(files.items())},
    }
    files["UPSTREAM.json"] = ((json.dumps(metadata, indent=2) + "\n").encode(), 0o644)
    for name in ("LICENSE", "NOTICE"):
        if name in tree:
            files.update(snapshot(repo, commit, tree, name))

    receipt = directory / "UPSTREAM.json"
    previous_sources = json.loads(receipt.read_bytes())["sha256"] if receipt.is_file() else {}
    existing = previous_sources.keys() | {"LICENSE", "NOTICE", "UPSTREAM.json"}
    stale = [directory / name for name in existing - files.keys()
             if (directory / name).is_file()]
    if check:
        if stale or any(
            not (directory / name).is_file()
            or (directory / name).read_bytes() != data
            or bool((directory / name).stat().st_mode & stat.S_IXUSR) != bool(mode & stat.S_IXUSR)
            for name, (data, mode) in files.items()
        ):
            raise ValueError(f"{directory.relative_to(ROOT)} differs from {commit}")
    else:
        for name, (data, mode) in files.items():
            target = directory / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
            target.chmod(mode)
        for path in stale:
            path.unlink()
    print(f"{directory.relative_to(ROOT)}: {commit}")


def main():
    parser = argparse.ArgumentParser(description="Mirror Gazebo Sim 10 and PX4 1.18 aerodynamic resources.")
    parser.add_argument("--tag", help="Stable Gazebo Sim 10 tag. Defaults to the newest on this line.")
    parser.add_argument("--px4-tag", help="Stable PX4 1.18 tag. Defaults to the newest on this line.")
    parser.add_argument("--check", action="store_true", help="Verify the snapshots without writing.")
    args = parser.parse_args()

    gazebo_tag = args.tag or latest_tag(GAZEBO, GAZEBO_TAG, "gz-sim10_10.*")
    gazebo_commit = resolve_tag(GAZEBO, gazebo_tag, GAZEBO_TAG)
    gazebo_tree = load_tree(GAZEBO, gazebo_commit)

    px4_tag = args.px4_tag or latest_tag(PX4, PX4_TAG, "v1.18.*")
    px4_commit = resolve_tag(PX4, px4_tag, PX4_TAG)
    submodule_path = "Tools/simulation/gz"
    model = github(PX4, f"contents/{submodule_path}", ref=px4_commit)
    if model.get("type") != "submodule" or model["submodule_git_url"] != f"https://github.com/{PX4_MODELS}.git":
        raise ValueError(f"Unexpected Gazebo models submodule in {px4_tag}")
    model_commit = validated_commit(model["sha"])
    model_tree = load_tree(PX4_MODELS, model_commit)

    write_snapshot(MIRROR, GAZEBO, "src/systems/advanced_lift_drag",
                   gazebo_commit, gazebo_tree, {"tag": gazebo_tag}, args.check)
    write_snapshot(MIRROR / "examples", GAZEBO, DEMO,
                   gazebo_commit, gazebo_tree, {"tag": gazebo_tag}, args.check)
    write_snapshot(MIRROR / "avl_automation", PX4_MODELS, AVL, model_commit, model_tree, {
        "px4": {
            "repository": f"https://github.com/{PX4}",
            "tag": px4_tag,
            "commit": px4_commit,
            "submodule_path": submodule_path,
        },
    }, args.check)


if __name__ == "__main__":
    main()
