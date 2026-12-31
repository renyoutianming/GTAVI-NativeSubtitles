#!/usr/bin/env python3
"""Update checker and two-phase updater for GtaNativeSub.

The in-game settings panel (Update tab) runs this script with the bundled
Python runtime. It checks two independent release streams:

  * GtaNativeSub itself: latest GitHub release of renyoutianming/GTAVI-NativeSubtitles
  * Translation data: latest GitHub release of
    liusihang/GTAVI-LocalizationPlus-Translations (pack.<locale>.zip)

Nothing is overwritten while the game is running. --prepare downloads and
verifies the asset into GtaNativeSub/updates/downloads and writes
GtaNativeSub/updates/pending.json plus apply_update.bat; a detached waiter
then applies the update as soon as the game process exits (or the user can run
apply_update.bat manually after quitting the game).

Network: GitHub must be reachable. By default the Windows system proxy and
HTTPS_PROXY / HTTP_PROXY environment variables are honoured; the in-game panel
additionally forwards config.ini's [update] proxy= value as --proxy.

Commands:
  --check --root <dir> --out <file.json>
  --prepare (mod|translation) --root <dir> --out <file.json> [--game-pid N] [--no-waiter]
  --apply --root <dir>
  --wait-and-apply --root <dir> --game-pid N
  --status --root <dir> --out <file.json>
"""

from __future__ import annotations

import argparse
import ctypes
import datetime
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
import zipfile

MOD_REPO = "renyoutianming/GTAVI-NativeSubtitles"
TRANSLATION_REPO = "liusihang/GTAVI-LocalizationPlus-Translations"
DEFAULT_API_BASE = "https://api.github.com"
# Must match src/version.h and NOTICE.txt (tests/test_update_checker.py checks).
UPDATER_VERSION = "0.5.3"
USER_AGENT = f"GtaNativeSub-Updater/{UPDATER_VERSION}"
# Shown in the in-game panel's 48-character status line when GitHub cannot be
# reached; the full reason goes to result["error_detail"] and updates/checker.log.
OFFLINE_HINT = "GitHub unreachable - set [update] proxy"
ALLOWED_HOSTS = frozenset({
    "api.github.com",
    "github.com",
    "objects.githubusercontent.com",
    "release-assets.githubusercontent.com",
})
SECTION_RE = re.compile(r"^\s*\[([^\]]+)\]\s*$")
KEY_RE = re.compile(r"^\s*([^;#\s][^=]*?)\s*=(.*)$")
SAFE_LOCALE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,31}$")
HEADER = struct.Struct("<8sIIIIQ")
MAGIC = b"NSRMAP1\0"
CHUNK = 1024 * 256
DOWNLOAD_TIMEOUT = 180

# Explicit proxy for every request (set with set_proxy / --proxy). Empty means
# Python's default behaviour: HTTPS_PROXY / HTTP_PROXY / ALL_PROXY environment
# variables and the Windows system (WinINET) proxy settings.
_PROXY = {"value": ""}


def set_proxy(url: str) -> None:
    value = (url or "").strip()
    if value and not value.lower().startswith(("http://", "https://")):
        raise ValueError(f"unsupported proxy URL (use http:// or https://): {value}")
    _PROXY["value"] = value


def proxy_in_use() -> str:
    return _PROXY["value"]


def open_request(request: urllib.request.Request, timeout: float):
    """Opens `request` through the configured proxy (or the default opener)."""
    proxy = _PROXY["value"]
    if not proxy:
        return urllib.request.urlopen(request, timeout=timeout)
    opener = urllib.request.build_opener(
        urllib.request.ProxyHandler({"http": proxy, "https": proxy}))
    return opener.open(request, timeout=timeout)


def compact_error(exc: BaseException) -> str:
    if isinstance(exc, urllib.error.URLError):
        return OFFLINE_HINT
    return str(exc)


def join_error(current: str, label: str, exc: BaseException) -> str:
    compact = compact_error(exc)
    # The panel truncates the status line at 48 characters, so the offline
    # hint is shown on its own; other errors keep their stream label.
    text = OFFLINE_HINT if compact == OFFLINE_HINT else f"{label}: {compact}"
    if current.startswith(OFFLINE_HINT) and text == OFFLINE_HINT:
        return current  # both streams failed for the same network reason
    return (current + "; " + text) if current else text


