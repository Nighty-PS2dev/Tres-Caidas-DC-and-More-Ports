const fs=require('fs'),vm=require('vm'),assert=require('assert/strict');
const ctx=vm.createContext({});
vm.runInContext(fs.readFileSync(process.argv[2]+'/src/systems/simulation.js','utf8').replaceAll('\r','')
    .replace(/^import .*$/m,'function ih(){}').replace(/^export /gm,'').replace(/^let (\w+);$/gm,'var $1;')+'\ninitializeSimulation();',ctx);
const {at,Nt,Pe,fu}=ctx;
const rows=require('child_process').execFileSync('build/falls.exe',[],{encoding:'utf8'}).trim().split(/\r?\n/);
let line=0,values=0,max=0;
for(const mode of ['rondas','tiempo','vidas','cinturon','infinito'])for(let seed=1;seed<=48;seed++){
    ctx.xl({mode,respawn:mode!=='rondas'});
    at.forEach(s=>s.on=true);
    ctx.gu();ctx.DT(seed);
    Nt[3].state=1;Nt[7].state=2;Pe.tilesLeft-=2;
    Pe.golden=mode==='tiempo'&&seed%4===1;Pe.holder=mode==='cinturon'?seed%3:-1;
    at.forEach((s,i)=>{
        ctx.mv(s,i-1,0,-10);
        Object.assign(s,{lives:mode==='vidas'?1:-1,caidas:0,pts:0,tumbados:0});
    });
    for(let j=0;j<1+seed%3;j++){
        const i=(Math.floor(seed/3)+j)%3;
        at[i].lastHit=seed%2?(i+1)%3:-1;
        ctx.HT(at[i]);
    }
    const expected=[Pe.alive,Pe.holder,Pe.winner,Pe.tilesLeft,Nt[3].state,Nt[7].state,fu.n,
        ...at.flatMap(s=>[s.lives,s.caidas,s.tumbados,s.pts,+s.out,s.x,s.y,s.z,s.safe,s.tomCd]),
        ...fu.q.slice(0,fu.n).flatMap(e=>[['out','back','win','belt'].indexOf(e.t),e.a,e.b,e.x,e.y,e.z,e.v])];
    const actual=rows[line++].trim().split(' ').map(Number);
    assert.equal(actual.length,expected.length);
    expected.forEach((v,i)=>{
        const err=Math.abs(actual[i]-v);
        assert(err<.0001,[mode,seed,i,actual[i],v].join(' '));max=Math.max(max,err);values++;
    });
}
assert.equal(line,rows.length);
console.log({line,values,max});
