const fs=require('fs'),vm=require('vm'),assert=require('assert/strict');
const read=n=>fs.readFileSync(process.argv[2]+'/src/systems/'+n+'.js','utf8').replaceAll('\r','');
const ctx=vm.createContext({});
vm.runInContext(read('simulation').replace(/^import .*$/m,'function ih(){}')
    .replace(/^export /gm,'').replace(/^let (\w+);$/gm,'var $1;')+'\ninitializeSimulation();',ctx);
const {ca,Us,gl,Pe,at,fu}=ctx;
ctx.gu(); Pe.active=Pe.ropes=true;
const src=read('scenarios');
const body=src.slice(src.indexOf('let x=[0,0,0],M=[0,0,0],S=0;return{group:d')).split('\n')[0].slice(0,-1);
const u={value:ca.map(n=>({x:0,y:0,z:n.x,w:n.z}))};
const Dv=Function('u','__dependencies','let d={};'+body)(u,{ca,gl});
const rows=require('child_process').execFileSync('build/rope.exe',[],{encoding:'utf8',maxBuffer:8e6}).trim().split(/\r?\n/);
let line=0,max=0,count=0;
function check(expected){
    const actual=rows[line++].trim().split(' ').map(Number);
    assert.equal(actual.length,expected.length);
    expected.forEach((v,i)=>{
        const err=Math.abs(actual[i]-v);
        assert(err<.0001,[line,i,actual[i],v].join(' '));
        max=Math.max(max,err);count++;
    });
}
for(let side=0;side<3;side++)for(let j=-2;j<=2;j++)for(let dash=0;dash<2;dash++){
    const {x,z}=ca[side],s=at[0];
    ctx.mv(s,x*7.7-z*j*2.2,z*7.7+x*j*2.2,0);
    Object.assign(s,{grounded:true,coyote:.1,vx:x*11,vz:z*11,dashT:dash*.1,dashX:x,dashZ:z});
    fu.n=0; ctx.BT(s,1/120);
    check([s.x,s.z,s.vx,s.vz,s.knock,s.dashT,s.dashX,s.dashZ]);
    const hit=fu.q.slice(0,fu.n).find(e=>e.t==='rope');
    Dv.pluck(hit.b,hit.x,hit.z,hit.v);
    for(let t=0;t<60;t++){
        Dv.update(.016,t>=30,t*.016);
        const q=u.value[side],c=Math.max(-.85,Math.min(.85,q.y)),expected=[];
        for(let level=0;level<3;level++)for(let k=0;k<=18;k++){
            const v=k/9-1,w=v<c?(v+1)/(c+1):(1-v)/(1-c);
            const r=Us+q.x*Math.sin(w*1.5708),l=v*(gl-.1);
            expected.push(x*r-z*l,.42*(level+1),z*r+x*l);
        }
        check(expected);
    }
}
assert.equal(line,rows.length);
console.log({line,count,max});
