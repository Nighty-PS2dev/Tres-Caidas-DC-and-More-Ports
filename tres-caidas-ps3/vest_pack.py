"""Lossless modular canvas sources -> big-endian PS3 wardrobe stream."""
from pathlib import Path
from PIL import Image
import json
import struct, zlib

assets = Path(__file__).resolve().parent / "assets"
source = assets / "vest"


def sheets(out):
    source.mkdir(exist_ok=True)
    geometry = json.loads((out/"mesh.json").read_text())
    with (source/"furniture.json").open("w") as f:
        # Keep full float precision. One triangle per row.
        f.write("[\n")
        for i in range(0, 25344*3, 9):
            if i:
                f.write(",\n")
            json.dump([geometry[k][i:i+9] for k in ("position","color")], f)
        f.write("\n]\n")
    atlas = Image.new("RGBA", (512,864))
    atlas.paste(Image.open(out/"poster.png"), (0,0))
    atlas.paste(Image.open(out/"flags.png"), (0,736))
    atlas.save(source/"prints.png")
    for suit in range(11):
        sheet = Image.new("RGBA", (153*8,120*6))
        for ch in range(6):
            for pose in range(8):
                name = f"{suit}-{ch}-{pose}.png"
                tile = Image.open(out/("bg-"+name)).resize((153,120),Image.Resampling.LANCZOS)
                tile.alpha_composite(Image.open(out/name).resize((131,120),Image.Resampling.LANCZOS),(8,0))
                sheet.paste(tile,(pose*153,ch*120))
        sheet.save(source/f"suit-{suit}.png")


def argb(im):
    return Image.merge("RGBA",[im.getchannel(ch) for ch in "ARGB"]).tobytes()


def srgb(x):
    return round(255*(12.92*x if x<=.0031308 else 1.055*x**(1/2.4)-.055))


def pack():
    temp = assets/"vest.tmp"
    with temp.open("wb") as f:
        mesh = json.loads((source/"furniture.json").read_text())
        assert len(mesh)==8448
        for xyz, colors in mesh:
            for i in (0,3,6):
                rgb = colors[i:i+3]
                if rgb[0]>.9 and rgb[1]>.9 and rgb[2]<.1:
                    rgb = [1,.9,.4]
                else:
                    rgb = [x*(.45+.55*t) for x,t in zip(rgb,[.42,.66,.76])]
                f.write(struct.pack(">3f4B",*xyz[i:i+3],255,*map(srgb,rgb)))
        f.write(argb(Image.open(source/"prints.png")))
        index = f.tell()
        f.write(bytes(529*4))
        offsets = []
        for suit in range(11):
            sheet = Image.open(source/f"suit-{suit}.png")
            assert sheet.size==(1224,720)
            for y in range(0,720,120):
                for x in range(0,1224,153):
                    offsets.append(f.tell())
                    f.write(zlib.compress(argb(sheet.crop((x,y,x+153,y+120))), 9))
        offsets.append(f.tell())
        assert max(b-a for a,b in zip(offsets, offsets[1:])) <= 73728
        f.seek(index)
        f.write(struct.pack(">529I", *offsets))
    temp.replace(assets/"vest.bin")


if __name__=="__main__":
    pack()
