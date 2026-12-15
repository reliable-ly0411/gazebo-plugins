#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Validate Qt Linguist .ts translation catalogs for Gazebo plugins."""

import argparse
from collections import Counter
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

QT_PLACEHOLDER_RE = re.compile(r"%L?[1-9]\d*")
QSTR_DOUBLE_RE = re.compile(r'qsTr\(\s*"((?:[^"\\]|\\.)*)"\s*\)')
QSTR_SINGLE_RE = re.compile(r"qsTr\(\s*'((?:[^'\\]|\\.)*)'\s*\)")


def unescape_qml_string(raw: str) -> str:
    return (
        raw.replace(r"\"", '"')
        .replace(r"\'", "'")
        .replace(r"\n", "\n")
        .replace(r"\t", "\t")
        .replace(r"\\", "\\")
    )


def scan_qml_sources(dirs: list[Path]) -> dict[str, set[str]]:
    """Extract static qsTr() strings keyed by QML basename (Qt context)."""
    found: dict[str, set[str]] = {}
    for root in dirs:
        if not root.exists():
            raise FileNotFoundError(f"Source directory does not exist: {root}")
        for qml in sorted(root.rglob("*.qml")):
            if "/examples/" in qml.as_posix() or "/test/" in qml.as_posix():
                continue
            text = qml.read_text(encoding="utf-8", errors="ignore")
            if "qsTr(" not in text:
                continue
            context = qml.stem
            strings = found.setdefault(context, set())
            for match in QSTR_DOUBLE_RE.finditer(text):
                strings.add(unescape_qml_string(match.group(1)))
            for match in QSTR_SINGLE_RE.finditer(text):
                strings.add(unescape_qml_string(match.group(1)))
    return found


def parse_upstream_ts(ts_path: Path) -> dict[str, set[str]]:
    tree = ET.parse(ts_path)
    root = tree.getroot()
    found: dict[str, set[str]] = {}
    for ctx in root.findall("context"):
        name = (ctx.findtext("name") or "").strip()
        if not name:
            continue
        strings = found.setdefault(name, set())
        for msg in ctx.findall("message"):
            src = msg.findtext("source")
            if src is not None:
                strings.add(src)
    return found


