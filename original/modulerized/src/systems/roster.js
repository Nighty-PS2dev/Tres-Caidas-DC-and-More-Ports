/**
 * Extracted roster system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let ht;
let Ri;
let Em;
let ti;
let kr;
let ni;
let Am;

function Fu(n,e){ht[n]=e,__dependencies.input.Kt[n]=!0,ti.last=n,ti.turn=-1}

function vy(n){let e=kr(n);if(e>=0){if(ti.turn>=0&&ti.turn!==e&&__dependencies.input.Kt[ti.turn]){let s=ti.turn,r=ht[s];return ht[e]=r,Fu(s,n),s}return Ou(e),-1}let t=Am(),i=t>=0?t:ti.last;return Fu(i,n),i}

function xo(n){if(__dependencies.input.Kt[n])return!1;let e=kr(Em[n])<0?Em[n]:Ri.find(t=>kr(t)<0);return Fu(n,e),!0}

function Rm(n,e){let t=Ri.indexOf(ht[n]);do t=(t+e+Ri.length)%Ri.length;while(kr(Ri[t])>=0&&Ri[t]!==ht[n]);return Ri[t]===ht[n]?!1:(Fu(n,Ri[t]),!0)}

function Ou(n){__dependencies.input.Kt[n]=!1,ht[n]=-1,ti.turn===n&&(ti.turn=-1)}

function yy(n,e){let t=kr(e);if(t!==n){if(t>=0){let i=ht[n];i<0?Ou(t):ht[t]=i}Fu(n,e)}}

export const __bindings = {
  get Am() { return Am; },
  set Am(value) { Am = value; },
  get Ou() { return Ou; },
  set Ou(value) { Ou = value; },
  get Ri() { return Ri; },
  set Ri(value) { Ri = value; },
  get Rm() { return Rm; },
  set Rm(value) { Rm = value; },
  get ht() { return ht; },
  set ht(value) { ht = value; },
  get kr() { return kr; },
  set kr(value) { kr = value; },
  get ni() { return ni; },
  set ni(value) { ni = value; },
  get ti() { return ti; },
  set ti(value) { ti = value; },
  get vy() { return vy; },
  set vy(value) { vy = value; },
  get xo() { return xo; },
  set xo(value) { xo = value; },
  get yy() { return yy; },
  set yy(value) { yy = value; },
};

export function initializeRoster(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  ht = [-1,-1,-1];
  Ri = [0,3,1,4,5,2];
  Em = [0,1,2];
  ti = {turn:-1,last:0};
  kr = n=>ht.indexOf(n);
  ni = n=>__dependencies.geometry._t[ht[n]<0?Em[n]:ht[n]];
  Am = ()=>ti.turn>=0?ti.turn:__dependencies.input.Kt.indexOf(!1)>=0?__dependencies.input.Kt.indexOf(!1):-1;
}
