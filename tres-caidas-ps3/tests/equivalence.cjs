// Exercise the actual local bundle without loading its DOM, audio or WebGL.
const fs=require('node:fs'), vm=require('node:vm'), cp=require('node:child_process');
const path=require('node:path'),assert=require('node:assert/strict');
const html=fs.readFileSync('../original/tres-caidas.html','utf8');
const root=process.argv[2];
const read=name=>fs.readFileSync(path.join(root,'src',name),'utf8');
const system=name=>read('systems/'+name+'.js').replaceAll('\r','');
const part=(s,a,b)=>{
 const i=s.indexOf(a),j=s.indexOf(b,i+1);
 assert.ok(i>=0&&j>i,a+' ... '+b);
 return s.slice(i,j);
};
// Expose module-local bindings only inside the isolated test context.
const core=root?system('simulation').replace(/^import .*$/m,'function ih(){}')
 .replace(/^export /gm,'').replace(/^let (\w+);$/gm,'var $1;')+'\ninitializeSimulation();':html.slice(html.indexOf('var uv=.008'),html.indexOf('var tt=',html.indexOf('function tm(')));
const ctx=vm.createContext({});
vm.runInContext(core,ctx,{timeout:3000});
const tmp=fs.mkdtempSync(path.resolve('build/check-'));
fs.mkdirSync(path.join(tmp,'build'));
let lines,missions;
try{
 missions=cp.execFileSync(path.resolve('build/account_test.exe'),[],{cwd:tmp,encoding:'utf8'}).trim().split(/\r?\n/);
 for(const f of ['perfil-a.dat','perfil-b.dat'])fs.unlinkSync(path.join(tmp,'build',f));
 lines=cp.execFileSync(path.resolve('build/reference.exe'),[],{cwd:tmp,encoding:'utf8'}).trim().split(/\r?\n/);
}finally{
 for(const f of ['perfil-a.dat','perfil-b.dat'])fs.rmSync(path.join(tmp,'build',f),{force:true});
 fs.rmdirSync(path.join(tmp,'build'));fs.rmdirSync(tmp);
}
let row=0,fields=0;
function check(name,expected){
 const native=lines[row++].trim().split(/\s+/).map(Number);
 assert.equal(native.length,expected.length);
 expected.forEach((v,j)=>{
   assert.ok(Math.abs(native[j]-v)<.0001,name+' row '+row+' field '+j+': '+native[j]+' vs '+v);
   ++fields;
 });
}
const {at,Nt,Pe,Cr,Ir}=ctx;
ctx.DT(135);
for(let k=0;k<256;k++){
 for(let j=0;j<2;j++){
  const s=at[j];ctx.mv(s,j?.94:0,j?.21:0,0);
  s.yaw=0;s.pu=((k>>(j*2))&3)-1;s.mass=s.pu===1?2.4:1;
  s.dashT=k&(16<<j)?.18:0;s.dashCd=.7;s.dashX=j?-1:k&64?-1:1;s.dashZ=0;
  s.vx=j?-2:4;s.inv=j&&k&128?.1:0;
 }
 ctx.Yp(at[0],at[1]);
 check('Yp',at.slice(0,2).flatMap(s=>[s.x,s.y,s.z,s.vx,s.vy,s.vz,s.dashT,s.dashCd,s.stun,s.inv,s.lastHit,s.dashHit,s.pu]));
}
for(const s of at)s.on=true;
ctx.gu();ctx.DT(997);
for(let i=0;i<16;i++){
 const s=at[i%3];ctx.em(s);check('em',[s.x,s.y,s.z,s.safe]);
}
ctx.DT(32);
for(let i=0;i<5;i++){ctx.yv();check('yv',[Pe.tilesLeft,Pe.collapseIn,...Nt.map(t=>t.t)]);}
ctx.gu();ctx.DT(987);
at.forEach((s,j)=>ctx.mv(s,j,0,0));
ctx.zT({x:0,y:.72,z:0,last:1});
check('zT',[Pe.tilesLeft,...at.flatMap(s=>[s.vx,s.vy,s.stun,s.lastHit]),...Cr.slice(0,2).flatMap(i=>[i.x,i.z,i.type])]);
Object.assign(at[0],{out:true,outT:1,jump:true,tomCd:0,ax:0,az:0});Pe.active=true;
ctx.GT(at[0],1/120);
const shots=core.slice(core.indexOf('for(let i of Ir)if(i.on)',core.indexOf('function tm(')),core.indexOf('skStep(n);',core.indexOf('function tm(')));
assert.ok(shots.length>100);
vm.runInContext('function shot(n){'+shots+'}',ctx);
for(let i=1;i<=87;i++){
 ctx.shot(1/120);
 if(i%10===0||i===87)check('Ir',[Ir[0].x,Ir[0].y,Ir[0].z,at[1].vx,at[1].vy,at[1].lastHit]);
}
const extract=(a,b)=>html.slice(html.indexOf(a),html.indexOf(b,html.indexOf(a)));
vm.runInContext(root?part(system('scenarios'),'  _u =','  dn ='):extract('var _u=(n,e)=>Math.max(Math.abs(n)','var dn=-13'),ctx);
for(const map of ctx.Ln){
 ctx.xl(map.sim);ctx.gu();Pe.active=true;
 check('mu '+map.id,[Pe.tilesLeft,+Pe.ropes,...Nt.map(t=>t.state)]);
 const s=at[0];ctx.mv(s,4,0,0);s.grounded=true;s.coyote=.1;
 for(let j=0;j<40;j++){
  s.ix=0;s.iz=1;s.jump=j===10;ctx.BT(s,1/120);
  if(j%10===9)check('BT '+map.id,[s.x,s.y,s.z,s.vx,s.vy,s.vz]);
 }
}
ctx.gu();Pe.active=true;ctx.DT(585);
for(let j=1;j<=1200;j++){
 ctx.skStep(1/120);
 if(j%60===0){
   const b=ctx.PAN,k=ctx.SK[0];
   check('skStep',[+!!b,b?.x??0,b?.y??0,b?.z??0,ctx.SK.length,k?.x??0,k?.z??0,k?['tumba','salir','caza','golpe','caer','roto'].indexOf(k.ph):0]);
 }
}
if(root){
 const bp=system('battlePass'),progress=system('progress');
 ctx.data=JSON.parse(read('data/battle-pass.json'));
 ctx.catalog=JSON.parse(read('data/catalog.json'));
 vm.runInContext(`
 var BP_TIERS=data.tiers,BP_QUEST_DEFS=data.quests,BP_MAX=data.max,BP_XP_PER=data.xpPer;
 var __dependencies={Fr:catalog.suits,Or:catalog.celebrations,It:{snd(){}},Ln:[],Ws:0,Vi(){}};
 function bpSyncBadges(){} function bpConfetti(){} function bpToast(){}
 function bpUpdateCardStates(){} function bpRenderSpot(){}
 ${part(progress,'function Cy','export const')}
 ${progress.slice(progress.indexOf('export function initializeProgress')).replace('export ','')}
 var nt,qd,t3,cr,zu;
 initializeProgress(__dependencies);
 __dependencies.progress={nt,zu,cr};
 __dependencies.bpOnMatch=bpOnMatch;
 ${part(bp,'function bpDefaultState','\n}')} }
 ${part(bp,'function bpGrant','function bpBuyTier')}
 ${part(bp,'function bpBumpQ','export const __bindings')}
 ${part(bp,'  bpIsClaimed =','  _bpArt =')}
 nt.bp=bpDefaultState();
 `,ctx);
}else vm.runInContext('var nt={coins:200,level:1,lvl:1,xp:0,crowns:Array(6).fill(0)},zu=()=>{},It={snd(){}},Ln=[],Ws=0;function bpConfetti(){}function bpToast(){}function bpSyncBadges(){};var '+extract('qd=n=>100+50*n','cr=(n,e)=>')+'dummy=0;'+extract('function Cy(n,e,t)','/*')+extract('const BP_MAX','if(!nt.bp')+';nt.bp=bpDefaultState();'+extract('function bpAddXP','function bpBuyTier')+extract('function bpBumpQ','function bpRenderQuests'),ctx);
for(let k=0;k<46;k++){
 ctx.Cy(k%4-1,k%17,k);const p=ctx.nt;
 check('Cy',[p.coins,p.lvl,p.xp,p.crowns[0],p.bp.lvl,p.bp.xp]);
}
if(!root)vm.runInContext(extract('function bpGrant','function bpClaim('),ctx);
const catalog=root?[ctx.catalog.suits,ctx.catalog.celebrations]:vm.runInNewContext('var '+extract('Fr=[{id:"original"','pm=[')+'end=0;[Fr,Or]');
ctx.cr=(k,id)=>ctx.nt.own[k].includes(id);
const bits=(kind,list)=>list.reduce((mask,item,i)=>mask+(ctx.cr(kind,item.id)?2**i:0),0);
for(let i=0;i<24;i++){
 const p=ctx.nt;
 p.coins=200;p.bp=ctx.bpDefaultState();
 p.own={t:['original','rayo'],f:['brazos','cumbia']};
 ctx.bpGrant(vm.runInContext('BP_TIERS['+(i%12)+'].'+(i>=12?'gold':'free'),ctx));
 const names=['','ofrenda','','','picado','','cempasuchil_t','','vela'];
 check('bpGrant',[p.coins,bits('t',catalog[0]),bits('f',catalog[1]),names.indexOf(p.bp.activeTitle),names.indexOf(p.bp.activeFrame)]);
}
for(const q of vm.runInContext('BP_QUEST_DEFS',ctx))check(q.id,[q.goal,q.xp]);
if(root){
 const mask=levels=>levels.reduce((a,b)=>a|(1<<(b-1)),0);
 const names=['','ofrenda','','','picado','','cempasuchil_t','','vela'];
 for(const gold of [false,true])for(let lvl=1;lvl<=12;lvl++){
  const p=ctx.nt;
  p.coins=200;p.own={t:['original','rayo'],f:['brazos','cumbia']};
  const b=p.bp=Object.assign(ctx.bpDefaultState(),{lvl,gold});
  ctx.bpClaimAll();ctx.bpClaimAll();
  check('bpClaimAll',[p.coins,bits('t',catalog[0]),bits('f',catalog[1]),
   names.indexOf(b.activeTitle),names.indexOf(b.activeFrame),
   mask(b.claimedFree),mask(b.claimedGold),b.quests.q_claim.p]);
 }
}else assert.equal(lines.splice(row).length,24);
assert.equal(row,lines.length);
console.log('OK',row,'cases,',fields,'values compared against',root?'V3 modules':'original HTML');

