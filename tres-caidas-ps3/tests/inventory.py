"""Fingerprint V3 without copying or modifying the web tree."""
import base64
import hashlib
from pathlib import Path
import re
import sys

root = Path(sys.argv[1])
def digest(data):
    return hashlib.sha256(data).hexdigest()

def inventory(folder):
    files = sorted(p for p in folder.rglob("*") if p.is_file() and ".git" not in p.parts)
    record = "".join(digest(p.read_bytes()) + "  " + p.relative_to(folder).as_posix() + "\n"
                     for p in files)
    print(folder.name, len(files), digest(record.encode()))

inventory(root)
inventory(root / "src")
old = Path("../original/tres-caidas.html").read_bytes()
base = (root / "tres-caidas.html").read_bytes()
print("HTML", digest(old), digest(base))
assert old.replace(b"\r\n", b"\n") == base.replace(b"\r\n", b"\n")
def webp(data):
    return {digest(base64.b64decode(blob)) for blob in
            re.findall(rb"data:image/webp;base64,([A-Za-z0-9+/=]+)", data)}

current = {digest(p.read_bytes()) for p in (root / "src").rglob("*.webp")}
for bundle in (old, base):
    art = webp(bundle)
    print("WebP unique / shared", len(art), len(art & current))
# Exact contiguous snippets give positive evidence only. Formatting, aliases
# and dependency injection can all explain an unmatched snippet.
for path in sorted((root / "src/systems").glob("*.js")):
    code = path.read_text(encoding="utf8")
    fragments = [line.strip().removeprefix("export ").replace(" = ", "=").rstrip(";").encode()
                 for line in code.splitlines() if len(line.strip()) >= 80]
    print(path.stem, len(fragments), *(sum(s in b for s in fragments) for b in (old, base)))
    if path.stem == "simulation":
        print("simulation", digest(path.read_bytes()))
        for b in (old, base):
            print("matched functions", [s.split(b"(")[0].decode()[9:] for s in fragments
                                        if s.startswith(b"function ") and s in b])