def utc_now() -> str:
    return datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def write_json_atomic(path: Path, data: dict) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    os.replace(temporary, path)


def read_json(path: Path) -> dict:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}


def validate_github_url(url: str, api_base: str) -> None:
    parsed = urllib.parse.urlparse(url)
    allowed = set(ALLOWED_HOSTS)
    base = urllib.parse.urlparse(api_base)
    if base.scheme == "https" and base.hostname:
        allowed.add(base.hostname)
    if parsed.scheme != "https" or parsed.hostname not in allowed:
        raise ValueError(f"blocked non-GitHub URL: {url}")


def http_get(url: str, api_base: str = DEFAULT_API_BASE, timeout: float = 15.0,
             accept: str = "application/vnd.github+json") -> bytes:
    validate_github_url(url, api_base)
    request = urllib.request.Request(url, headers={
        "User-Agent": USER_AGENT,
        "Accept": accept,
    })
    with open_request(request, timeout) as response:
        return response.read()


def download_file(url: str, destination: Path, api_base: str, expected_sha256: str = "",
                  expected_size: int = 0) -> None:
    validate_github_url(url, api_base)
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = destination.with_name(destination.name + ".part")
    digest = hashlib.sha256()
    size = 0
    request = urllib.request.Request(url, headers={
        "User-Agent": USER_AGENT,
        "Accept": "application/octet-stream",
    })
    try:
        with open_request(request, timeout=DOWNLOAD_TIMEOUT) as response:
            with temporary.open("wb") as stream:
                while True:
                    block = response.read(CHUNK)
                    if not block:
                        break
                    digest.update(block)
                    size += len(block)
                    stream.write(block)
                stream.flush()
                os.fsync(stream.fileno())
        actual = digest.hexdigest().lower()
        if expected_sha256 and actual != expected_sha256.lower():
            raise ValueError(f"SHA256 mismatch for {destination.name}: {actual} != {expected_sha256}")
        if expected_size and size != expected_size:
            raise ValueError(f"size mismatch for {destination.name}: {size} != {expected_size}")
        os.replace(temporary, destination)
    finally:
        if temporary.exists():
            temporary.unlink()


def api_json(path: str, api_base: str) -> dict:
    url = api_base.rstrip("/") + path
    return json.loads(http_get(url, api_base).decode("utf-8"))


def parse_digest(asset: dict) -> str:
    digest = str(asset.get("digest") or "")
    return digest.split(":", 1)[1].lower() if ":" in digest else digest.lower()


def version_tuple(text: str) -> tuple[int, ...]:
    cleaned = re.sub(r"^v", "", text.strip(), flags=re.IGNORECASE)
    parts = re.findall(r"\d+", cleaned)
    return tuple(int(part) for part in parts) or (0,)


def local_mod_version(root: Path) -> str:
    notice = root / "NOTICE.txt"
    try:
        first = notice.read_text(encoding="utf-8", errors="replace").splitlines()[0]
        match = re.search(r"GtaNativeSub\s+(\d+\.\d+\.\d+)", first)
        if match:
            return match.group(1)
    except (OSError, IndexError):
        pass
    return "0.0.0"


def local_translation_info(root: Path, locale: str) -> dict:
    """Read the source revision from the NSRMAP1 header metadata (no full load)."""
    result = {"revision": "unknown", "source_commit": "", "date": "", "locale": locale,
              "records": 0, "path": str(root / "data" / f"{locale}.nsr")}
    path = root / "data" / f"{locale}.nsr"
    try:
        with path.open("rb") as stream:
            header = stream.read(HEADER.size)
            if len(header) < HEADER.size:
                return result
            magic, version, count, metadata_size, flags, _ = HEADER.unpack(header)
            if magic != MAGIC or version != 1 or flags != 1 or metadata_size > 1024 * 1024:
                return result
            metadata = json.loads(stream.read(metadata_size).decode("utf-8"))
        result["records"] = count
        result["source_commit"] = str(metadata.get("source_commit") or "")
        revision = ""
        for resource in metadata.get("resources", []):
            value = str(resource.get("subtitle_revision") or "")
            if value:
                revision = value
                break
        if revision:
            result["revision"] = revision
            match = re.match(r"(\d{4})[.\-](\d{2})[.\-](\d{2})", revision)
            if match:
                result["date"] = "-".join(match.groups())
        elif result["source_commit"]:
            result["revision"] = result["source_commit"][:8]
    except (OSError, ValueError, struct.error, UnicodeError):
        pass
    return result


