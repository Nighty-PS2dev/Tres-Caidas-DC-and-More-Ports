"""Read-only overlay check against a retained 01.07 package staging tree."""
from pathlib import Path
import hashlib
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
from publish import classify, metadata, CONTENT

def files(folder):
    return {p.relative_to(folder).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in folder.rglob("*") if p.is_file()}

old = Path(sys.argv[1])
full, patch = root/"build/pkg", root/"build/patch"
assert classify(full) == "FULL" and classify(patch) == "PATCH"
for folder, version in [(old,"01.07"),(full,"01.08"),(patch,"01.08")]:
    fields = metadata((folder/"PARAM.SFO").read_bytes())
    assert fields["TITLE_ID"] == "TCPS30001" and fields["APP_VER"] == version
    assert fields["CATEGORY"] == "HG" and fields["BOOTABLE"] == 1
    suffix = "-patch" if folder == patch else ""
    pkg = folder.parent / ("tres-caidas-ps3-"+version+suffix+".pkg")
    data = pkg.read_bytes()
    assert data[48:84] == CONTENT and hashlib.sha1(data[:-32]).digest() == data[-32:-12]
    print(pkg.name, len(data), hashlib.sha256(data).hexdigest())
before, overlay, target = files(old), files(patch), files(full)
assert before | overlay == target
print("Overlay OK",len(target),"files. Changed:",sorted(k for k in target if before.get(k)!=target[k]))
