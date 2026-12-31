/**
 * Extracted portraits system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let Pa;
let Qy;
let _v0Seed;
let _v0Cv;
let _v0ReadyAt;
let H3;
let V3;

function _v0Queue(e,t){_v0ReadyAt=performance.now()+3500;let cv=_v0Cv[e]||(_v0Cv[e]=document.createElement("canvas"));cv.width=cv.height=132;for(let q=__dependencies.photos.Ia.length-1;q>=0;q--)if(__dependencies.photos.Ia[q].isV0&&__dependencies.photos.Ia[q].v0e===e)__dependencies.photos.Ia.splice(q,1);__dependencies.photos.Ia.push({cv,cast:[{c:e,t,...H3}],bg:"",key:"v0:"+e+":"+t,isV0:!0,v0e:e,v0t:t})}

function v0(sync){let art=__dependencies.battlePass.bpGetArt();__dependencies.geometry._t.forEach((n,e)=>{let t=__dependencies.progress.nt.wear.t[e];if(__dependencies.En[e].dress(t),__dependencies.En[e].fest=__dependencies.progress.nt.wear.f[e],Qy[e]===t)return;
  let pre=(art.p&&art.p[t+"_"+e])||"";
  if(pre){_v0Seed[e]=t,__dependencies.ui.Om(e,pre),__dependencies.ui.sg(e,pre);if(Qy[e]!==t)Qy[e]=t;return}
  let legacy=t==="original"?art.b&&art.b[String(e)]:art.c&&art.c[t+"_"+e];
  if(legacy&&_v0Seed[e]!==t){_v0Seed[e]=t,__dependencies.ui.Om(e,legacy),__dependencies.ui.sg(e,legacy)}
  if(sync){Qy[e]=t,__dependencies.photos.Fg(Pa,[{c:e,t,...H3}]),__dependencies.oi.retrato(e,Pa);let i=Pa.getContext("2d");i.globalCompositeOperation="destination-over",i.fillStyle=n.bg,i.fillRect(0,0,Pa.width,Pa.height),i.globalCompositeOperation="source-over";let s=Pa.toDataURL();__dependencies.ui.Om(e,s),__dependencies.ui.sg(e,s)}else{_v0Queue(e,t)}})}

function G3(){let gw=Math.min(innerWidth,innerHeight)<760?960:1280,gh=Math.round(gw*9/16),n=__dependencies.Jt.getPixelRatio(),e=new __dependencies.vendor.Jn(50,gw/gh,.5,170),t=__dependencies.geometry.tt.uTime.value;__dependencies.Jt.setPixelRatio(1),__dependencies.Jt.setSize(gw,gh,!1),__dependencies.hr.uniforms.uRes.value.set(gw,gh),__dependencies.geometry.tt.uDot.value=gw<1280?4.2:4.8,__dependencies.ze.show(!1);let i=__dependencies.scenarios.Ln.map((s,r)=>{let a=__dependencies.ui.n0[s.id];__dependencies.runtime.p0(r,!0),__dependencies.xl(s.sim),__dependencies.mu(),__dependencies.Ss.reset(),__dependencies.is.rise=1,__dependencies.is.dirty=!0,__dependencies.is.update(0,0),__dependencies.d0.update(0),__dependencies.En.forEach(o=>o.group.visible=!1),a.cast.forEach(o=>__dependencies.ui.dg(__dependencies.En[o[0]],o)),__dependencies.Fs.forEach((o,c)=>{let u=a.rocks?.[c];o.on=!!u,u&&([o.x,o.y,o.z]=u)}),__dependencies.ec.update(1.3,1),__dependencies.geometry.tt.uTime.value=50+r*10,__dependencies.ze.clear(),a.fx?.(__dependencies.ze,__dependencies.particles.lt),__dependencies.ze.update(1),__dependencies.geometry.tt.uTime.value+=.16,e.fov=a.fov,e.updateProjectionMatrix(),e.position.set(...a.p),e.lookAt(...a.l),__dependencies.Jt.render(__dependencies.$n,e);let l=document.createElement("canvas");return l.width=gw,l.height=gh,l.getContext("2d").drawImage(__dependencies.Jt.domElement,0,0),l});return __dependencies.Fs.forEach(s=>s.on=!1),__dependencies.ec.update(0,1),__dependencies.ze.clear(),__dependencies.ze.update(1),__dependencies.geometry.tt.uTime.value=t,__dependencies.En.forEach(s=>{s.group.visible=s.chair.visible=!1,s.phase=s.yaw=0,s.sq=1}),__dependencies.runtime.Ws=-1,__dependencies.runtime.p0(0),__dependencies.xl(),__dependencies.Jt.setPixelRatio(n),i}

function Vr(n){__dependencies.Wi.forEach(e=>e.on=!!__dependencies.input.Kt[e.i]&&__dependencies.roster.ht[e.i]>=0),__dependencies.ui.Vi(),__dependencies.runtime.ur(),__dependencies.ze.setPick(__dependencies.roster.ht),n>=0?(__dependencies.$t.on||(__dependencies.runtime.ns[__dependencies.roster.ht[n]].hop=1),__dependencies.$e("join",__dependencies.roster.ht[n]),__dependencies.runtime.yn=.6):__dependencies.$e("tick")}

function W3(n,e,t){__dependencies.En.forEach((i,s)=>{let r=s===n?e:__dependencies.progress.nt.wear.t[s],a=s===n?t:__dependencies.progress.nt.wear.f[s];i.traje!==r&&(i.dress(r),s===n&&!__dependencies.di&&__dependencies.oi.golpe()),i.fest=a})}

export const __bindings = {
  get G3() { return G3; },
  set G3(value) { G3 = value; },
  get Qy() { return Qy; },
  set Qy(value) { Qy = value; },
  get V3() { return V3; },
  set V3(value) { V3 = value; },
  get Vr() { return Vr; },
  set Vr(value) { Vr = value; },
  get W3() { return W3; },
  set W3(value) { W3 = value; },
  get _v0ReadyAt() { return _v0ReadyAt; },
  set _v0ReadyAt(value) { _v0ReadyAt = value; },
  get v0() { return v0; },
  set v0(value) { v0 = value; },
};

export function initializePortraits(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  Pa = document.createElement("canvas");
  Qy = [];
  _v0Seed = [];
  _v0Cv = [];
  _v0ReadyAt = 0;
  H3 = {yaw:.2,d:5.3,y:1.6};
  Pa.width=Pa.height=132;
  V3 = n=>{v0(),__dependencies.runtime.ns[n].act=1.8};
}
