#!/usr/bin/env python3
"""Install, build and activate a LocalizationPlus subtitle language.

The language manager (installer/manager.ps1) and command line users call this
script with the bundled ``runtime\\python.exe``.  It is pure standard library.

Install:
    install_language.py --root <GtaNativeSub> --locale <tag> [--pack <zip|dir>]
                        [--download] [--activate] [--catalog <languages.json>]
                        [--proxy URL] [--force] [--json]

Activate an already installed language without downloading or rebuilding:
    install_language.py --root <GtaNativeSub> --locale <tag> --activate-only [--json]

Status:
    install_language.py --root <GtaNativeSub> [--catalog <languages.json>] --status

Artifacts:
    data\\<locale>.nsr
    worker_assets\\packs\\gtasub_subs.<locale>.pack.sqlite
    worker_assets\\gtasub_subs.pack.sqlite (active copy read by the plugin)

When activating another language the current active pack is preserved as
``worker_assets\\packs\\gtasub_subs.<old_locale>.pack.sqlite``; the old locale
is taken from the active pack's ``meta.locale`` row (new packs) or from the
``locale=`` setting in config.ini (initial zh-Hans installs).

Downloads are verified against ``pack.sha256`` / ``pack.bytes`` from
languages.json.  A pack passed with ``--pack`` is trusted locally and is not
required to match the official hash, so offline/local builds can be imported.
``--activate-only`` never downloads: if an artifact is missing it only rebuilds
from a locally cached official pack or an explicit ``--pack``.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import shutil
import sqlite3
import struct
import sys
import tempfile
import time
import urllib.error
import urllib.request
import zipfile

TOOLS_DIR = Path(__file__).resolve().parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import build_full_pack  # noqa: E402
import build_translation_map  # noqa: E402

SOURCE_REPOSITORY = "https://github.com/liusihang/GTAVI-LocalizationPlus-Translations"
ACTIVE_PACK_NAME = "gtasub_subs.pack.sqlite"
PACK_TEMPLATE = "gtasub_subs.{locale}.pack.sqlite"
PACK_PATTERN = re.compile(r"^gtasub_subs\.(.+)\.pack\.sqlite$")
SAFE_LOCALE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,31}$")
SECTION_RE = re.compile(r"^\s*\[([^\]]+)\]\s*$")
KEY_RE = re.compile(r"^\s*([^;#\s][^=]*?)\s*=(.*)$")
USER_AGENT = "GtaNativeSub-LanguageManager/1.0"


# ------------------------------------------------------------------ logging

def log(message: str) -> None:
    print(f"[languages] {message}", file=sys.stderr, flush=True)


def human_mb(value: int) -> str:
    return f"{value / (1024 * 1024):.1f} MiB"


# ------------------------------------------------------------------- paths

def root_paths(root: Path) -> dict:
    root = Path(root)
    worker_assets = root / "worker_assets"
    return {
        "root": root,
        "config": root / "config.ini",
        "data": root / "data",
        "worker_assets": worker_assets,
        "packs": worker_assets / "packs",
        "cache": worker_assets / "cache",
        "active": worker_assets / ACTIVE_PACK_NAME,
    }


def is_safe_locale(value: str) -> bool:
    return bool(value) and bool(SAFE_LOCALE.match(value))


def active_pack_locale(path: Path) -> str:
    """Returns meta.locale from a built pack, or '' for older packs."""
    if not Path(path).is_file():
        return ""
    try:
        connection = sqlite3.connect(Path(path).resolve().as_uri() + "?mode=ro", uri=True)
        try:
            row = connection.execute("SELECT v FROM meta WHERE k='locale'").fetchone()
            return str(row[0]) if row and row[0] else ""
        finally:
            connection.close()
    except (sqlite3.Error, OSError):
        return ""


# ------------------------------------------------------------------- config

def read_config_text(path: Path) -> tuple[str, bool]:
    raw = Path(path).read_bytes()
    bom = raw.startswith(b"\xef\xbb\xbf")
    try:
        text = raw.decode("utf-8-sig") if bom else raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise ValueError(f"config.ini is not valid UTF-8: {path} ({exc})") from exc
    return text, bom


def parse_settings(text: str) -> dict:
    """Minimal [settings] parser that ignores comments and unknown keys."""
    current = ""
    values: dict[str, str] = {}
    for line in text.splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith((";", "#")):
            continue
        section = SECTION_RE.match(line)
        if section:
            current = section.group(1).strip().lower()
            continue
        if current != "settings":
            continue
        match = KEY_RE.match(line)
        if match:
            values[match.group(1).strip().lower()] = match.group(2).strip()
    return values


def config_locale(text: str) -> str:
    return parse_settings(text).get("locale", "").strip()


def update_config_text(text: str, locale: str) -> str:
    """Rewrites only locale= and database= in [settings].

    Comments, blank lines, unknown keys and the file's newline style are kept.
    Missing keys are inserted inside [settings] (or a new section is appended).
    """
    lines = text.splitlines(keepends=True)
    newline = "\r\n" if "\r\n" in text else "\n"
    settings_start = settings_end = None
    for index, line in enumerate(lines):
        stripped = line.rstrip("\r\n")
        match = SECTION_RE.match(stripped)
        if match:
            if settings_start is not None and settings_end is None:
                settings_end = index
            if match.group(1).strip().lower() == "settings":
                settings_start = index
    if settings_start is not None and settings_end is None:
        settings_end = len(lines)

    seen = {"locale": False, "database": False}
    out: list[str] = []
    for index, line in enumerate(lines):
        if settings_start is not None and settings_start < index < settings_end:
            stripped = line.rstrip("\r\n")
            ending = line[len(stripped):]
            match = KEY_RE.match(stripped)
            if match:
                key = match.group(1).strip().lower()
                if key == "locale":
                    out.append(f"locale={locale}{ending}")
                    seen["locale"] = True
                    continue
                if key == "database":
                    out.append(f"database=data\\{locale}.nsr{ending}")
                    seen["database"] = True
                    continue
        out.append(line)

    missing: list[str] = []
    if not seen["locale"]:
        missing.append(f"locale={locale}{newline}")
    if not seen["database"]:
        missing.append(f"database=data\\{locale}.nsr{newline}")
    if missing:
        if settings_start is None:
            if out and not out[-1].endswith(("\n", "\r")):
                out[-1] += newline
            if out and out[-1].strip():
                out.append(newline)
            out.append(f"[settings]{newline}")
            out.extend(missing)
        else:
            insert_at = settings_end
            if insert_at > 0 and not out[insert_at - 1].endswith(("\n", "\r")):
                out[insert_at - 1] += newline
            out[insert_at:insert_at] = missing
    return "".join(out)


def write_text_atomic(path: Path, text: str, bom: bool = False) -> None:
    path = Path(path)
    data = (b"\xef\xbb\xbf" if bom else b"") + text.encode("utf-8")
    temporary = path.with_name(f".{path.name}.tmp-{os.getpid()}")
    try:
        with temporary.open("wb") as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temporary, path)
    finally:
        try:
            temporary.unlink()
        except FileNotFoundError:
            pass


# ------------------------------------------------------------------ catalog

def catalog_candidates(root: Path, explicit: str | None) -> list[Path]:
    if explicit:
        return [Path(explicit)]
    candidates: list[Path] = []
    env = os.environ.get("NSR_LANGUAGES_JSON")
    if env:
        candidates.append(Path(env))
    base = TOOLS_DIR.parent
    candidates += [
        Path(root) / "installer" / "languages.json",
        Path(root) / "languages.json",
        base / "installer" / "languages.json",
        base / "languages.json",
    ]
    return candidates


def load_catalog(root: Path, explicit: str | None = None) -> tuple[dict | None, Path | None]:
    for candidate in catalog_candidates(root, explicit):
        if not candidate.is_file():
            continue
        try:
            data = json.loads(candidate.read_text(encoding="utf-8-sig"))
        except (OSError, ValueError) as exc:
            if explicit:
                raise ValueError(f"cannot read language catalog {candidate}: {exc}") from exc
            continue
        if not isinstance(data, dict) or not isinstance(data.get("locales"), list):
            if explicit:
                raise ValueError(f"invalid language catalog: {candidate}")
            continue
        return data, candidate
    if explicit:
        raise ValueError(f"language catalog not found: {explicit}")
    return None, None


def catalog_entries(catalog: dict | None) -> list[dict]:
    if not catalog:
        return []
    entries = []
    for key in ("locales", "open_locales"):
        for entry in catalog.get(key) or []:
            if isinstance(entry, dict) and entry.get("locale"):
                entries.append(entry)
    return entries


def catalog_entry(catalog: dict | None, locale: str) -> dict | None:
    for entry in catalog_entries(catalog):
        if str(entry.get("locale", "")).casefold() == locale.casefold():
            return entry
    return None


def ordered_locales(values, catalog: dict | None) -> list[str]:
    order = [str(entry.get("locale")) for entry in catalog_entries(catalog)]
    rank = {locale: index for index, locale in enumerate(order)}
    unique = sorted({str(value) for value in values if value})
    return sorted(unique, key=lambda value: (rank.get(value, len(rank)), value.casefold()))


def nsr_locales(root: Path) -> list[str]:
    data = root_paths(root)["data"]
    if not data.is_dir():
        return []
    return [path.stem for path in data.glob("*.nsr") if path.is_file()]


def stored_pack_locales(root: Path) -> list[str]:
    packs = root_paths(root)["packs"]
    if not packs.is_dir():
        return []
    locales = []
    for path in packs.glob("gtasub_subs.*.pack.sqlite"):
        match = PACK_PATTERN.match(path.name)
        if match and is_safe_locale(match.group(1)):
            locales.append(match.group(1))
    return locales


def cache_name(locale: str, catalog: dict | None) -> str:
    entry = catalog_entry(catalog, locale)
    if entry:
        pack = entry.get("pack") or {}
        name = os.path.basename(str(pack.get("filename") or ""))
        if name:
            return name
    return f"pack.{locale}.zip"


def cached_pack(root: Path, locale: str, catalog: dict | None) -> Path | None:
    path = root_paths(root)["cache"] / cache_name(locale, catalog)
    return path if path.is_file() else None


# ------------------------------------------------------------------ status

def nsr_summary(path: Path) -> dict:
    info = {"path": str(path), "bytes": 0}
    try:
        info["bytes"] = path.stat().st_size
        with path.open("rb") as stream:
            header = stream.read(32)
            if len(header) == 32:
                magic, version, records, meta_size, flags, reserved = struct.unpack("<8sIIIIQ", header)
                if magic == b"NSRMAP1\0" and meta_size <= 1024 * 1024 and info["bytes"] >= 32 + meta_size:
                    meta = json.loads(stream.read(meta_size).decode("utf-8"))
                    info.update({
                        "records": records,
                        "locale": str(meta.get("locale") or ""),
                        "source_commit": str(meta.get("source_commit") or ""),
                        "version": version,
                    })
    except (OSError, ValueError, struct.error):
        pass
    return info


def pack_summary(path: Path) -> dict:
    info = {"path": str(path), "bytes": 0, "cues": None, "locale": ""}
    try:
        info["bytes"] = path.stat().st_size
        connection = sqlite3.connect(path.resolve().as_uri() + "?mode=ro", uri=True)
        try:
            meta = dict(connection.execute("SELECT k,v FROM meta"))
            info["locale"] = str(meta.get("locale") or "")
            total = str(meta.get("cues_total") or "")
            if total.isdigit():
                info["cues"] = int(total)
        finally:
            connection.close()
    except (sqlite3.Error, OSError):
        pass
    return info


def status_report(root: Path, catalog: dict | None, catalog_path: Path | None = None) -> dict:
    root = Path(root).resolve()
    if not root.is_dir():
        raise ValueError(f"GtaNativeSub root does not exist: {root}")
    paths = root_paths(root)
    current = ""
    database = ""
    settings: dict = {}
    if paths["config"].is_file():
        try:
            text, _ = read_config_text(paths["config"])
            settings = parse_settings(text)
            current = settings.get("locale", "").strip()
            database = settings.get("database", "").strip()
        except (OSError, ValueError):
            pass
    installed = ordered_locales(nsr_locales(root), catalog)
    active = paths["active"]
    active_meta = active_pack_locale(active) if active.is_file() else ""
    active_locale = active_meta or (current if active.is_file() else "")
    audio = set(stored_pack_locales(root))
    if active.is_file() and active_locale:
        audio.add(active_locale)
    audio_packs = ordered_locales(audio, catalog)
    languages = []
    for entry in catalog_entries(catalog):
        locale = str(entry.get("locale") or "")
        if not locale:
            continue
        languages.append({
            "locale": locale,
            "native_name": str(entry.get("native_name") or locale),
            "english_name": str(entry.get("english_name") or locale),
            "completion": entry.get("completion"),
            "approved": entry.get("approved"),
            "total": entry.get("total"),
            "music_available": bool(entry.get("music_available")),
            "available": bool(entry.get("available")),
            "installed": locale in installed,
            "audio_pack": locale in audio_packs,
        })
    return {
        "ok": True,
        "action": "status",
        "version": 1,
        "root": str(root),
        "current": current,
        "current_locale": current,
        "locale": current,
        "database": database,
        "installed": installed,
        "audio_packs": audio_packs,
        "active_pack": active.is_file(),
        "active_pack_bytes": active.stat().st_size if active.is_file() else 0,
        "active_pack_locale": active_locale,
        "current_nsr": bool(current and (paths["data"] / f"{current}.nsr").is_file()),
        "packs_dir": str(paths["packs"]),
        "catalog": str(catalog_path) if catalog_path else "",
        "upstream_release": str((catalog or {}).get("upstream_release") or ""),
        "upstream_source_commit": str((catalog or {}).get("upstream_source_commit") or ""),
        "languages": languages,
    }


# -------------------------------------------------------------- downloading

def normalize_proxy(value: str) -> str:
    proxy = (value or "").strip()
    if not proxy:
        return ""
    if not proxy.lower().startswith(("http://", "https://")):
        raise ValueError(f"unsupported proxy URL (use http:// or https://): {proxy}")
    return proxy


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with Path(path).open("rb") as stream:
        while True:
            chunk = stream.read(1024 * 256)
            if not chunk:
                break
            digest.update(chunk)
    return digest.hexdigest()


def verify_download(path: Path, expected_sha: str, expected_bytes: int) -> bool:
    if not path.is_file():
        return False
    if expected_bytes and path.stat().st_size != expected_bytes:
        return False
    if expected_sha and sha256_file(path).lower() != expected_sha.lower():
        return False
    return True


def open_url(request: urllib.request.Request, proxy: str, timeout: float = 180.0):
    if proxy:
        opener = urllib.request.build_opener(
            urllib.request.ProxyHandler({"http": proxy, "https": proxy}))
        return opener.open(request, timeout=timeout)
    return urllib.request.urlopen(request, timeout=timeout)


def download_pack(root: Path, locale: str, catalog: dict | None, proxy: str, log_fn=log) -> Path:
    entry = catalog_entry(catalog, locale)
    if catalog is None:
        raise ValueError("language catalog not found; pass --catalog or --pack")
    if entry is None:
        raise ValueError(f"locale {locale} is not listed in the language catalog")
    pack = entry.get("pack") or {}
    url = str(pack.get("url") or "").strip()
    expected_sha = str(pack.get("sha256") or "").strip().lower()
    expected_bytes = int(pack.get("bytes") or 0)
    if not url:
        raise ValueError(f"no download URL for locale {locale} in the language catalog")
    paths = root_paths(root)
    cache = paths["cache"]
    cache.mkdir(parents=True, exist_ok=True)
    target = cache / cache_name(locale, catalog)
    if verify_download(target, expected_sha, expected_bytes):
        log_fn(f"using cached {target.name} ({target.stat().st_size} bytes)")
        return target
    partial = target.with_name(target.name + ".part")
    try:
        request = urllib.request.Request(url, headers={
            "User-Agent": USER_AGENT,
            "Accept": "application/octet-stream",
        })
        log_fn(f"downloading {url}")
        with open_url(request, proxy) as response, partial.open("wb") as stream:
            total = 0
            next_report = 32 * 1024 * 1024
            while True:
                chunk = response.read(1024 * 256)
                if not chunk:
                    break
                stream.write(chunk)
                total += len(chunk)
                if total >= next_report:
                    log_fn(f"downloaded {human_mb(total)}")
                    next_report += 32 * 1024 * 1024
            stream.flush()
            os.fsync(stream.fileno())
        actual_bytes = partial.stat().st_size
        if expected_bytes and actual_bytes != expected_bytes:
            raise ValueError(f"download size mismatch: got {actual_bytes}, expected {expected_bytes}")
        actual_sha = sha256_file(partial)
        if expected_sha and actual_sha.lower() != expected_sha.lower():
            raise ValueError(f"download SHA256 mismatch: got {actual_sha}, expected {expected_sha}")
        os.replace(partial, target)
        log_fn(f"downloaded and verified {target.name} ({actual_bytes} bytes)")
        return target
    except (urllib.error.URLError, OSError, ValueError) as exc:
        try:
            partial.unlink()
        except OSError:
            pass
        if isinstance(exc, (ValueError,)):
            raise
        raise ValueError(f"download failed: {exc}") from exc


# ------------------------------------------------------------ pack sources

def extract_zip_pack(zip_path: Path, destination: Path) -> Path:
    destination.mkdir(parents=True, exist_ok=True)
    found = []
    with zipfile.ZipFile(zip_path) as archive:
        bad = archive.testzip()
        if bad:
            raise ValueError(f"corrupt pack archive {zip_path}: {bad}")
        for info in archive.infolist():
            if info.is_dir():
                continue
            name = PurePosixPath(info.filename.replace("\\", "/")).name
            if not (name.lower().endswith(".sqlite") or name == "pack.json"):
                continue
            target = destination / name
            if target.exists():
                raise ValueError(f"duplicate entry {name} in {zip_path}")
            with archive.open(info) as source, target.open("wb") as stream:
                shutil.copyfileobj(source, stream, 1024 * 1024)
            found.append(name)
    if not any(name.lower().endswith(".sqlite") for name in found):
        raise ValueError(f"no subtitle SQLite files found in {zip_path}")
    return destination


def resolve_pack_dir(source: Path, locale: str) -> Path:
    source = Path(source)
    if not source.is_dir():
        raise ValueError(f"pack source is not a directory: {source}")
    candidate = None
    localized = source / locale
    if localized.is_dir() and any(localized.glob("*.sqlite")):
        candidate = localized
    elif any(source.glob("*.sqlite")):
        candidate = source
    if candidate is None:
        # Case-insensitive locale directory, e.g. a zip extracted on Windows.
        for child in source.iterdir():
            if child.is_dir() and child.name.casefold() == locale.casefold() and any(child.glob("*.sqlite")):
                candidate = child
                break
    if candidate is None:
        raise ValueError(f"no subtitle SQLite files found for {locale} in {source}")
    for manifest in (candidate / "pack.json", source / "pack.json"):
        if manifest.is_file():
            try:
                meta = json.loads(manifest.read_text(encoding="utf-8-sig"))
            except (OSError, ValueError) as exc:
                raise ValueError(f"cannot read {manifest}: {exc}") from exc
            if not isinstance(meta, dict):
                raise ValueError(f"invalid pack manifest: {manifest}")
            declared = str(meta.get("locale") or "")
            if declared and declared.casefold() != locale.casefold():
                raise ValueError(f"pack locale mismatch: {manifest} declares {declared!r}, expected {locale!r}")
            break
    return candidate


# --------------------------------------------------------------- artifacts

def resolve_base_pack(root: Path) -> tuple[Path, str]:
    paths = root_paths(root)
    if paths["active"].is_file():
        return paths["active"], "active"
    packs = sorted(paths["packs"].glob("gtasub_subs.*.pack.sqlite")) if paths["packs"].is_dir() else []
    if packs:
        return packs[0], "stored"
    raise ValueError(
        f"no base audio pack found (missing {paths['active']}); install or repair GtaNativeSub first")


def copy_atomic(source: Path, destination: Path) -> None:
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = destination.with_name(f".{destination.name}.tmp-{os.getpid()}")
    try:
        shutil.copyfile(source, temporary)
        os.replace(temporary, destination)
    finally:
        try:
            temporary.unlink()
        except OSError:
            pass


def link_or_copy(source: Path, destination: Path) -> None:
    try:
        destination.unlink()
    except OSError:
        pass
    try:
        os.link(source, destination)
    except OSError:
        shutil.copyfile(source, destination)


def build_language_artifacts(root: Path, locale: str, source: Path, catalog: dict | None,
                             log_fn=log) -> dict:
    """Builds data/<locale>.nsr and worker_assets/packs/... from one pack."""
    root = Path(root)
    paths = root_paths(root)
    if not root.is_dir():
        raise ValueError(f"GtaNativeSub root does not exist: {root}")
    if not is_safe_locale(locale):
        raise ValueError(f"unsafe locale tag: {locale!r}")
    paths["data"].mkdir(parents=True, exist_ok=True)
    paths["packs"].mkdir(parents=True, exist_ok=True)
    base_pack, base_kind = resolve_base_pack(root)
    source_commit = str((catalog or {}).get("upstream_source_commit") or "")
    started = time.time()
    work: Path | None = None
    nsr_staging = paths["data"] / f".{locale}.nsr.staging-{os.getpid()}"
    pack_staging = paths["packs"] / f".gtasub_subs.{locale}.pack.sqlite.staging-{os.getpid()}"
    try:
        source = Path(source)
        if source.is_file() and source.suffix.lower() == ".zip":
            paths["cache"].mkdir(parents=True, exist_ok=True)
            work = Path(tempfile.mkdtemp(prefix="language-", dir=str(paths["cache"])))
            source_dir = resolve_pack_dir(extract_zip_pack(source, work / "source"), locale)
            source_kind = "zip"
        elif source.is_dir():
            source_dir = resolve_pack_dir(source, locale)
            source_kind = "dir"
        else:
            raise ValueError(f"pack must be a .zip file or a directory: {source}")
        log_fn(f"building {locale} from {source_kind} {source}")
        nsr_started = time.time()
        nsr_result = build_translation_map.build(
            source_dir, nsr_staging, locale, SOURCE_REPOSITORY, source_commit)
        nsr_seconds = round(time.time() - nsr_started, 2)
        log_fn(f"NSR built: records={nsr_result['records']} bytes={nsr_result['output_bytes']} "
               f"elapsed={nsr_seconds}s")
        pack_started = time.time()
        pack_result = build_full_pack.build(base_pack, source_dir, pack_staging, locale, log_fn)
        pack_seconds = round(time.time() - pack_started, 2)
        log_fn(f"audio pack built: cues={pack_result['total_cues']} bytes={pack_result['bytes']} "
               f"elapsed={pack_seconds}s")
        target_pack = paths["packs"] / PACK_TEMPLATE.format(locale=locale)
        target_nsr = paths["data"] / f"{locale}.nsr"
        os.replace(pack_staging, target_pack)
        os.replace(nsr_staging, target_nsr)
        return {
            "locale": locale,
            "source": str(source),
            "source_kind": source_kind,
            "base_pack": str(base_pack),
            "base_kind": base_kind,
            "nsr": {
                "path": str(target_nsr),
                "records": nsr_result["records"],
                "bytes": nsr_result["output_bytes"],
                "source_commit": source_commit,
                "resources": nsr_result.get("resources", []),
            },
            "pack": {
                "path": str(target_pack),
                "cues": pack_result["total_cues"],
                "bytes": pack_result["bytes"],
                "missing_resources": pack_result.get("missing_resources", []),
                "resources": pack_result.get("resources", []),
            },
            "timings": {
                "nsr_seconds": nsr_seconds,
                "pack_seconds": pack_seconds,
                "total_seconds": round(time.time() - started, 2),
            },
        }
    finally:
        for staging in (nsr_staging, pack_staging):
            try:
                staging.unlink()
            except OSError:
                pass
        if work is not None:
            shutil.rmtree(work, ignore_errors=True)


# --------------------------------------------------------------- activation

def activate_locale(root: Path, locale: str, catalog: dict | None, log_fn=log,
                    pack_source: str | None = None) -> dict:
    """Copies the installed pack to the active path and updates config.ini."""
    root = Path(root)
    paths = root_paths(root)
    if not is_safe_locale(locale):
        raise ValueError(f"unsafe locale tag: {locale!r}")
    if not paths["config"].is_file():
        raise ValueError(f"config.ini not found: {paths['config']}")
    if not root.is_dir():
        raise ValueError(f"GtaNativeSub root does not exist: {root}")
    text, bom = read_config_text(paths["config"])
    cfg_locale = config_locale(text)
    active = paths["active"]
    active_meta = active_pack_locale(active) if active.is_file() else ""
    active_locale = active_meta or cfg_locale
    paths["data"].mkdir(parents=True, exist_ok=True)
    paths["packs"].mkdir(parents=True, exist_ok=True)

    # 1. Preserve the pack that is currently active before it is replaced.
    rebuilt = False
    if active.is_file():
        # New packs carry meta.locale; the initial zh-Hans pack predates that
        # row, so config.ini's locale= is the fallback.  If neither identifies
        # the language, keep the bytes under a neutral backup name so the
        # current pack is never lost.
        if is_safe_locale(active_locale):
            preserved = paths["packs"] / PACK_TEMPLATE.format(locale=active_locale)
        else:
            preserved = paths["packs"] / "active-backup.pack.sqlite"
        switching = active_locale.casefold() != locale.casefold()
        # When switching away, the pack in use is the authoritative copy for
        # the old locale (the store may hold an older copy from an earlier
        # install).  When reactivating the same locale, never clobber an
        # installed pack with a possibly older active copy.
        if not preserved.is_file() or (switching and sha256_file(active) != sha256_file(preserved)):
            copy_atomic(active, preserved)
            log_fn(f"preserved current audio pack as {preserved.name}")
    if active_locale.casefold() == "zh-hans" and locale.casefold() != "zh-hans":
        zh_nsr = paths["data"] / "zh-Hans.nsr"
        if not zh_nsr.is_file():
            log_fn("warning: data/zh-Hans.nsr is missing; switching back to zh-Hans later needs it")

    # 2. Find the installed target artifacts.
    target_pack = paths["packs"] / PACK_TEMPLATE.format(locale=locale)
    target_nsr = paths["data"] / f"{locale}.nsr"
    if not target_pack.is_file() and active.is_file() and active_locale.casefold() == locale.casefold():
        copy_atomic(active, target_pack)
        log_fn(f"stored current active pack as {target_pack.name}")
    missing = []
    if not target_pack.is_file():
        missing.append(str(target_pack))
    if not target_nsr.is_file():
        missing.append(str(target_nsr))
    if missing:
        # Activating must not download.  Rebuild only from a local source
        # (explicit --pack or a previously cached official pack).
        fallback = None
        if pack_source:
            candidate = Path(pack_source).expanduser()
            if candidate.exists():
                fallback = candidate
            else:
                log_fn(f"warning: --pack source not found for fallback: {candidate}")
        if fallback is None:
            fallback = cached_pack(root, locale, catalog)
        if fallback is not None:
            log_fn(f"installed files for {locale} are incomplete; rebuilding from local {fallback}")
            build_language_artifacts(root, locale, fallback, catalog, log_fn)
            rebuilt = True
        else:
            raise ValueError(
                f"language {locale} is not installed (missing {', '.join(missing)}); "
                f"install it first with --locale {locale} --download or --pack")
    if not target_pack.is_file() or not target_nsr.is_file():
        raise ValueError(f"language {locale} is not installed after fallback build")

    # 3. Atomically swap the active pack, keeping a rollback link.
    backup = None
    if active.is_file():
        backup = paths["worker_assets"] / f".active-backup-{os.getpid()}.tmp"
        link_or_copy(active, backup)
    temporary_active = paths["worker_assets"] / f".{ACTIVE_PACK_NAME}.tmp-{os.getpid()}"
    try:
        shutil.copyfile(target_pack, temporary_active)
        os.replace(temporary_active, active)
    except BaseException:
        try:
            temporary_active.unlink()
        except OSError:
            pass
        if backup is not None:
            try:
                backup.unlink()
            except OSError:
                pass
        raise

    # 4. Update config.ini atomically; restore the old active pack on failure.
    try:
        new_text = update_config_text(text, locale)
        write_text_atomic(paths["config"], new_text, bom)
    except BaseException:
        try:
            if backup is not None and backup.exists():
                os.replace(backup, active)
            elif backup is None:
                active.unlink()
            log_fn("restored previous active audio pack after a config write failure")
        except OSError:
            log_fn("warning: could not restore the previous active audio pack")
        raise
    finally:
        if backup is not None:
            try:
                backup.unlink()
            except OSError:
                pass
    log_fn(f"activated {locale}: locale={locale} database=data\\{locale}.nsr")
    return {
        "locale": locale,
        "previous_locale": cfg_locale or active_locale,
        "previous_pack_locale": active_locale,
        "rebuilt": rebuilt,
        "active_pack": str(active),
        "nsr": str(target_nsr),
        "config": str(paths["config"]),
    }


# ------------------------------------------------------------------ install

def install_language(root: Path, locale: str, pack: str | None = None, download: bool = False,
                     activate: bool = False, catalog_path: str | None = None, proxy: str = "",
                     force: bool = False, log_fn=log) -> dict:
    root = Path(root).resolve()
    if not root.is_dir():
        raise ValueError(f"GtaNativeSub root does not exist: {root}")
    if not is_safe_locale(locale):
        raise ValueError(f"unsafe locale tag: {locale!r}")
    proxy = normalize_proxy(proxy)
    catalog, catalog_file = load_catalog(root, catalog_path)
    paths = root_paths(root)
    if activate and not paths["config"].is_file():
        raise ValueError(f"config.ini not found: {paths['config']}")
    target_nsr = paths["data"] / f"{locale}.nsr"
    target_pack = paths["packs"] / PACK_TEMPLATE.format(locale=locale)
    installed = target_nsr.is_file() and target_pack.is_file()
    should_build = bool(force or pack is not None or download or not installed)
    build_result = None
    started = time.time()
    if should_build:
        if not paths["data"].is_dir():
            paths["data"].mkdir(parents=True, exist_ok=True)
        if not paths["packs"].is_dir():
            paths["packs"].mkdir(parents=True, exist_ok=True)
        if pack is not None:
            source = Path(pack).expanduser()
            if not source.exists():
                raise ValueError(f"pack not found: {source}")
            log_fn(f"using local pack {source}")
        else:
            source = download_pack(root, locale, catalog, proxy, log_fn)
        build_result = build_language_artifacts(root, locale, source, catalog, log_fn)
    else:
        log_fn(f"{locale} is already installed; skipping build (use --force to rebuild)")

    activation = None
    activated = False
    if activate:
        activation = activate_locale(root, locale, catalog, log_fn, pack_source=pack)
        activated = True

    status = status_report(root, catalog, catalog_file)
    if build_result:
        nsr_info = build_result["nsr"]
        pack_info = build_result["pack"]
        timings = build_result["timings"]
    else:
        nsr_info = nsr_summary(target_nsr) if target_nsr.is_file() else {"path": str(target_nsr)}
        pack_info = pack_summary(target_pack) if target_pack.is_file() else {"path": str(target_pack)}
        timings = {"total_seconds": round(time.time() - started, 2)}
    result = {
        "ok": True,
        "action": "install",
        "locale": locale,
        "root": str(root),
        "built": bool(build_result),
        "activated": activated,
        "rebuilt": bool(activation and activation.get("rebuilt")),
        "previous_locale": activation["previous_locale"] if activation else "",
        "current": status["current"],
        "installed": status["installed"],
        "audio_packs": status["audio_packs"],
        "active_pack": status["active_pack"],
        "nsr": nsr_info,
        "pack": pack_info,
        "timings": timings,
        "catalog": str(catalog_file) if catalog_file else "",
    }
    if build_result:
        result["source"] = build_result["source"]
        result["source_kind"] = build_result["source_kind"]
        result["base_pack"] = build_result["base_pack"]
    return result


def activate_only(root: Path, locale: str, catalog_path: str | None = None,
                  pack: str | None = None, log_fn=log) -> dict:
    root = Path(root).resolve()
    catalog, catalog_file = load_catalog(root, catalog_path)
    activation = activate_locale(root, locale, catalog, log_fn, pack_source=pack)
    status = status_report(root, catalog, catalog_file)
    return {
        "ok": True,
        "action": "activate-only",
        "locale": locale,
        "root": str(root),
        "built": False,
        "activated": True,
        "rebuilt": bool(activation.get("rebuilt")),
        "previous_locale": activation["previous_locale"],
        "current": status["current"],
        "installed": status["installed"],
        "audio_packs": status["audio_packs"],
        "active_pack": status["active_pack"],
        "active_pack_locale": status["active_pack_locale"],
        "status": status,
    }


# --------------------------------------------------------------------- main

def emit_json(payload: dict) -> None:
    print(json.dumps(payload, ensure_ascii=True, separators=(",", ":")), flush=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1],
                        help="GtaNativeSub directory (contains config.ini and worker_assets/)")
    parser.add_argument("--locale", default="", help="locale tag, e.g. zh-Hans, zh-Hant, ko, pt-BR, ru")
    parser.add_argument("--pack", help="local pack .zip or extracted directory (no official hash check)")
    parser.add_argument("--download", action="store_true", help="download/verify the official pack")
    parser.add_argument("--activate", action="store_true", help="make this language current after installing")
    parser.add_argument("--activate-only", action="store_true", dest="activate_only",
                        help="only activate an already installed language")
    parser.add_argument("--status", action="store_true", help="print installed languages and current language as JSON")
    parser.add_argument("--catalog", help="path to installer/languages.json")
    parser.add_argument("--proxy", default="", help="HTTP(S) proxy for downloads, e.g. http://127.0.0.1:7890")
    parser.add_argument("--force", action="store_true", help="rebuild even when the language is already installed")
    parser.add_argument("--json", action="store_true", help="print the final result as one JSON line on stdout")
    args = parser.parse_args()

    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8", errors="replace")
        except (AttributeError, ValueError):
            pass

    root = args.root.expanduser().resolve()
    action = "status" if args.status else ("activate-only" if args.activate_only else "install")
    try:
        if args.status:
            catalog, catalog_file = load_catalog(root, args.catalog)
            result = status_report(root, catalog, catalog_file)
            emit_json(result)
            return 0
        if args.activate_only:
            if not args.locale:
                raise ValueError("--locale is required with --activate-only")
            result = activate_only(root, args.locale, args.catalog, args.pack)
        else:
            if not args.locale:
                raise ValueError("--locale is required")
            result = install_language(
                root, args.locale, pack=args.pack, download=args.download,
                activate=args.activate, catalog_path=args.catalog, proxy=args.proxy,
                force=args.force)
        if args.json:
            emit_json(result)
        else:
            print(f"locale={result.get('locale','')} current={result.get('current','')} "
                  f"activated={int(bool(result.get('activated')))} "
                  f"installed={','.join(result.get('installed', []))} "
                  f"audio_packs={','.join(result.get('audio_packs', []))}")
            for key in ("nsr", "pack"):
                info = result.get(key) or {}
                if info.get("path"):
                    print(f"{key}={info.get('path')} bytes={info.get('bytes', 0)} "
                          f"{'records' if key == 'nsr' else 'cues'}={info.get('records', info.get('cues', ''))}")
        return 0
    except (ValueError, OSError, sqlite3.Error, zipfile.BadZipFile, urllib.error.URLError) as exc:
        log(f"error: {exc}")
        if args.json or args.status:
            emit_json({"ok": False, "action": action, "locale": args.locale, "error": str(exc)})
        return 1
    except KeyboardInterrupt:
        log("interrupted")
        return 130


if __name__ == "__main__":
    raise SystemExit(main())