if(root){
 // Render V3 cards into a minimal action surface. Follow the actual onclick
 // handlers through +1, claim and removal of the claimed card's button.
 const buttons=new Map();
 ctx.document={createElement(tag){
   if(tag==='button')return {};
   const card={querySelector(){return {append(btn){card.btn=btn;},insertAdjacentHTML(){}};}};
   return card;
 }};
 const wrappers={};
 ctx.__dependencies.ui={It:{snd(){}},Ye(key){
   return wrappers[key]??={append(card){buttons.set(buttons.size,card.btn);}};
 }};
 ctx.__dependencies.battlePass={BP_QUEST_DEFS:ctx.data.quests,bpAddXP:ctx.bpAddXP,bpBumpQ:ctx.bpBumpQ,
    bpConfetti(){},bpUpdateCardStates(){}};
 ctx.nt.bp=ctx.bpDefaultState();
 vm.runInContext(part(system('battlePassView'),'function bpRenderQuests','function bpSelectTier'),ctx);
 for(const line of missions){
   const actual=line.split(' ').map(Number),i=actual[0];
   buttons.clear();ctx.bpRenderQuests();
   buttons.get(i).onclick();
   const b=ctx.nt.bp,qs=ctx.data.quests.map(d=>b.quests[d.id]);
   const done=qs.reduce((mask,q,j)=>mask|(+!!q.c<<j),0);
   assert.deepEqual(actual,[i,qs[i].p,done,b.lvl,b.xp]);
   buttons.clear();ctx.bpRenderQuests();
   assert.equal(!!buttons.get(i),!qs[i].c);
 }
 console.log('OK',missions.length,'quest actions against battlePassView');
}
