/**
 * Extracted modes system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let _y;
let Ci;
let by;
let gn;
let My;
let ji;
let Sa;

function Sy(n){gn.i=(n+Ci.length)%Ci.length,My()}

function wy(n){let e=ji().opts.length;return e?(gn.opt[gn.i]=(n+e)%e,My(),!0):!1}

export const __bindings = {
  get Ci() { return Ci; },
  set Ci(value) { Ci = value; },
  get Sa() { return Sa; },
  set Sa(value) { Sa = value; },
  get Sy() { return Sy; },
  set Sy(value) { Sy = value; },
  get gn() { return gn; },
  set gn(value) { gn = value; },
  get ji() { return ji; },
  set ji(value) { ji = value; },
  get wy() { return wy; },
  set wy(value) { wy = value; },
};

export function initializeModes(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  _y = ["","una","dos","tres","cuatro","cinco","seis","siete"];
  Ci = [{id:"rondas",name:"RONDAS",text:"El \xFAltimo en pie gana la ronda. El primero en juntarlas se lleva el cintur\xF3n.",opts:[1,3,5],def:1,unit:n=>n===1?"1 ronda":n+" rondas",col:"Rondas",title:n=>n===1?"a una sola ronda":`con ${_y[n]} rondas ganadas`,respawn:!1},{id:"tiempo",name:"CONTRARRELOJ",text:"Tumbar a alguien suma un punto y caerte solo te quita uno. Gana quien lleve m\xE1s cuando suene la campana.",opts:[1,2,3,5],def:1,unit:n=>n+" min",col:"Puntos",title:n=>n===1?"en un minuto":`en ${_y[n]} minutos`,respawn:!0},{id:"vidas",name:"VIDAS",text:"Cada vez que caes pierdes una vida. Gana el \xFAltimo al que le queden.",opts:[3,5,7],def:0,unit:n=>n+" vidas",col:"Vidas",title:()=>"con vidas de sobra",respawn:!0},{id:"cinturon",name:"CINTUR\xD3N",text:"P\xF3ntelo para sumar segundos. Si te dan un tope o una plancha, te lo quitan.",opts:[20,30,60],def:1,unit:n=>n+" s",col:"Segundos",title:n=>`con el cintur\xF3n puesto ${n} segundos`,respawn:!0},{id:"infinito",name:"TIEMPO INFINITO",text:"Sin reloj y sin final: caes y regresas. Para cerrar la cuenta, pongan pausa y elijan Terminar lucha.",opts:[],def:0,unit:()=>"Sin final",col:"Puntos",title:()=>"",respawn:!0}];
  by = "tres-caidas-modo";
  Ci[0].long=n=>n===1?"Una sola ronda":`A ${n} rondas ganadas`;
  Ci[1].long=n=>n===1?"Un minuto":n+" minutos";
  Ci[2].long=n=>n+" vidas por cabeza";
  Ci[3].long=n=>n+" segundos con el cintur\xF3n";
  Ci[4].long=()=>"Sin reloj y sin final";
  gn = {i:0,opt:Ci.map(n=>n.def)};
  try{let n=JSON.parse(localStorage.getItem(by));Ci[n?.i]&&Ci.every((e,t)=>!e.opts.length||e.opts[n.opt[t]])&&Object.assign(gn,n)}catch{}
  My = ()=>{try{localStorage.setItem(by,JSON.stringify(gn))}catch{}};
  ji = ()=>Ci[gn.i];
  Sa = ()=>ji().opts[gn.opt[gn.i]]??0;
}