def validate_ts(
    ts_path: Path,
    source_dirs: list[Path],
    verify_local_dirs: list[Path],
    upstream_ts: Path | None,
    lrelease_bin: str | None,
) -> int:
    errors: list[str] = []

    try:
        tree = ET.parse(ts_path)
    except ET.ParseError as exc:
        print(f"ERROR: XML parse failed for {ts_path}: {exc}", file=sys.stderr)
        return 1

    root = tree.getroot()
    if root.tag != "TS":
        errors.append(f"Root element must be <TS>, got <{root.tag}>")
    if not root.attrib.get("language"):
        errors.append("Missing language attribute on <TS>")

    entries: list[tuple[str, str, str]] = []
    seen_pairs: set[tuple[str, str]] = set()
    seen_contexts: set[str] = set()

    for ctx in root.findall("context"):
        name = ctx.findtext("name")
        if not name or not name.strip():
            errors.append("Found <context> with missing or empty <name>")
            continue
        if name in seen_contexts:
            errors.append(f"Duplicate <context> block: {name}")
        seen_contexts.add(name)

        messages = ctx.findall("message")
        if not messages:
            errors.append(f"Context '{name}' has no <message> entries")

        for msg in messages:
            src_elem = msg.find("source")
            tr_elem = msg.find("translation")
            if src_elem is None or src_elem.text is None or src_elem.text == "":
                errors.append(f"[{name}] Found <message> with missing or empty <source>")
                continue
            source = src_elem.text

            pair = (name, source)
            if pair in seen_pairs:
                errors.append(f"[{name}] Duplicate entry for source: {source!r}")
            seen_pairs.add(pair)

            if tr_elem is None:
                errors.append(f"[{name}] Missing <translation> for {source!r}")
                continue

            tr_type = tr_elem.attrib.get("type", "")
            if tr_type in {"unfinished", "vanished", "obsolete"}:
                errors.append(f"[{name}] Translation marked {tr_type!r} for {source!r}")
            translation = tr_elem.text or ""
            if not translation.strip():
                errors.append(f"[{name}] Empty translation for {source!r}")
                continue

            src_placeholders = Counter(QT_PLACEHOLDER_RE.findall(source))
            tr_placeholders = Counter(QT_PLACEHOLDER_RE.findall(translation))
            if src_placeholders != tr_placeholders:
                errors.append(
                    f"[{name}] Placeholder mismatch for {source!r}: "
                    f"source={dict(src_placeholders)} translation={dict(tr_placeholders)}"
                )

            if source.endswith(" >") and not translation.endswith(" >"):
                errors.append(
                    f"[{name}] Submenu indicator ' >' missing in translation for {source!r}: {translation!r}"
                )
            if source.endswith("...") and not (translation.endswith("...") or translation.endswith("…")):
                errors.append(
                    f"[{name}] Ellipsis '...' missing in translation for {source!r}: {translation!r}"
                )

            entries.append((name, source, translation))

    if not entries:
        errors.append("Catalog contains 0 translation entries")

    if source_dirs or upstream_ts is not None:
        reference: dict[str, set[str]] = {}
        if source_dirs:
            for ctx_name, strs in scan_qml_sources(source_dirs).items():
                reference.setdefault(ctx_name, set()).update(strs)
        if upstream_ts is not None:
            for ctx_name, strs in parse_upstream_ts(upstream_ts).items():
                reference.setdefault(ctx_name, set()).update(strs)

        for ctx_name, source, _ in entries:
            if ctx_name not in reference:
                errors.append(f"[{ctx_name}] Context not found in reference sources (source={source!r})")
            elif source not in reference[ctx_name]:
                errors.append(f"[{ctx_name}] Source string not found in reference sources: {source!r}")

    if verify_local_dirs:
        local_ref = scan_qml_sources(verify_local_dirs)
        for ctx_name, source, _ in entries:
            if ctx_name in local_ref and source not in local_ref[ctx_name]:
                errors.append(f"[{ctx_name}] Source string not found in local QML: {source!r}")
        for ctx_name, local_strings in local_ref.items():
            translated_in_ctx = {src for c, src, _ in entries if c == ctx_name}
            missing_local = sorted(local_strings - translated_in_ctx)
            for src in missing_local:
                errors.append(f"[{ctx_name}] Local QML qsTr() string is missing from catalog: {src!r}")

    if lrelease_bin:
        with tempfile.TemporaryDirectory() as tmpdir:
            qm_out = Path(tmpdir) / "check.qm"
            proc = subprocess.run(
                [lrelease_bin, str(ts_path), "-qm", str(qm_out)],
                capture_output=True,
                text=True,
            )
            if proc.returncode != 0:
                errors.append(f"lrelease failed (rc={proc.returncode}): {proc.stderr.strip() or proc.stdout.strip()}")
            elif not qm_out.exists() or qm_out.stat().st_size == 0:
                errors.append("lrelease produced an empty or missing .qm file")

    if errors:
        for err in errors:
            print(f"ERROR: {err}", file=sys.stderr)
        print(f"FAILED: {len(errors)} error(s) in {ts_path}", file=sys.stderr)
        return 1

    print(
        f"OK: {ts_path} validated ({len(seen_contexts)} contexts, {len(entries)} entries)"
    )
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "ts_file",
        type=Path,
        nargs="?",
        default=Path("plugins/zh-cn/gazebo_zh_CN.ts"),
        help="Path to the Qt .ts translation file.",
    )
    parser.add_argument(
        "--source-dir",
        type=Path,
        action="append",
        default=[],
        help="Strict verification: require every (context, source) to exist in QML files under this directory (repeatable).",
    )
    parser.add_argument(
        "--verify-local-dir",
        type=Path,
        action="append",
        default=[],
        help="Verify contexts whose QML exists under this directory (checks both stale and missing entries).",
    )
    parser.add_argument(
        "--upstream-ts",
        type=Path,
        default=None,
        help="Strict verification against an lupdate-generated reference .ts file.",
    )
    parser.add_argument(
        "--lrelease",
        type=str,
        default=None,
        help="Optional path to Qt lrelease binary to verify .qm compilation.",
    )
    args = parser.parse_args()
    return validate_ts(
        args.ts_file,
        args.source_dir,
        args.verify_local_dir,
        args.upstream_ts,
        args.lrelease,
    )


if __name__ == "__main__":
    raise SystemExit(main())
