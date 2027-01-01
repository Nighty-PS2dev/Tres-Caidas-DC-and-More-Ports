// Run the unmodified method bodies from the user's V3 modules without WebGL.
const fs=require('node:fs'), path=require('node:path'), assert=require('node:assert/strict');
const read=name=>fs.readFileSync(path.join(process.argv[2],'src/systems',name+'.js'),'utf8');
const rows=require('node:child_process').execFileSync('build/presentation.exe',[],{encoding:'utf8',maxBuffer:8e6}).trim().split(/\r?\n/);
let line=0,values=0,max=0;
function check(expected,skip=0){
    const actual=rows[line++].split(' ').map(Number).slice(skip);
    assert.equal(actual.length,expected.length);
    expected.forEach((x,j)=>{
        const d=Math.abs(actual[j]-x);
        assert(d<.0001,'row '+line+' col '+j+': '+actual[j]+' vs '+x);
        max=Math.max(max,d);values++;
    });
}
const source=read('characters');
const HE=[0,1,2,3,4,5,6,7,17,18], Fd=(a,b,t)=>a+(b-a)*t;
const Rig=eval('(class {'+source.slice(source.indexOf('set(e,t,i,s){let r=this.tgt'),source.indexOf('}};',source.indexOf('update(e,t,i,s,r,a)'))+2)+')');
function vec(){return {set(x,y,z){Object.assign(this,{x,y,z});},setScalar(){}};}
const node=()=>({rotation:vec(),scale:vec(),position:vec()});
for(let i=0;i<6;i++)for(let action=0;action<=6;action++){
    const f=Object.assign(new Rig(),{i,b:Array.from({length:19},node),cur:Array(57).fill(0),tgt:Array(57).fill(0),
        fest:['brazos','cumbia','forzudo','trompo','lagartijas','maroma'][action],
        fc:{tb:100,bl:0,cL:1,cR:1,cx:0,cy:0,cb:0,cj:0,ez:0,vz:0,ex:0,vx:0,lz:0,ly:.6,lx:0},
        group:node(),squash:node(),chair:{},look:.1,sq:1,sqv:0,phase:0,yaw:0});
    f.group.position.y=0;f.b[0].position.y=.6;
    for(let k=0;k<180;k++){
        const t=Number(rows[line].split(' ')[0]),dt=k%9===0?.045:.017;
        if(action===6){
            const j=k%9;
            f.update({scale:1,yaw:0,y:0,vx:4,vz:2,vy:k%2?-3:3,grounded:j===0,dashT:j===1?.1:0,
                slam:j===2,stun:j===3?.2:0,flat:j===4?.08:0,out:j===5,pu:j===6?2:-1,knock:0},0,0,0,t,dt);
        }else f.idle(t,dt,'win');
        check([...HE.flatMap(id=>f.cur.slice(3*id,3*id+3)),f.b[0].position.y,f.sq,f.fc.cL,f.fc.cR,f.fc.cb,f.fc.cj,f.b[16].rotation.z],1);
    }
}
const random=rows[line++].trim().split(' ').map(Number),originalRandom=Math.random;
let consumed=0,blinks=0;
Math.random=()=>random[consumed++];
for(let i=0;i<6;i++){
    const f=Object.assign(new Rig(),{i,b:Array.from({length:19},node),cur:Array(57).fill(0),tgt:Array(57).fill(0),
        fc:{tb:1+i*.7,bl:0,cL:1,cR:1,cx:0,cy:0,cb:0,cj:0,ez:0,vz:0,ex:0,vx:0,lz:0,ly:.6,lx:0},
        group:node(),squash:node(),chair:{},look:.1,sq:1,sqv:0,phase:0,yaw:0});
    f.b[0].position.y=.6;
    for(let k=0;k<288;k++){
        const j=k%2?(k>>1)%12:Math.floor(k/24),dt=k%3?.015625:.0390625;
        const t=Number(rows[line].split(' ')[0]),y=j===10?-.7:0;
        f.update({scale:1.25,inv:.55,yaw:j*.62,y,vx:3,vz:4,vy:j===9?-3:3,grounded:j===0,
            dashT:j===1?.1:0,slam:j===2,stun:j===3?.2:0,flat:j===4?.08:j===11?.18:0,
            out:j===5,pu:j===6?2:-1,knock:j===7?.06:0},0,y,0,t,dt);
        if(f.fc.bl>0)blinks++;
        check([...HE.flatMap(id=>f.cur.slice(3*id,3*id+3)),f.b[0].position.y,f.sq,f.yaw,
            1.25*f.squash.scale.y,f.fc.tb,f.fc.bl,f.b[8].scale.y,f.b[9].scale.y,
            f.b[12].rotation.x,f.b[13].scale.y,f.b[16].rotation.z],1);
    }
}
Math.random=originalRandom;
assert(blinks && consumed<random.length);
console.log({blinks,consumed});
const __dependencies={Ut:{aspect:4/3},pi:{respawn:true}},ts=vec(),Vs=vec();
let He,Li,es=.75;
const frame=eval('('+read('runtime').match(/function F3\(\).*$/m)[0]+')');
for(let b=0;b<32;b++){
    __dependencies.Wi=[[-12,6,0],[8,-14,1],[3,2,0]].map(([x,z,lives],j)=>({x,z,lives,on:true,out:b&(1<<j)}));
    He=b&16?'intro':b&8?'end':'play';
    frame();assert.equal(Li,34);
    check([Vs.x,Vs.y,Vs.z,ts.x,ts.y,ts.z]);
}
const draw=read('draw');
const position=draw.slice(draw.indexOf('P=A=>')+2,draw.indexOf(',R={on:'));
const init=draw.slice(draw.indexOf('  fi ='),draw.indexOf('  T3 ='));
const sample=Function('v','M','A','let fi,i0,Vy,Wy,qu,Wl,ql,r0,a0,gg,s0;'+init+'let x=(v+M)/(ql/2+r0+a0/gg);return ('+position+')(A)');
for(let n=18;n<=22;n++)for(const m of [0,.44])for(let i=0;i<=120;i++)check([sample(n,m,i*.05)]);
assert.equal(line,rows.length);
console.log({line,values,max});
