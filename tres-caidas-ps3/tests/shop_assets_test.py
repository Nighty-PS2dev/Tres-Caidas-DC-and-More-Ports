"""Rebuild the shop in isolation and check the source images and plates."""
from pathlib import Path
from tempfile import TemporaryDirectory
from PIL import Image
import shutil, subprocess, sys

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    copy = Path(tmp)
    (copy / "src").mkdir()
    shutil.copytree(root / "assets/shop", copy / "assets/shop")
    shutil.copy(root / "shop_assets.py", copy)
    subprocess.run([sys.executable, copy / "shop_assets.py"], check=True)
    for name in ("assets/shop.bin", "assets/shop/manifest.json", "src/shop_atlas.h"):
        a, b = root / name, copy / name
        if name.endswith(".bin"):
            assert a.read_bytes() == b.read_bytes(), name
        else:
            assert a.read_text() == b.read_text(), name
for p in (root / "assets/shop").glob("*.png"):
    with Image.open(p) as img:
        img.verify()
with Image.open(root / "validation/detail-acceptance.png") as img:
    img.verify()
with Image.open(root / "assets/shop-detail.png") as img:
    img = img.convert("RGBA")
    assert img.size == (640, 480)
    raw = Image.merge("RGBA", [img.getchannel(k) for k in "ARGB"]).tobytes()
    assert raw == (root / "assets/shop-detail.argb").read_bytes()
assert (root / "assets/shop-lobby.argb").stat().st_size == 960*720*4
print("Shop assets OK")
