#!/usr/bin/env python3
"""Snapshot a Throne installation into this checkout's private data directory."""

import argparse
from pathlib import Path
import shutil
import sqlite3
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", nargs="?", type=Path, default=Path.home() / ".config/Throne")
    args = parser.parse_args()
    source = args.source.expanduser() / "config"
    target = Path(__file__).resolve().parents[1] / ".local-throne"
    if target.exists() or target.is_symlink():
        parser.exit(1, "Local Throne data already exists. Move it aside before importing again.\n")
    database = source / "throne.db"
    if not database.is_file():
        parser.exit(1, "The source does not contain config/throne.db.\n")

    with tempfile.TemporaryDirectory(prefix=".local-throne-import-", dir=target.parent) as temp:
        data = Path(temp) / "data"
        config = data / "config"
        config.mkdir(parents=True, mode=0o700)
        data.chmod(0o700)
        icons = config / "icons"
        icons.mkdir(mode=0o700)
        snapshot = config / "throne.db"
        with sqlite3.connect(database.resolve().as_uri() + "?mode=ro", uri=True) as original:
            with sqlite3.connect(snapshot) as copy:
                original.backup(copy)
                copy.executemany(
                    "INSERT INTO settings (key, value) VALUES (?, ?) "
                    "ON CONFLICT(key) DO UPDATE SET value = excluded.value",
                    (("language", "1"), ("theme", "BlackSoft")),
                )
        snapshot.chmod(0o600)
        for icon in ("Off", "Connecting", "Throne", "Proxy", "Tun"):
            custom = source / "icons" / f"{icon}.png"
            if custom.is_file():
                shutil.copyfile(custom, icons / custom.name)
        data.rename(target)
    print("Imported settings, profiles, routing and custom icons into .local-throne.")


if __name__ == "__main__":
    main()