def extract_release_asset(release: dict, wanted: str) -> dict:
    for asset in release.get("assets", []):
        if asset.get("name") == wanted:
            return asset
    return {}


def check_updates(root: Path, locale: str, api_base: str = DEFAULT_API_BASE) -> dict:
    local_mod = local_mod_version(root)
    local_tr = local_translation_info(root, locale)
    result = {
        "checked_at": utc_now(),
        "locale": locale,
        "mod": {
            "local": local_mod,
            "remote": "",
            "update_available": False,
            "published_at": "",
            "release_url": "",
            "asset": "",
            "asset_url": "",
            "asset_size": 0,
            "asset_sha256": "",
        },
        "translation": {
            "local": local_tr["revision"],
            "local_commit": local_tr["source_commit"],
            "remote": "",
            "update_available": False,
            "published_at": "",
            "release_url": "",
            "pack_asset": "",
            "pack_url": "",
            "pack_sha256": "",
            "pack_size": 0,
            "sha256_url": "",
            "source_commit": "",
        },
        "error": "",
        "error_detail": "",
    }
    try:
        release = api_json(f"/repos/{MOD_REPO}/releases/latest", api_base)
        remote = str(release.get("tag_name") or "").lstrip("vV")
        mod = result["mod"]
        mod["remote"] = remote
        mod["published_at"] = str(release.get("published_at") or "")[:10]
        mod["release_url"] = str(release.get("html_url") or "")
        asset = extract_release_asset(release, f"GtaNativeSub-{remote}-scarlett-6AF783D4.zip")
        if not asset:
            for candidate in release.get("assets", []):
                if str(candidate.get("name") or "").endswith(".zip"):
                    asset = candidate
                    break
        mod["asset"] = str(asset.get("name") or "")
        mod["asset_url"] = str(asset.get("browser_download_url") or "")
        mod["asset_size"] = int(asset.get("size") or 0)
        mod["asset_sha256"] = parse_digest(asset)
        mod["update_available"] = bool(remote) and version_tuple(remote) > version_tuple(local_mod)
    except (urllib.error.URLError, OSError, ValueError, KeyError) as exc:
        result["error_detail"] = f"mod check failed: {exc}"
        result["error"] = join_error("", "mod check failed", exc)

    try:
        release = api_json(f"/repos/{TRANSLATION_REPO}/releases/latest", api_base)
        tr = result["translation"]
        tr["remote"] = str(release.get("tag_name") or "")
        published = str(release.get("published_at") or "")
        tr["published_at"] = published[:10].replace("-", ".")
        tr["release_url"] = str(release.get("html_url") or "")
        pack_name = f"pack.{locale}.zip"
        pack = extract_release_asset(release, pack_name)
        sums = extract_release_asset(release, "SHA256SUMS.txt")
        tr["pack_asset"] = str(pack.get("name") or "")
        tr["pack_url"] = str(pack.get("browser_download_url") or "")
        tr["pack_size"] = int(pack.get("size") or 0)
        tr["pack_sha256"] = parse_digest(pack)
        tr["sha256_url"] = str(sums.get("browser_download_url") or "")
        remote_date = published[:10]
        if locale == "zh-Hans":
            try:
                tag_commit = api_json(f"/repos/{TRANSLATION_REPO}/commits/{tr['remote']}", api_base)
                tr["source_commit"] = str(tag_commit.get("sha") or "")
            except (urllib.error.URLError, OSError, ValueError, KeyError):
                pass
        if tr["remote"] and tr["pack_url"]:
            if local_tr["date"] and remote_date:
                tr["update_available"] = remote_date > local_tr["date"]
            elif tr["source_commit"] and local_tr["source_commit"]:
                tr["update_available"] = tr["source_commit"].lower() != local_tr["source_commit"].lower()
            else:
                tr["update_available"] = bool(published)
    except (urllib.error.URLError, OSError, ValueError, KeyError) as exc:
        result["error_detail"] = (result["error_detail"] + "; " if result["error_detail"] else "") \
            + f"translation check failed: {exc}"
        result["error"] = join_error(result["error"], "translation check failed", exc)

    return result


