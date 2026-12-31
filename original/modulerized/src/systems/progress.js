/**
 * Extracted progress system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let Ey;
let Ay;
let Ty;
let nt;
let zu;
let qd;
let t3;
let cr;

function Ry(n,e){if(nt.coins<e)return!1;nt.coins-=e;for(let[t,i]of n)cr(t,i)||nt.own[t].push(i);return zu(),!0}

function Cm(n,e,t){return cr(e,t)?(nt.wear[e][n]=t,typeof __dependencies.bpBumpQ==="function"&&__dependencies.bpBumpQ("q_equip",1),zu(),!0):!1}

function Cy(n,e,t){let i=e||t>20?Math.min(160,40+10*e):0,s=0;for(n>=0&&nt.crowns[n]++,nt.xp+=i;nt.xp>=qd(nt.lvl);)nt.xp-=qd(nt.lvl),nt.lvl++,s++;nt.coins+=i+s*t3;if(typeof __dependencies.bpOnMatch==="function")__dependencies.bpOnMatch(n,e,t,i);return zu(),{coins:i,ups:s}}

export const __bindings = {
  get Cm() { return Cm; },
  set Cm(value) { Cm = value; },
  get Cy() { return Cy; },
  set Cy(value) { Cy = value; },
  get Ry() { return Ry; },
  set Ry(value) { Ry = value; },
  get cr() { return cr; },
  set cr(value) { cr = value; },
  get nt() { return nt; },
  set nt(value) { nt = value; },
  get qd() { return qd; },
  set qd(value) { qd = value; },
  get zu() { return zu; },
  set zu(value) { zu = value; },
};

export function initializeProgress(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  Ey = "tres-caidas-perfil";
  Ay = n=>n.map(e=>e.id);
  Ty = n=>Ay(n.filter(e=>!e.price&&!e.bpOnly));
  nt = {coins:200,xp:0,lvl:1,crowns:Array(6).fill(0),own:{t:Ty(__dependencies.Fr),f:Ty(__dependencies.Or)},wear:{t:Array(6).fill("original"),f:Array(6).fill("brazos")}};
  try{let n=JSON.parse(localStorage.getItem(Ey)),e=t=>Number.isFinite(t)&&t>=0;if(n&&e(n.coins)&&e(n.xp)&&n.lvl>=1){nt.coins=n.coins|0,nt.xp=n.xp|0,nt.lvl=n.lvl|0,nt.crowns=nt.crowns.map((t,i)=>e(n.crowns?.[i])?n.crowns[i]|0:0);for(let[t,i]of[["t",__dependencies.Fr],["f",__dependencies.Or]]){let s=Ay(i);nt.own[t]=[...new Set([...nt.own[t],...(n.own?.[t]||[]).filter(r=>s.includes(r))])],nt.wear[t]=nt.wear[t].map((r,a)=>nt.own[t].includes(n.wear?.[t]?.[a])?n.wear[t][a]:r)}if(n.bp&&typeof n.bp==="object")nt.bp=n.bp}}catch{}
  zu = ()=>{try{localStorage.setItem(Ey,JSON.stringify(nt))}catch{}};
  qd = n=>100+50*n;
  t3 = 100;
  cr = (n,e)=>nt.own[n].includes(e);
}
