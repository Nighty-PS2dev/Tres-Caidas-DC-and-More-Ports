"""Rebuild the previous probe and inspect the actual crt1 linked by PS3DEV."""
from pathlib import Path
from contextlib import redirect_stdout
import sys,subprocess,io
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import build_vm as b
source=subprocess.check_output(["git","show","f483b77:tres-caidas-ps3/spu/probe.cpp"])
b.INIT=b.INIT.split(b"if make")[0]+b"""cat >spu/probe.cpp <<'EOF'
"""+source+b"""
EOF
make build/probe.elf
$PS3DEV/spu/spu/bin/objdump -d build/probe.elf
poweroff -f
"""
log=io.StringIO()
with redirect_stdout(log):
    try:b.run_vm()
    except RuntimeError as e:
        if "EBOOT" not in str(e):raise
lines=log.getvalue().splitlines()
start=next(i for i,s in enumerate(lines) if "stqr" in s and "$6," in s and "__ea_local_store" in s)
end=next(i for i,s in enumerate(lines) if i>start and "<main>" in s)
body="\n".join(s for s in lines[start:end+1] if s.strip())
assert "<atexit>" in body and all(f"${i},${77+i},0" in body for i in (3,4,5))
print(body)
