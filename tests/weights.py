"""Small isolated cartridge workloads. Assemble via the public pack format."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path("tools").resolve()))
import modpack as mp
import bytecode as bc
rom=Path("build/empty.gba").read_bytes()
def make(name,body,permissions=()):
    m=dict(id="lab:"+name,name=name,author="OpenSP",version="0.3.0",type="script",api=2,
           capabilities=list(permissions))
    code=body+[("RET",0)]
    pack=bc.assemble(m,[1026,21,1024,7,8,2,3],[0],0,[],[255]*4+[0]+[255]*5,[code])
    (Path("build")/(name+".gba")).write_bytes(mp.repackage(rom,[pack]))
    print(name,len(code),"words",bc.weight(code),"weight")
c=lambda x:("CONST",x)
save=("SAVE",0)
make("idle",[])
for op in ["ADD","DIV","MUL"]:
    make(op.lower(),[("STATE",0),c(3),(op,0),save]*15)
xyz=[c(0),c(1),c(2)]
make("get",(xyz+[("GET",0),save])*12,["read"])
# Eight ticks between commits. Toggle in lockstep with the cooldown.
make("restore",xyz+[("TICKS",0),c(4),("DIV",0),c(5),("MOD",0),c(6),("MUL",0),("SET",0)],["write"])
