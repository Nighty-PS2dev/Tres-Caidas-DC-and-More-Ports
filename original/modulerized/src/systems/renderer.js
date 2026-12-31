/**
 * Extracted renderer system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let pt;
let Ra;
let Wi;
let cn;
let xg;
let Xu;
let pi;
let $e;
let A3;
let di;
let Ku;
let Xy;
let Jt;
let _tcDbg;
let $n;
let Ut;
let Xr;
let hr;
let Zu;
let is;
let Ss;
let En;
let ec;
let e_;
let d0;
let jl;
let ze;
let $t;
let oi;
let un;
let t_;
let vg;
let on;
let Yy;

function n_(){clearTimeout(Yy),Yy=setTimeout(()=>__dependencies.ui.og(),220),on.W=innerWidth,on.H=innerHeight,Ut.aspect=on.W/on.H,on.apply(),(__dependencies.runtime.He==="menu"||__dependencies.runtime.He==="mode")&&__dependencies.runtime.ur(),__dependencies.runtime.He==="champ"&&__dependencies.runtime.u_(),__dependencies.ui.$d(),__dependencies.runtime.fr=!0}

export const __bindings = {
  get $e() { return $e; },
  set $e(value) { $e = value; },
  get $n() { return $n; },
  set $n(value) { $n = value; },
  get $t() { return $t; },
  set $t(value) { $t = value; },
  get A3() { return A3; },
  set A3(value) { A3 = value; },
  get En() { return En; },
  set En(value) { En = value; },
  get Jt() { return Jt; },
  set Jt(value) { Jt = value; },
  get Ku() { return Ku; },
  set Ku(value) { Ku = value; },
  get Ra() { return Ra; },
  set Ra(value) { Ra = value; },
  get Ss() { return Ss; },
  set Ss(value) { Ss = value; },
  get Ut() { return Ut; },
  set Ut(value) { Ut = value; },
  get Wi() { return Wi; },
  set Wi(value) { Wi = value; },
  get Xr() { return Xr; },
  set Xr(value) { Xr = value; },
  get Xu() { return Xu; },
  set Xu(value) { Xu = value; },
  get Xy() { return Xy; },
  set Xy(value) { Xy = value; },
  get Zu() { return Zu; },
  set Zu(value) { Zu = value; },
  get cn() { return cn; },
  set cn(value) { cn = value; },
  get d0() { return d0; },
  set d0(value) { d0 = value; },
  get di() { return di; },
  set di(value) { di = value; },
  get e_() { return e_; },
  set e_(value) { e_ = value; },
  get ec() { return ec; },
  set ec(value) { ec = value; },
  get hr() { return hr; },
  set hr(value) { hr = value; },
  get is() { return is; },
  set is(value) { is = value; },
  get jl() { return jl; },
  set jl(value) { jl = value; },
  get n_() { return n_; },
  set n_(value) { n_ = value; },
  get oi() { return oi; },
  set oi(value) { oi = value; },
  get on() { return on; },
  set on(value) { on = value; },
  get pi() { return pi; },
  set pi(value) { pi = value; },
  get pt() { return pt; },
  set pt(value) { pt = value; },
  get t_() { return t_; },
  set t_(value) { t_ = value; },
  get un() { return un; },
  set un(value) { un = value; },
  get xg() { return xg; },
  set xg(value) { xg = value; },
  get ze() { return ze; },
  set ze(value) { ze = value; },
};

export async function initializeRenderer(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  ({$:pt} = __dependencies.$m);
  Ra = ()=>pt("dialog[open]");
  ({players:Wi,world:cn,events:xg,DT:Xu,cfg:pi} = __dependencies.Sd);
  $e = __dependencies.xy;
  A3 = location.hash.includes("dev");
  di = matchMedia("(prefers-reduced-motion:reduce)").matches;
  Ku = n=>n[0]+n.slice(1).toLowerCase();
  Xy = ["Primera","Segunda","Tercera","Cuarta","Quinta","Sexta","S\xE9ptima"];
  await new Promise(n=>requestAnimationFrame(()=>setTimeout(n)));
  await Promise.all(['400 40px "League Gothic"','400 40px "Titan One"','600 16px "Barlow Semi Condensed"'].map(n=>document.fonts.load(n,"\xC1\xCD\xD3\xA1Aa").catch(()=>0)));
  Jt = undefined;
  try{Jt=new __dependencies.vendor.pd({canvas:pt("#c"),antialias:!0,powerPreference:"high-performance",stencil:!1})}catch(n){throw pt("#fail").hidden=!1,n}
  _tcDbg = /(?:[?&]debug=1)/.test(location.search)||(()=>{try{return localStorage.getItem("tc_debug")==="1"}catch{return!1}})()||!!window.__TC_DEBUG;
  Jt.debug.checkShaderErrors=_tcDbg;
  Jt.shadowMap.enabled=!0;
  Jt.shadowMap.type=__dependencies.vendor.$a;
  Jt.toneMapping=__dependencies.vendor.gs;
  Jt.info.autoReset=!1;
  $n = new __dependencies.vendor.Rc;
  Ut = new __dependencies.vendor.Jn(34,1,1,160);
  Xr = new __dependencies.vendor.Mn;
  $n.add(Xr);
  hr = __dependencies.scenarios.Iv($n);
  Zu = __dependencies.scenarios.Pv(Xr);
  is = __dependencies.scenarios.Nv(Xr,Math.min(8,Jt.capabilities.getMaxAnisotropy()));
  Ss = __dependencies.scenarios.Dv(Xr);
  En = __dependencies.characters.oy($n);
  ec = __dependencies.scenarios.Uv(Xr,__dependencies.characters.xm);
  e_ = __dependencies.scenarios.Fv($n);
  d0 = __dependencies.scenarios.Rv(Xr);
  jl = __dependencies.animation.Id($n);
  ze = __dependencies.particles.Bv($n);
  $t = __dependencies.presentation.Wv($n,jl,{F:En,fx:ze,CALM:di,S:(...n)=>$e(...n),boom:n=>__dependencies.runtime.Qi(n),onStar:(n,e,t)=>__dependencies.ui.rg(n,e,t)});
  oi = __dependencies.presentation.Yv($n);
  un = __dependencies.presentation.jv($n,$t,{F:En,fx:ze,CALM:di,S:(...n)=>$e(...n),boom:n=>__dependencies.runtime.Qi(n)});
  t_ = $n.children.find(n=>n.material===hr);
  vg = [1,.85,.72,.6,.5];
  on = {lv:0,top:0,n:0,t:0,good:0,cool:2,ref:0,lock:location.hash==="#dev",fT:0,fN:0,W:1,H:1,apply(){let n=Math.sqrt(28e5/(this.W*this.H));Jt.setPixelRatio(Math.min(devicePixelRatio||1,2,n)*vg[this.lv]),Jt.setSize(this.W,this.H,!1),__dependencies.geometry.tt.uDot.value=Math.max(2.6,4.6*Jt.getPixelRatio());let e=pt("#c");hr.uniforms.uRes.value.set(e.width,e.height),Zu.setDensity([1,1,.8,.6,.45][this.lv]),e_.castShadow=this.lv<4},tick(n){if(this.fT+=n,this.fN++,this.fT>.5){let t=Math.round(this.fN/this.fT);t!==this.fps&&(pt("#fps").textContent=t+" fps",this.fps=t,__dependencies.runtime.He==="menu"&&(pt("#oFps").textContent=t+" cuadros por segundo")),this.fT=this.fN=0}if(this.lock||n>.12||__dependencies.runtime.He!=="play"||(this.cool-=n,this.t+=n,++this.n<45))return;let e=this.t/this.n;if(this.n=this.t=0,!(this.cool>0))if(e>1/56){if(this.ref&&this.lv===vg.length-1&&e>this.ref*.94){this.lv=0,this.lock=!0,this.apply();return}this.lv<vg.length-1&&(this.ref||(this.ref=e),this.good>0&&(this.top=this.lv+1),this.lv++,this.good=0,this.cool=.8,this.apply())}else this.ref=0,this.lv>this.top&&++this.good>10&&(this.lv--,this.good=1,this.cool=1,this.apply())}};
  Yy = 0;
}
