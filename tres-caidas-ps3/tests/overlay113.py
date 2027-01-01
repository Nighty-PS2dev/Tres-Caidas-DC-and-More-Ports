"""Read-only overlay check against a retained 01.12 package staging tree."""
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
for folder, version in [(old,"01.12"),(full,"01.13"),(patch,"01.13")]:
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
assert {k for k in target if before.get(k)!=target[k]}=={"PARAM.SFO","USRDIR/EBOOT.BIN","USRDIR/wide.argb"}
print("Overlay OK",len(target),"files. Changed:",sorted(k for k in target if before.get(k)!=target[k]))
# Confirm that the retained staging tree is exactly the one shipped on Desktop.
if len(sys.argv)>2:
    from tempfile import TemporaryDirectory
    import subprocess
    sdk=Path(sys.argv[2]).resolve()
    desktop=Path(sys.argv[3])
    with TemporaryDirectory(dir=root/'build') as tmp:
        repacked=Path(tmp)/'base.pkg'
        subprocess.run([sdk/'pkg.exe','--contentid',CONTENT.decode(),
                        old.resolve().relative_to(root).as_posix()+'/',repacked],
                       cwd=root,check=True,stdout=subprocess.DEVNULL)
        subprocess.run([sdk/'package_finalize.exe',repacked],check=True,stdout=subprocess.DEVNULL)
        assert repacked.read_bytes()==desktop.read_bytes()==(root/'build/tres-caidas-ps3-01.12.pkg').read_bytes()
        print('01.12 retained tree reproduced Desktop PKG byte for byte')