def updates_dir(root: Path) -> Path:
    return root / "updates"


def write_apply_bat(root: Path) -> Path:
    bat = updates_dir(root) / "apply_update.bat"
    python = root / "runtime" / "python.exe"
    script = root / "tools" / "update_checker.py"
    lines = [
        "@echo off",
        "chcp 65001 >nul",
        "echo Applying GtaNativeSub update. Make sure the game is closed.",
        "if not exist \"%s\" goto NOPY" % python,
        "\"%s\" -X utf8 \"%s\" --apply --root \"%s\"" % (python, script, root),
        "goto DONE",
        ":NOPY",
        "echo Missing bundled Python runtime: %s" % python,
        ":DONE",
        "pause",
    ]
    bat.write_text("\r\n".join(lines) + "\r\n", encoding="utf-8")
    return bat


def spawn_waiter(root: Path, game_pid: int) -> None:
    python = root / "runtime" / "python.exe"
    script = root / "tools" / "update_checker.py"
    if not python.is_file() or not script.is_file():
        return
    log = updates_dir(root) / "updater.log"
    command = [str(python), "-u", "-X", "utf8", str(script), "--wait-and-apply",
               "--root", str(root), "--game-pid", str(game_pid)]
    if _PROXY["value"]:
        command += ["--proxy", _PROXY["value"]]
    flags = getattr(subprocess, "DETACHED_PROCESS", 0) | getattr(subprocess, "CREATE_NO_WINDOW", 0)
    with log.open("ab") as stream:
        subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=stream, stderr=stream,
                         creationflags=flags, close_fds=True)


def prepare_update(kind: str, root: Path, locale: str, api_base: str,
                   game_pid: int = 0, start_waiter: bool = True) -> dict:
    result = check_updates(root, locale, api_base)
    info = result["mod"] if kind == "mod" else result["translation"]
    out = {"ok": False, "kind": kind, "version": info.get("remote", ""),
           "message": "", "file": "", "sha256": "", "error": ""}
    if not info.get("update_available"):
        out["message"] = "already up to date"
        return out
    url = info.get("asset_url") if kind == "mod" else info.get("pack_url")
    expected_sha = info.get("asset_sha256") if kind == "mod" else info.get("pack_sha256")
    expected_size = info.get("asset_size") if kind == "mod" else info.get("pack_size")
    asset_name = info.get("asset") if kind == "mod" else info.get("pack_asset")
    if not url or not asset_name:
        out["error"] = "no downloadable release asset found"
        return out
    download_dir = updates_dir(root) / "downloads"
    download_dir.mkdir(parents=True, exist_ok=True)
    target = download_dir / asset_name
    try:
        download_file(url, target, api_base, expected_sha, expected_size)
    except (urllib.error.URLError, OSError, ValueError) as exc:
        out["error"] = f"download failed: {exc}"
        return out

    pending = {
        "kind": kind,
        "version": info.get("remote", ""),
        "locale": locale,
        "asset": asset_name,
        "file": str(target),
        "sha256": expected_sha,
        "source_commit": info.get("source_commit", ""),
        "sha256_url": info.get("sha256_url", ""),
        "game_pid": game_pid,
        "created_at": utc_now(),
    }
    write_json_atomic(updates_dir(root) / "pending.json", pending)
    bat = write_apply_bat(root)
    out["ok"] = True
    out["file"] = str(target)
    out["sha256"] = expected_sha
    out["bat"] = str(bat)
    out["message"] = "downloaded; will install after the game exits"
    if start_waiter:
        spawn_waiter(root, game_pid)
    return out


