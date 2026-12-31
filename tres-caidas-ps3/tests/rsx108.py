"""Check emitted RSXS file bounds and the dressing program interface."""
from pathlib import Path
from struct import unpack_from

assets = Path(__file__).resolve().parents[1] / "assets"
for suffix, kind in [("vp", 0x10001), ("fp", 0x10002)]:
    raw = (assets / ("dressing." + suffix + "o")).read_bytes()
    magic, profile, size, code, length, table, counts, constants, names, inputs, outputs = unpack_from(">11I", raw)
    assert magic == 0x52535853 and profile == kind and size == len(raw)
    assert code % 16 == length % 16 == 0 and 0 < length <= table-code
    assert table <= names < size
    strings = raw[names:].split(b"\0")
    assert {b"COLOR0", b"TEXCOORD0", b"TEXCOORD1"} <= set(strings)
    if suffix=="vp":
        assert inputs == 9 and outputs & 0xc001 == 0xc001
        assert {b"ATTR0", b"ATTR3", b"POSITION", b"sun"} <= set(strings)
        assert all(("vp[%d]" % i).encode() in strings for i in range(4))
    else:
        assert outputs >> 16 == 3 and b"WPOS" in strings
    print(suffix, size, "bytes,", length//16, "program slots")
