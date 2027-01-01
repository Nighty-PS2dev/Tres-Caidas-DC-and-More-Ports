"""Run the scalar animation expressions from both supplied shader sources in Node."""
from pathlib import Path
import subprocess,sys,struct
def bindings(name,expected,base):
    b=Path("assets/"+name+".vpo").read_bytes()
    assert b[:4]==b"RSXS"
    o,c,d,t=struct.unpack_from(">4I",b,20)
    slots={}
    for i in range(c>>16):
        k,_,_,_,slot,_,_=struct.unpack_from(">7I",b,o+28*i)
        slots[b[t+k:].split(b"\0")[0].decode()]=slot
    for n,v in expected.items():assert slots[n]==v,(n,slots[n])
    assert all(struct.unpack_from(">I",b,d+i*20)[0]>=base for i in range(c&65535))
vp={"vp[%d]"%i:i for i in range(4)}
bindings("rigid",dict(vp,p=0,n=2,rgb=3,row0=8,row1=9,row2=10,tint=11),4)
bindings("stands",{**vp,"clock":4,"accent":5,"fog":6,"hi":7,
                   "p":0,"normal":2,"seat":8,"rnd":9,"geo":10,"shirt":11},8)
for name,offset in [("model",3),("world",0)]:
    bindings(name,{"uv":4,"mask":5,"eye":4+offset,"style":5+offset,"bounce":6+offset,"cloth":4},7+offset)
for name,key in [("fabric","pattern"),("fabric_game","pattern"),("canvas","canvas"),("dressing","atlas")]:
    b=Path("assets/"+name+".fpo").read_bytes()
    o,c,d,t=struct.unpack_from(">4I",b,20)
    slots={}
    for i in range(c>>16):
        k,_,_,_,slot,_,_=struct.unpack_from(">7I",b,o+28*i)
        slots[b[t+k:].split(b"\0")[0].decode()]=slot
    assert slots[key]==1 and 2<=b[46]<=8
old=(Path(sys.argv[1])/"src/systems/scenarios.js").read_text(encoding="utf8").split("function Pv(")[1]
src=Path("shaders/stands.vp").read_text()
a=old[old.index("float jump"):old.index("p *=")]
a=a.replace("vec3 p = position;","let p={...position};").replace("distance(aOff.xz, uRip[i].xy)","dist(aOff,uRip[i])")
b=src[src.index("float jump"):src.index("p.xyz*=")].replace("seat.xyz","seat")
program="""
const {abs,sin,pow,max,min,exp,hypot}=Math,dist=(a,b)=>hypot(a.x-b.x,a.z-b.y);
const clamp=(x,a,b)=>max(a,min(x,b)),saturate=x=>clamp(x,0,1),mix=(x,y,t)=>x+t*(y-x);
let error=0,seed=118;let jumps=process.argv[2]?require("fs").readFileSync(process.argv[2],"utf8").trim().split(/\\s+/).map(Number):null;
function rand(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
for(let k=0;k<10000;k++){
 let uTime=rand()*8,uEar=k%2,uHype=rand(),ang=rand()*6-3,d0=rand()*46,aOff={x:d0*sin(ang),z:d0*Math.cos(ang)};
 let aR={x:rand(),y:rand(),z:rand(),w:rand()},color={b:(k>>1)%2},position={x:rand(),y:rand()*2,w:color.b};
 let uRip=[0,1,2].map(i=>({x:rand()*4,y:rand()*4,z:i==2?-99:rand()*6}));
 function original(){OLD;return [jump,arms,p.x,p.y]}
 let clock={x:uTime,y:uHype,z:uEar},geo={x:ang,y:d0>=10?.9:0},seat=aOff,rnd={...aR,x:2.4+2.2*aR.x,y:aR.y*40};
 let rip=uRip.map(r=>({...r,w:+(r.z>=0&&uTime>r.z&&uTime-r.z<5)}));
 if(!jumps){console.log(uTime,uHype,aOff.x,aOff.z,rnd.x,rnd.y,rnd.z,ang,geo.y,...uRip.flatMap(r=>[r.x,r.y,r.z]));continue;}
 rnd.x=jumps[k];
 function port(){let p={...position};NEW;return [jump,arms,p.x,p.y]}
 let ref=original(),got=port();
 for(let i=0;i<4;i++)error=max(error,abs(ref[i]-got[i]));
}
if(jumps && jumps.length!==10000)process.exit(2);
if(jumps)console.log("RSXS bindings OK, 10000 animation samples, max absolute error",error);
if(!(error<0.00005))process.exit(1);
"""
program=(program.replace("OLD",a).replace("NEW",b)).replace("float ","let ").replace("int i","let i")
subprocess.run(["g++","-O2","-std=gnu++11","-Isrc","tests/motion119.cpp","-o","build/motion119.exe"],check=True)
inputs=subprocess.run(["node","-"],input=program,text=True,capture_output=True,check=True).stdout
with open("build/jumps119.txt","w") as out:
    subprocess.run(["build/motion119.exe"],input=inputs,text=True,stdout=out,check=True)
subprocess.run(["node","-","build/jumps119.txt"],input=program,text=True,check=True)
