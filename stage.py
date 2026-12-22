"""Prepare a private tools directory from locally obtained, verified archives."""
import hashlib
import json
from pathlib import Path
from zipfile import ZipFile

root = Path(__file__).resolve().parent
archives = {
    hashlib.sha256(p.read_bytes()).hexdigest(): p
    for p in (root / "packs").glob("*") if p.is_file()
}
for package in json.loads((root / "packages.json").read_text()):
    archive = archives.get(package["sha256"])
    if not archive:
        raise SystemExit(f"Missing or mismatched archive for {package['name']}")
    with ZipFile(archive) as source:
        for member, relative in package["files"].items():
            dest = (root / "tools" / relative).resolve()
            if not dest.is_relative_to(root / "tools"):
                raise ValueError(relative)
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(source.read(member))
