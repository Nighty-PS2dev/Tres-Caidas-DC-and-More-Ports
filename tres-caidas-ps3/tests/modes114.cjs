// Compare original mode parameters with the tables used by gm_goal.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const read=name=>fs.readFileSync(process.argv[2]+'/src/systems/'+name+'.js','utf8');
const line=read('modes').split('\n').find(s=>s.trim().startsWith('Ci = ['));
const modes=vm.runInNewContext(line.split('Ci = ')[1]);
const main=fs.readFileSync('src/main.cpp','utf8');
function table(name){
    const body=main.split(name+'[')[1].split('=')[1].split(';')[0];
    return JSON.parse(body.replaceAll('{','[').replaceAll('}',']'));
}
const ids=['rondas','tiempo','vidas','cinturon','infinito'];
const options=table('GM_OPTS'),sizes=table('GM_NOPTS'),defaults=table('gm_opt');
assert.equal(modes.length,ids.length);
for(let i=0;i<ids.length;i++){
    const m=modes[i];
    assert.equal(m.id,ids[i]);
    assert.deepEqual(Array.from(m.opts),options[i].slice(0,sizes[i]));
    assert.equal(m.def,defaults[i]);
    assert.equal(m.respawn,i!==0);
}
const loop=read('loop').replaceAll('__dependencies.','');
const end=loop.match(/runtime\.es>([\d.]+)\)\)\{if\(pi\.mode!=="rondas"\|\|Wi\[cn.winner\].caidas>=pi.goal/);
assert.ok(end);
assert.equal(+end[1],+main.match(/round_over_t=([\d.]+);/)[1]);
assert.ok(main.includes('plys[falls.won].wins<gm_goal()'));
console.log('Ci',sizes,'defaults',defaults,'end',end[1]);
