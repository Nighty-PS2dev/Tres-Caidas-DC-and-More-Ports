/**
 * Extracted input system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let _a;
let kd;
let WE;
let qE;
let Br;
let Kt;
let ri;
let mo;
let ly;
let bs;
let Hd;
let Bd;
let ya;
let Bn;
let YE;
let Dl;

function XE(){try{let n=JSON.parse(localStorage.getItem("tres-caidas-teclas"));return Array.isArray(n)&&n.length===kd.length&&n.every(e=>e&&typeof e=="object"&&_a.every(t=>typeof e[t]=="string"&&e[t]))?n:null}catch{return null}}

function vm(){try{localStorage.setItem("tres-caidas-teclas",JSON.stringify(bs))}catch{}}

function ym(){Bd={...WE},bs.forEach((n,e)=>{for(let t of _a)Bd[n[t]]=[e,t]})}

function _m(){bs.forEach((n,e)=>Object.assign(n,kd[e])),ym(),vm()}

function bm(n,e,t){ya={slot:n,action:e,done:t}}

function Ul(){if(ya){let n=ya;ya=null,n.done(!1)}}

function Mm(n){Object.assign(Bn,n),addEventListener("keydown",e=>{if(ya){e.preventDefault();let i=ya;if(e.code==="Escape"){Ul();return}if(/^(Control|Meta|Alt|F\d|Space)/.test(e.code))return;let s=bs[i.slot][i.action];bs.forEach(r=>{for(let a of _a)r[a]===e.code&&(r[a]=s)}),bs[i.slot][i.action]=e.code,ya=null,ym(),vm(),i.done(!0);return}if(e.ctrlKey||e.metaKey||e.altKey)return;let t=Bd[e.code];if(t){let i=e.code==="Enter"&&document.activeElement?.closest?.("button")&&Bn.menuOpen();if(i||e.preventDefault(),!e.repeat){let s=mo[t[0]];s[t[1]]||(s[t[1]]=!0,go(t[0],t[1])),i||Bn.any(t[0],t[1])}}else e.code==="Space"?!e.repeat&&!(document.activeElement?.tagName==="BUTTON"&&document.activeElement.matches(":focus-visible"))&&(e.preventDefault(),Bn.start()):e.code==="Escape"&&!e.repeat?Bn.pause():/^Digit[1-6]$/.test(e.code)&&!e.repeat&&Bn.tabTo(+e.code[5]-1)}),addEventListener("keyup",e=>{let t=Bd[e.code];t&&(mo[t[0]][t[1]]=!1)}),addEventListener("blur",()=>{for(let e of mo)for(let t of _a)e[t]=!1;Bn.blur()})}

function go(n,e){Kt[n]&&(e==="jump"?__dependencies.at[n].jump=!0:e==="dash"&&(__dependencies.at[n].dash=!0))}

function Sm(){let n=null;try{n=navigator.getGamepads?.()}catch{n=null}for(let e=0;e<3;e++)if(Kt[e]){let t=mo[e],i=__dependencies.at[e];i.ix=(t.right?1:0)-(t.left?1:0),i.iz=(t.down?1:0)-(t.up?1:0);let s=Hd[e];(s.x||s.y)&&(i.ix=s.x,i.iz=s.y)}if(n)for(let e=0;e<Math.min(4,n.length);e++){let t=n[e];if(!t||!t.connected){let u=ri.indexOf(e);u>=0&&(ri[u]=-1,Bn.pad());continue}let i=0;for(let u=0;u<Math.min(16,t.buttons.length);u++)t.buttons[u].pressed&&(i|=1<<u);let s=i&~Dl[e].b;Dl[e].b=i;let r=ri.indexOf(e);if(r<0){if(s){if(r=[0,1,2].find(u=>ri[u]<0&&!Kt[u])??[0,1,2].find(u=>ri[u]<0),r===void 0)continue;ri[r]=e,Bn.any(r,"pad"),Bn.pad()}continue}if(s&256){if(!Bn.menuOpen(!0))continue;let u=r;for(let h=1;h<=3;h++){let f=(r+h)%3;if(ri[f]<0){u=f;break}}u!==r&&(ri[r]=-1,ri[u]=e,Bn.moved(r,u),Bn.pad());continue}if(s&512){Bn.menuOpen()?Bn.start():Bn.pause();continue}if(s&48&&Bn.tab(s&16?-1:1))continue;s&15&&Bn.any(r,s&9?"jump":"dash"),s&9&&go(r,"jump"),s&246&&go(r,"dash");let a=t.axes[0]||0,l=t.axes[1]||0;Math.hypot(a,l)<.25&&(a=l=0),i&4096&&(l=-1),i&8192&&(l=1),i&16384&&(a=-1),i&32768&&(a=1);let o=a<-.6?-1:a>.6?1:0;o!==Dl[e].stick&&(Dl[e].stick=o,o&&Bn.menuOpen()&&Bn.any(r,o<0?"left":"right"));let c=l<-.6?-1:l>.6?1:0;c!==Dl[e].sticky&&(Dl[e].sticky=c,c&&!o&&Bn.menuOpen()&&Bn.any(r,c<0?"up":"down")),Kt[r]&&(a||l)&&(__dependencies.at[r].ix=a,__dependencies.at[r].iz=l)}}

function Nu(n,e,t){let i=ri[n];if(!(i<0))try{navigator.getGamepads()[i]?.vibrationActuator?.playEffect("dual-rumble",{duration:t,strongMagnitude:e,weakMagnitude:e*.6})}catch{}}

export const __bindings = {
  get Br() { return Br; },
  set Br(value) { Br = value; },
  get Hd() { return Hd; },
  set Hd(value) { Hd = value; },
  get Kt() { return Kt; },
  set Kt(value) { Kt = value; },
  get Mm() { return Mm; },
  set Mm(value) { Mm = value; },
  get Nu() { return Nu; },
  set Nu(value) { Nu = value; },
  get Sm() { return Sm; },
  set Sm(value) { Sm = value; },
  get Ul() { return Ul; },
  set Ul(value) { Ul = value; },
  get YE() { return YE; },
  set YE(value) { YE = value; },
  get _a() { return _a; },
  set _a(value) { _a = value; },
  get _m() { return _m; },
  set _m(value) { _m = value; },
  get bm() { return bm; },
  set bm(value) { bm = value; },
  get bs() { return bs; },
  set bs(value) { bs = value; },
  get go() { return go; },
  set go(value) { go = value; },
  get kd() { return kd; },
  set kd(value) { kd = value; },
  get mo() { return mo; },
  set mo(value) { mo = value; },
  get ri() { return ri; },
  set ri(value) { ri = value; },
};

export function initializeInput(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  _a = ["up","left","down","right","jump","dash"];
  kd = [{up:"KeyW",left:"KeyA",down:"KeyS",right:"KeyD",jump:"KeyQ",dash:"KeyE"},{up:"KeyI",left:"KeyJ",down:"KeyK",right:"KeyL",jump:"KeyU",dash:"KeyO"},{up:"ArrowUp",left:"ArrowLeft",down:"ArrowDown",right:"ArrowRight",jump:"Enter",dash:"Period"}];
  WE = {Numpad0:[2,"jump"],NumpadEnter:[2,"jump"],NumpadDecimal:[2,"dash"]};
  qE = {ArrowUp:"\u2191",ArrowDown:"\u2193",ArrowLeft:"\u2190",ArrowRight:"\u2192",Enter:"Enter",Period:".",Comma:",",Slash:"- /",Semicolon:"\xD1 ;",Space:"Espacio",Backspace:"\u232B",Quote:"\xB4 '",BracketLeft:"[",BracketRight:"]",Minus:"-",Equal:"=",Backslash:"\\",Tab:"Tab",ShiftRight:"\u21E7 der",ShiftLeft:"\u21E7 izq"};
  Br = n=>n?qE[n]||n.replace(/^Key|^Digit/,"").replace(/^Numpad/,"Num "):"\u2014";
  Kt = [!1,!1,!1];
  ri = [-1,-1,-1];
  mo = [0,1,2].map(()=>({up:!1,left:!1,down:!1,right:!1,jump:!1,dash:!1}));
  ly = XE();
  bs = ly||kd.map(n=>({...n}));
  Hd = [0,1,2].map(()=>({x:0,y:0}));
  Bd = {};
  ya = null;
  Bn = {};
  ym();
  ly||vm();
  YE = ()=>!!ya;
  Dl = [0,1,2,3].map(()=>({b:0,stick:0,sticky:0}));
}
