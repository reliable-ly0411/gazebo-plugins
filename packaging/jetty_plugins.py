#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Install or remove the prebuilt Gazebo Jetty GUI plugins."""

import argparse
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile

BUNDLE = Path(__file__).resolve().parent
DEFAULT_PREFIX = Path.home() / ".local/opt/gazebo-jetty/.pixi/envs/default"
MENU_PATH = "lib/gz-sim-10/plugins/gui/GzSim/libEntityContextMenu.so"
LAUNCHER_TARGET = "../share/gazebo-plugins/gz-jetty-zh"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8"))


def check_target(prefix, manifest):
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        raise ValueError("This package requires Linux x86-64.")
    if os.geteuid() == 0:
        raise ValueError("Use a user-owned Jetty environment and run without sudo.")
    if not (prefix / "bin/gz").is_file():
        raise ValueError(f"Jetty was not found in {prefix}. Use --prefix to select its Pixi environment.")
    for name, expected in manifest["runtime_packages"].items():
        records = [read_json(path) for path in (prefix / "conda-meta").glob(f"{name}-*.json")]
        actual = [f"{record['version']} {record['build']}"
                  for record in records if record["name"] == name]
        if actual != [expected]:
            raise ValueError(f"{name}: package needs conda-forge {expected}, found {actual or 'none'}.")
    for name, expected in manifest["sha256"].items():
        if digest(BUNDLE / name) != expected:
            raise ValueError(f"Package file checksum mismatch: {name}")
    for name in ("libEntityContextMenu.so", "libGazeboZhCn.so"):
        env = dict(os.environ, LD_LIBRARY_PATH=str(prefix / "lib"))
        check = subprocess.run(
            ["ldd", "-r", str(BUNDLE / name)], env=env, text=True,
            capture_output=True, check=False,
        )
        output = check.stdout + check.stderr
        if check.returncode or "not found" in output or "undefined symbol" in output:
            raise ValueError(f"Cannot load {name} in the selected Jetty environment:\n{output}")


def replace_file(source, target):
    with tempfile.NamedTemporaryFile(dir=target.parent, prefix=".gazebo-plugins-", delete=False) as temp:
        staged = Path(temp.name)
    try:
        shutil.copy2(source, staged)
        staged.replace(target)
    finally:
        staged.unlink(missing_ok=True)


def read_receipt(state):
    receipt = read_json(state / "receipt.json")
    original = state / "menu.before"
    if digest(original) != receipt["original_sha256"]:
        raise ValueError(f"The rollback copy failed its checksum: {original}")
    return receipt


def launcher_matches(launcher):
    return launcher.is_symlink() and os.readlink(launcher) == LAUNCHER_TARGET


def install(prefix, module, state, launcher, manifest):
    check_target(prefix, manifest)
    if os.path.lexists(launcher) and not launcher_matches(launcher):
        raise ValueError(f"An existing launcher is using {launcher}.")
    if state.exists():
        receipt = read_receipt(state)
        if receipt["manifest"] != manifest:
            raise ValueError("A different release is installed. Roll it back before installing this release.")
    else:
        if os.path.lexists(launcher):
            raise ValueError(f"An orphan launcher exists at {launcher}.")
        with tempfile.TemporaryDirectory(dir=state.parent, prefix=".gazebo-plugins-") as temp:
            stage = Path(temp) / "state"
            stage.mkdir()
            shutil.copy2(module, stage / "menu.before")
            for name in ("libGazeboZhCn.so", "gz-jetty-zh", "plugin.config", "stock-gui.config"):
                shutil.copy2(BUNDLE / name, stage / name)
            receipt = {"manifest": manifest, "original_sha256": digest(stage / "menu.before")}
            (stage / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
            stage.rename(state)

    for name in ("libGazeboZhCn.so", "gz-jetty-zh", "plugin.config", "stock-gui.config"):
        if digest(state / name) != manifest["sha256"][name]:
            raise ValueError(f"Installed file changed: {state / name}")
    expected = manifest["sha256"]["libEntityContextMenu.so"]
    if digest(module) not in (receipt["original_sha256"], expected):
        raise ValueError(f"The entity menu changed outside the installer: {module}")
    if not launcher_matches(launcher):
        launcher.symlink_to(LAUNCHER_TARGET)
    if digest(module) != expected:
        replace_file(BUNDLE / "libEntityContextMenu.so", module)

    print(f"Installed Gazebo Plugins {manifest['version']} in {prefix}")
    print(f"Chinese GUI: {launcher} -g")
    print("Close and reopen any running Gazebo GUI to load the new menu.")


def rollback(module, state, launcher):
    if not state.exists():
        print("Gazebo Plugins are already rolled back for this environment.")
        return
    receipt = read_receipt(state)
    expected = receipt["manifest"]["sha256"]["libEntityContextMenu.so"]
    current = digest(module)
    if current not in (receipt["original_sha256"], expected):
        raise ValueError(f"The entity menu changed outside the installer. Rollback left it in place: {module}")
    if current != receipt["original_sha256"]:
        replace_file(state / "menu.before", module)
    if launcher_matches(launcher):
        launcher.unlink()
    with tempfile.TemporaryDirectory(dir=state.parent, prefix=".gazebo-plugins-") as temp:
        state.rename(Path(temp) / "removed")
    print("Restored the original menu and removed the Chinese launcher. Reopen Gazebo GUI.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("install", "rollback", "status"))
    parser.add_argument("--prefix", type=Path, default=DEFAULT_PREFIX,
                        help="Pixi environment path, ending in .pixi/envs/default")
    args = parser.parse_args()
    prefix = args.prefix.expanduser().resolve()
    module = prefix / MENU_PATH
    state = prefix / "share/gazebo-plugins"
    launcher = prefix / "bin/gz-jetty-zh"
    try:
        if not module.is_file() or not state.parent.is_dir():
            raise ValueError(f"Jetty GUI module not found: {module}")
        with (state.parent / ".gazebo-plugins.lock").open("a") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX)
            if args.command == "install":
                install(prefix, module, state, launcher, read_json(BUNDLE / "manifest.json"))
            elif args.command == "rollback":
                rollback(module, state, launcher)
            elif state.exists():
                receipt = read_receipt(state)
                installed = (digest(module) == receipt["manifest"]["sha256"]["libEntityContextMenu.so"]
                             and launcher_matches(launcher))
                print(f"Gazebo Plugins {receipt['manifest']['version']}: "
                      + ("installed" if installed else "incomplete or externally modified"))
                return 0 if installed else 1
            else:
                print("Gazebo Plugins are not installed in this environment.")
    except (OSError, ValueError, KeyError) as error:
        print(f"Gazebo Plugins: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