def pid_alive(pid: int) -> bool:
    if pid <= 0:
        return False
    kernel32 = ctypes.windll.kernel32
    handle = kernel32.OpenProcess(0x1000, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION
    if not handle:
        return False
    try:
        code = ctypes.c_ulong()
        if kernel32.GetExitCodeProcess(handle, ctypes.byref(code)):
            return code.value == 259  # STILL_ACTIVE
        return False
    finally:
        kernel32.CloseHandle(handle)


def replace_with_backup(source: Path, destination: Path, backup_dir: Path) -> None:
    if not source.exists():
        return
    destination.parent.mkdir(parents=True, exist_ok=True)
    if destination.exists():
        backup_target = backup_dir / destination.name
        backup_dir.mkdir(parents=True, exist_ok=True)
        shutil.move(str(destination), str(backup_target))
    os.replace(source, destination)


def config_locale(root: Path) -> str:
    """Reads [settings] locale= from config.ini (missing or invalid -> zh-Hans)."""
    try:
        text = (root / "config.ini").read_text(encoding="utf-8-sig", errors="replace")
    except OSError:
        return "zh-Hans"
    section = ""
    for line in text.splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith((";", "#")):
            continue
        header = SECTION_RE.match(line)
        if header:
            section = header.group(1).strip().lower()
            continue
        if section != "settings":
            continue
        match = KEY_RE.match(line)
        if match and match.group(1).strip().lower() == "locale":
            value = match.group(2).strip()
            return value if SAFE_LOCALE.match(value) else "zh-Hans"
    return "zh-Hans"


def translation_pack_dir(staging: Path, locale: str) -> Path:
    """Locates the SQLite pack directory: v1.5.0 nested first, then legacy flat."""
    if SAFE_LOCALE.match(locale):
        candidate = staging / locale
        if candidate.is_dir() and any(candidate.glob("*.sqlite")):
            return candidate
    if staging.is_dir():
        for child in sorted(item for item in staging.iterdir() if item.is_dir()):
            if child.name.casefold() == locale.casefold() and any(child.glob("*.sqlite")):
                return child
    return staging


def base_audio_pack(root: Path) -> Path | None:
    """Returns the pack that supplies language-independent base tables."""
    worker_assets = root / "worker_assets"
    active = worker_assets / "gtasub_subs.pack.sqlite"
    if active.is_file():
        return active
    packs = worker_assets / "packs"
    if packs.is_dir():
        candidates = sorted(packs.glob("gtasub_subs.*.pack.sqlite"))
        if candidates:
            return candidates[0]
    return None


def rebuild_audio_pack(root: Path, locale: str, pack_dir: Path, staging: Path,
                       runner: list[str], build_pack: Path, backup_dir: Path, log) -> None:
    """Rebuilds the audio pack for `locale`; a failure never changes the active pack."""
    if not build_pack.is_file():
        log("build_full_pack.py missing; audio pack left unchanged")
        return
    base = base_audio_pack(root)
    if base is None:
        log("audio base pack missing; audio pack rebuild skipped")
        return
    worker_assets = root / "worker_assets"
    packs = worker_assets / "packs"
    stored = packs / f"gtasub_subs.{locale}.pack.sqlite"
    active = worker_assets / "gtasub_subs.pack.sqlite"
    pack_temp = staging / f"update-gtasub_subs.{locale}.pack.sqlite"
    command = runner + [str(build_pack), "--base", str(base), "--pack-dir", str(pack_dir),
                        "--output", str(pack_temp), "--locale", locale]
    try:
        completed = subprocess.run(command, capture_output=True, text=True, timeout=1800)
    except (OSError, subprocess.SubprocessError) as exc:
        log(f"build_full_pack.py failed for {locale}; audio pack left unchanged: {exc}")
        return
    if completed.returncode != 0 or not pack_temp.is_file():
        detail = (completed.stderr or completed.stdout or "").strip()[-400:]
        log(f"build_full_pack.py failed for {locale}; audio pack left unchanged: {detail}")
        return
    output = (completed.stdout or "").strip()
    if output:
        log(output[-400:])
    current_locale = config_locale(root)
    try:
        packs.mkdir(parents=True, exist_ok=True)
        replace_with_backup(pack_temp, stored, backup_dir)
        log(f"installed worker_assets/packs/gtasub_subs.{locale}.pack.sqlite")
        if current_locale.casefold() == locale.casefold():
            active_temp = staging / "update-gtasub_subs.pack.sqlite"
            shutil.copyfile(stored, active_temp)
            replace_with_backup(active_temp, active, backup_dir)
            log("installed worker_assets/gtasub_subs.pack.sqlite (active)")
        else:
            log(f"active audio pack left unchanged (config locale is {current_locale})")
    except OSError as exc:
        log(f"installing the {locale} audio pack failed; active pack left unchanged: {exc}")


def apply_translation(root: Path, pending: dict, backup_dir: Path, log,
                      api_base: str = DEFAULT_API_BASE) -> None:
    locale = pending.get("locale") or "zh-Hans"
    archive = Path(pending["file"])
    staging = updates_dir(root) / "staging" / ("translation-" + str(pending.get("version") or "latest"))
    if staging.exists():
        shutil.rmtree(staging, ignore_errors=True)
    staging.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(archive) as zf:
        bad = zf.testzip()
        if bad:
            raise ValueError(f"corrupt translation archive: {bad}")
        zf.extractall(staging)
    # Upstream SHA256SUMS.txt (when available) lists the unpacked SQLite files.
    sums_url = pending.get("sha256_url") or ""
    if sums_url:
        try:
            download_file(sums_url, updates_dir(root) / "downloads" / "SHA256SUMS.txt", api_base)
            sums_data = (updates_dir(root) / "downloads" / "SHA256SUMS.txt").read_text(
                encoding="utf-8", errors="replace")
            for line in sums_data.splitlines():
                match = re.match(r"^([0-9a-fA-F]{64})\s+\*?(.+)$", line.strip())
                if not match:
                    continue
                digest, name = match.group(1).lower(), match.group(2).strip()
                candidate = staging / name
                if candidate.is_file():
                    actual = hashlib.sha256(candidate.read_bytes()).hexdigest()
                    if actual != digest:
                        raise ValueError(f"upstream checksum mismatch: {name}")
        except (urllib.error.URLError, OSError, ValueError) as exc:
            log(f"translation checksums skipped: {exc}")

    tools = root / "tools"
    build_map = tools / "build_translation_map.py"
    build_pack = tools / "build_full_pack.py"
    if not build_map.is_file():
        raise ValueError("missing tools/build_translation_map.py; cannot rebuild .nsr")
    python = root / "runtime" / "python.exe"
    runner = [str(python), "-X", "utf8"] if python.is_file() else [sys.executable, "-X", "utf8"]
    commit = str(pending.get("source_commit") or "")
    pack_dir = translation_pack_dir(staging, locale)
    nsr_temp = staging / f"{locale}.nsr"
    build_cmd = runner + [str(build_map), "--input", str(pack_dir), "--output", str(nsr_temp),
                          "--locale", locale]
    if commit:
        build_cmd += ["--source-commit", commit]
    completed = subprocess.run(build_cmd, capture_output=True, text=True, timeout=1800)
    if completed.returncode != 0:
        detail = completed.stderr or completed.stdout or ""
        raise ValueError(f"build_translation_map.py failed: {detail[-500:]}")
    log((completed.stdout or "").strip()[-500:])
    if not nsr_temp.is_file() or nsr_temp.stat().st_size < 1024:
        raise ValueError("generated .nsr is missing or truncated")
    nsr_size = nsr_temp.stat().st_size
    replace_with_backup(nsr_temp, root / "data" / f"{locale}.nsr", backup_dir)
    log(f"installed data/{locale}.nsr ({nsr_size} bytes)")
    rebuild_audio_pack(root, locale, pack_dir, staging, runner, build_pack, backup_dir, log)


def apply_mod(root: Path, pending: dict, backup_dir: Path, log) -> None:
    asi_dir = root.parent
    archive = Path(pending["file"])
    staging = updates_dir(root) / "staging" / ("mod-" + str(pending.get("version") or "latest"))
    if staging.exists():
        shutil.rmtree(staging, ignore_errors=True)
    staging.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(archive) as zf:
        bad = zf.testzip()
        if bad:
            raise ValueError(f"corrupt mod archive: {bad}")
        names = zf.namelist()
        required = {"GtaNativeSub.asi", "GtaNativeSub/config.ini", "GtaNativeSub/NOTICE.txt"}
        if not required.issubset(names):
            raise ValueError("release archive is missing required GtaNativeSub files")
        zf.extractall(staging)
    old_locale = config_locale(root)
    worker_assets = root / "worker_assets"
    active_pack = worker_assets / "gtasub_subs.pack.sqlite"
    packs_dir = worker_assets / "packs"
    zh_cache = packs_dir / "gtasub_subs.zh-Hans.pack.sqlite"
    had_active = active_pack.is_file()
    keep_active = had_active and old_locale.casefold() != "zh-hans"
    payload = staging / "GtaNativeSub"
    packaged_pack = payload / "worker_assets" / "gtasub_subs.pack.sqlite"
    package_has_pack = packaged_pack.is_file()
    # Keep the player's config.ini verbatim; replace the ASI and every packaged
    # payload file (skipping source/ and installer/ copies for speed). Language
    # assets are handled after the payload so the active locale is never lost.
    replace_with_backup(staging / "GtaNativeSub.asi", asi_dir / "GtaNativeSub.asi", backup_dir)
    for item in sorted(payload.rglob("*")):
        if not item.is_file():
            continue
        relative = item.relative_to(payload)
        normalized = str(relative).replace("\\", "/").lower()
        if normalized == "config.ini":
            continue
        if normalized.startswith("data/") and normalized.endswith(".nsr") and normalized != "data/zh-hans.nsr":
            continue  # other languages' subtitle maps belong to the player
        if normalized.startswith("worker_assets/packs/"):
            continue  # cached language packs are managed below
        if normalized == "worker_assets/gtasub_subs.pack.sqlite" and keep_active:
            continue  # keep the active audio pack of the current language
        replace_with_backup(item, root / relative, backup_dir)
    if keep_active:
        stored_old = packs_dir / f"gtasub_subs.{old_locale}.pack.sqlite"
        had_stored_old = stored_old.is_file()
        packs_dir.mkdir(parents=True, exist_ok=True)
        staged = staging / f"update-gtasub_subs.{old_locale}.pack.sqlite"
        shutil.copyfile(active_pack, staged)
        replace_with_backup(staged, stored_old, backup_dir)
        if had_stored_old:
            # Keep the active pack and its per-locale cache identical even if
            # the old cache was stale or different from the active pack.
            log(f"refreshed packs/gtasub_subs.{old_locale}.pack.sqlite from the active audio pack")
        else:
            log(f"stored active audio pack as packs/gtasub_subs.{old_locale}.pack.sqlite")
        if package_has_pack:
            packs_dir.mkdir(parents=True, exist_ok=True)
            staged = staging / "update-gtasub_subs.zh-Hans.pack.sqlite"
            shutil.copyfile(packaged_pack, staged)
            replace_with_backup(staged, zh_cache, backup_dir)
            log("refreshed packs/gtasub_subs.zh-Hans.pack.sqlite from the new package")
        log(f"kept active audio pack for locale {old_locale}; config.ini preserved")
    else:
        if package_has_pack and zh_cache.is_file():
            staged = staging / "update-gtasub_subs.zh-Hans.pack.sqlite"
            shutil.copyfile(active_pack, staged)
            replace_with_backup(staged, zh_cache, backup_dir)
            log("refreshed packs/gtasub_subs.zh-Hans.pack.sqlite from the new package")
        if old_locale.casefold() == "zh-hans":
            if package_has_pack:
                log("installed GtaNativeSub.asi and packaged payload; config.ini preserved; active locale zh-Hans updated")
            else:
                log("installed GtaNativeSub.asi and packaged payload; config.ini preserved; active locale zh-Hans (no packaged audio pack)")
        elif package_has_pack:
            log(f"old {old_locale} active audio pack is missing; active audio pack switched to zh-Hans; config.ini preserved")
        else:
            log(f"old {old_locale} active audio pack is missing and the package has no audio pack; config.ini preserved")


def apply_pending(root: Path, api_base: str = DEFAULT_API_BASE) -> dict:
    pending_path = updates_dir(root) / "pending.json"
    pending = read_json(pending_path)
    out = {"ok": False, "kind": pending.get("kind", ""), "version": pending.get("version", ""),
           "message": "", "error": ""}
    if not pending or not pending.get("file"):
        out["message"] = "no pending update"
        return out
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    backup_dir = updates_dir(root) / "backup" / (stamp + "-" + str(pending.get("kind") or "update"))
    log_path = updates_dir(root) / "applied.log"
    def log(line: str) -> None:
        entry = f"[{utc_now()}] {line}"
        log_path.parent.mkdir(parents=True, exist_ok=True)
        with log_path.open("a", encoding="utf-8") as stream:
            stream.write(entry + "\n")
        print(entry, flush=True)
    try:
        archive = Path(pending["file"])
        if not archive.is_file():
            raise ValueError(f"download is missing: {archive}")
        sha = str(pending.get("sha256") or "").lower()
        if sha:
            actual = hashlib.sha256(archive.read_bytes()).hexdigest().lower()
            if actual != sha:
                raise ValueError("download SHA256 mismatch; refusing to install")
        # If the game just exited, give Windows a moment to release file locks.
        for attempt in range(15):
            try:
                if pending.get("kind") == "mod":
                    apply_mod(root, pending, backup_dir, log)
                elif pending.get("kind") == "translation":
                    apply_translation(root, pending, backup_dir, log, api_base)
                else:
                    raise ValueError(f"unknown update kind: {pending.get('kind')}")
                break
            except PermissionError:
                if attempt == 14:
                    raise
                time.sleep(1)
        pending_path.unlink(missing_ok=True)
        out["ok"] = True
        out["message"] = f"applied {pending.get('kind')} {pending.get('version')}; backup in {backup_dir.name}"
        log(out["message"])
    except (OSError, ValueError, zipfile.BadZipFile, subprocess.SubprocessError,
            subprocess.TimeoutExpired) as exc:
        out["error"] = str(exc)
        log("FAILED: " + str(exc))
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--check", action="store_true")
    group.add_argument("--prepare", choices=("mod", "translation"))
    group.add_argument("--apply", action="store_true")
    group.add_argument("--wait-and-apply", action="store_true")
    group.add_argument("--status", action="store_true")
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--locale", default="zh-Hans")
    parser.add_argument("--out", type=Path)
    parser.add_argument("--api-base", default=DEFAULT_API_BASE)
    parser.add_argument("--proxy", default="",
                        help="HTTP(S) proxy for GitHub requests, e.g. http://127.0.0.1:7890")
    parser.add_argument("--game-pid", type=int, default=0)
    parser.add_argument("--no-waiter", action="store_true")
    args = parser.parse_args()
    root = args.root.resolve()
    try:
        set_proxy(args.proxy)
    except ValueError as exc:
        print(json.dumps({"ok": False, "error": str(exc)}, ensure_ascii=False))
        return 2

    if args.check:
        result = check_updates(root, args.locale, args.api_base)
        if args.out:
            write_json_atomic(args.out, result)
        print(json.dumps(result, ensure_ascii=False))
        return 0
    if args.prepare:
        result = prepare_update(args.prepare, root, args.locale, args.api_base,
                                args.game_pid, not args.no_waiter)
        if args.out:
            write_json_atomic(args.out, result)
        print(json.dumps(result, ensure_ascii=False))
        return 0 if result["ok"] else 1
    if args.apply:
        result = apply_pending(root)
        print(json.dumps(result, ensure_ascii=False))
        return 0 if result["ok"] else 1
    if args.wait_and_apply:
        log_path = updates_dir(root) / "updater.log"
        log_path.parent.mkdir(parents=True, exist_ok=True)
        with log_path.open("a", encoding="utf-8") as stream:
            stream.write(f"[{utc_now()}] waiter started for pid={args.game_pid}\n")
        if args.game_pid > 0:
            deadline = time.time() + 4 * 3600
            while time.time() < deadline and pid_alive(args.game_pid):
                time.sleep(1)
            time.sleep(1)
        result = apply_pending(root)
        with log_path.open("a", encoding="utf-8") as stream:
            stream.write(json.dumps(result, ensure_ascii=False) + "\n")
        return 0 if result["ok"] else 1
    if args.status:
        pending = read_json(updates_dir(root) / "pending.json")
        applied = updates_dir(root) / "applied.log"
        result = {
            "pending": pending,
            "last_applied": applied.read_text(encoding="utf-8", errors="replace").splitlines()[-1:]
                            if applied.is_file() else [],
            "mod_version": local_mod_version(root),
            "translation": local_translation_info(root, args.locale),
        }
        if args.out:
            write_json_atomic(args.out, result)
        print(json.dumps(result, ensure_ascii=False))
        return 0
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
