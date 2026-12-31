/**
 * Extracted app system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let v_;
let qr;
let q3;
let y_;



export const __bindings = {
  get qr() { return qr; },
  set qr(value) { qr = value; },
};

export function initializeApp(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  __dependencies.ui.ig({fit:__dependencies.portraits.W3,turn(){__dependencies.runtime._g(),__dependencies.runtime.ur();let n=__dependencies.ui.Gl();n&&(__dependencies.runtime.ns[n.c].hop=__dependencies.renderer.di?0:1)},cheer(n){__dependencies.runtime._g(),__dependencies.runtime.ns[n].act=1.8,__dependencies.runtime.yn=.6},see(){__dependencies.runtime._g();let n=__dependencies.ui.ct.see;__dependencies.renderer.oi.luz(n&&__dependencies.characters.zr[n.r][0]),__dependencies.runtime.m0(__dependencies.runtime.ju()),__dependencies.runtime.ur(),__dependencies.runtime.Ju=!0,__dependencies.runtime.Mo=__dependencies.renderer.di?1:0},snd:__dependencies.renderer.$e,photo:__dependencies.photos.g_,wore:__dependencies.portraits.V3,layout:()=>__dependencies.runtime.ur(),changed:__dependencies.portraits.Vr,tab(n){__dependencies.hi(),(n!==__dependencies.runtime.ju()||__dependencies.ui.ct.see)&&(__dependencies.renderer.$e("tick"),__dependencies.runtime.Na(n))},pick(n){__dependencies.hi(),__dependencies.portraits.Vr(__dependencies.roster.vy(n))},enter(n){__dependencies.hi(),__dependencies.roster.xo(n)&&__dependencies.portraits.Vr(n)},leave(n){__dependencies.hi(),__dependencies.roster.Ou(n),__dependencies.portraits.Vr(-1)},cycle(n,e){__dependencies.hi(),__dependencies.roster.Rm(n,e)&&__dependencies.portraits.Vr(n)},change(n){__dependencies.hi(),__dependencies.roster.ti.turn=__dependencies.roster.ti.turn===n?-1:n,__dependencies.ui.Vi(),__dependencies.renderer.$e("tick")},dress(n){__dependencies.hi();let e=__dependencies.roster.xo(n);__dependencies.renderer.ze.setPick(__dependencies.roster.ht),__dependencies.ui.ct.who=n,__dependencies.ui.ct.tab==="ropero"?(__dependencies.ui._o(),__dependencies.ui.Vi(),__dependencies.runtime.ur()):__dependencies.runtime.Na("ropero"),e&&(__dependencies.runtime.ns[__dependencies.roster.ht[n]].hop=1),__dependencies.renderer.$e("join",__dependencies.roster.ht[n])}});
  __dependencies.ui.zm(()=>__dependencies.ui.Vi());
  __dependencies.ui.Bm(n=>{__dependencies.hi(),__dependencies.runtime.Ig(n)},n=>{__dependencies.hi(),__dependencies.runtime.Pg(n)});
  __dependencies.ui.Hl();
  __dependencies.ui.Wm();
  __dependencies.ui.Ym();
  v_ = __dependencies.portraits.G3();
  qr = __dependencies.draw.qy(v_,__dependencies.renderer.$e);
  q3 = ()=>__dependencies.renderer.pt("#how").showModal();
  __dependencies.input.Mm({tab(n){return!__dependencies.runtime.wo()||__dependencies.renderer.Ra()?!1:(__dependencies.renderer.$e("tick"),__dependencies.runtime.Na(__dependencies.runtime.c0[(__dependencies.runtime.c0.indexOf(__dependencies.runtime.ju())+n+__dependencies.runtime.c0.length)%__dependencies.runtime.c0.length]),!0)},tabTo(n){__dependencies.runtime.wo()&&!__dependencies.renderer.Ra()&&(__dependencies.runtime.c0[n]!==__dependencies.runtime.ju()||__dependencies.ui.ct.see)&&(__dependencies.hi(),__dependencies.renderer.$e("tick"),__dependencies.runtime.Na(__dependencies.runtime.c0[n]))},any(n,e){if(__dependencies.hi(),!__dependencies.renderer.Ra()){if(__dependencies.runtime.He==="menu"&&__dependencies.ui.ct.tab!=="lobby"){if(e==="pad"||__dependencies.ui.ct.tab==="ajustes")return;if(__dependencies.ui.ct.tab==="pase"&&!__dependencies.ui.ct.see){__dependencies.battlePassView.bpKeyNav(e);return}if(__dependencies.ui.ct.tab==="ropero"&&!__dependencies.ui.ct.see&&n!==__dependencies.ui.ct.who){let i=__dependencies.roster.xo(n);__dependencies.ui.ct.who=n,__dependencies.ui.yo(__dependencies.ui.ct.cat,!0),__dependencies.ui.Vi(),i?__dependencies.portraits.Vr(n):__dependencies.renderer.$e("join",__dependencies.roster.ht[n]);return}e==="jump"?__dependencies.ui.hg():e==="dash"?__dependencies.ui.Hr():__dependencies.ui.ug(e);return}if(__dependencies.runtime.He==="mode"&&(__dependencies.input.Kt[n]||e!=="jump"&&e!=="dash")){let[i,s]=__dependencies.renderer.on.W<__dependencies.renderer.on.H*1.05?[e==="up"?-1:e==="down"?1:0,e==="left"?-1:e==="right"?1:0]:[e==="left"?-1:e==="right"?1:0,e==="up"?-1:e==="down"?1:0];i?__dependencies.runtime.Ig(__dependencies.modes.gn.i+i,n):s?__dependencies.runtime.Pg(__dependencies.modes.gn.opt[__dependencies.modes.gn.i]+s,n):e==="jump"&&__dependencies.runtime.es>.4?__dependencies.runtime.Lg():e==="dash"&&__dependencies.runtime.es>.2&&(__dependencies.renderer.$e("tick"),__dependencies.runtime.Na("lobby"));return}if(__dependencies.runtime.He==="draw"){(e==="jump"||e==="dash")&&qr.skip();return}if(__dependencies.runtime.He==="menu")if(__dependencies.roster.xo(n))__dependencies.portraits.Vr(n);else if(e==="left"||e==="right")__dependencies.roster.Rm(n,e==="left"?-1:1)&&__dependencies.portraits.Vr(n);else if(e==="jump")__dependencies.renderer.$t.show(n,"fest");else if(e==="dash"||e==="pad")__dependencies.renderer.$t.show(n,"firma");else{let i=__dependencies.progress.nt.own.t,s=__dependencies.roster.ht[n];__dependencies.progress.nt.wear.t[s]=i[(i.indexOf(__dependencies.progress.nt.wear.t[s])+(e==="up"?1:i.length-1))%i.length],__dependencies.progress.zu(),__dependencies.renderer.$e("tick"),__dependencies.portraits.v0(),__dependencies.renderer.En[s].poke(6)}}},moved(n,e){if(__dependencies.input.Kt[n]){let t=__dependencies.roster.ht[n];__dependencies.input.Kt[e]?(__dependencies.roster.ht[n]=__dependencies.roster.ht[e],__dependencies.roster.ht[e]=t):(__dependencies.roster.Ou(n),__dependencies.roster.ht[e]=t,__dependencies.input.Kt[e]=!0)}else __dependencies.roster.xo(e);__dependencies.portraits.Vr(e)},menuOpen:n=>__dependencies.runtime.He==="menu"||n!==!0&&(__dependencies.runtime.He==="mode"||__dependencies.runtime.He==="draw"||__dependencies.runtime.He==="champ"||__dependencies.runtime.La||__dependencies.renderer.Ra()),pad(){__dependencies.ui.kl(),__dependencies.ui.Vi()},blur(){(__dependencies.runtime.He==="play"||__dependencies.runtime.He==="intro")&&__dependencies.runtime.Wr(!0)},start(){if(__dependencies.renderer.Ra())return __dependencies.renderer.Ra().close();__dependencies.runtime.La?__dependencies.runtime.Wr(!1):__dependencies.runtime.f_()},pause(){if(!__dependencies.renderer.Ra()){if(__dependencies.runtime.He==="menu"){__dependencies.ui.ct.tab!=="lobby"&&__dependencies.ui.Hr();return}__dependencies.runtime.He==="champ"||__dependencies.runtime.He==="mode"?__dependencies.runtime.Eo():__dependencies.runtime.He==="draw"?y_():__dependencies.runtime.Wr(!__dependencies.runtime.La)}},mute:()=>__dependencies.renderer.pt("#bSnd").click()});
  y_ = ()=>{qr.stop(),__dependencies.runtime.Qu()};
  __dependencies.renderer.pt("#dBack").onclick=n=>{n.stopPropagation(),y_()};
  __dependencies.renderer.pt("#bStart").onclick=__dependencies.renderer.pt("#mGo").onclick=__dependencies.renderer.pt("#cGo").onclick=__dependencies.renderer.pt("#draw").onclick=__dependencies.runtime.f_;
  __dependencies.renderer.pt("#cMode").onclick=__dependencies.runtime.Qu;
  __dependencies.renderer.pt("#cOut").onclick=__dependencies.renderer.pt("#mBack").onclick=__dependencies.runtime.Eo;
  __dependencies.renderer.pt("#oSnd").onclick=()=>__dependencies.renderer.pt("#bSnd").click();
  __dependencies.renderer.pt("#oFull").onclick=()=>__dependencies.renderer.pt("#bFull").click();
  document.addEventListener("fullscreenchange",()=>__dependencies.renderer.pt("#oFull").setAttribute("aria-pressed",String(!!document.fullscreenElement)));
  __dependencies.renderer.pt("#pEnd").onclick=__dependencies.runtime.p_;
  __dependencies.renderer.pt("#bHow").onclick=__dependencies.renderer.pt("#pHow").onclick=q3;
  __dependencies.renderer.pt("#bKeys").onclick=()=>{__dependencies.input._m(),__dependencies.ui.kl(),__dependencies.ui.Vi(),__dependencies.renderer.$e("tick")};
  __dependencies.renderer.pt("#pGo").onclick=()=>__dependencies.runtime.Wr(!1);
  __dependencies.renderer.pt("#pOut").onclick=()=>{__dependencies.runtime.Wr(!1),__dependencies.runtime.Eo()};
  __dependencies.renderer.pt("#bPause").onclick=()=>{__dependencies.renderer.pt("#bPause").blur(),__dependencies.runtime.Wr(!__dependencies.runtime.La)};
  __dependencies.renderer.pt("#bSnd").onclick=()=>{let n=!__dependencies.fy();__dependencies.hi(),__dependencies.dy(n),__dependencies.renderer.pt("#bSnd").setAttribute("aria-pressed",String(!n)),__dependencies.renderer.pt("#oSnd").setAttribute("aria-pressed",String(!n)),__dependencies.renderer.pt("#bSnd").blur()};
  __dependencies.renderer.pt("#bFull").onclick=()=>{__dependencies.renderer.pt("#bFull").blur(),(document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen?.())?.catch?.(()=>{})};
  addEventListener("pointerdown",()=>{__dependencies.hi(),window.focus()},{passive:!0});
  addEventListener("contextmenu",n=>n.preventDefault());
  document.addEventListener("visibilitychange",()=>{__dependencies.runtime.Zl=0,document.hidden&&(__dependencies.photos.flushYu(),(__dependencies.runtime.He==="play"||__dependencies.runtime.He==="intro")&&__dependencies.runtime.Wr(!0))});
  __dependencies.renderer.pt("#c").addEventListener("webglcontextlost",n=>{n.preventDefault(),__dependencies.runtime.Wr(!0)});
  document.querySelectorAll("#slots .fig").forEach((n,e)=>n.addEventListener("pointerenter",t=>{t.pointerType==="mouse"&&__dependencies.renderer.$t.hey(e)}));
  __dependencies.renderer.n_();
  __dependencies.renderer.Xr.visible=__dependencies.renderer.$t.set.G.visible=__dependencies.renderer.oi.G.visible=!0;
  __dependencies.renderer.un.calienta(!0);
  __dependencies.renderer.jl.forEach(n=>n.visible=!0);
  __dependencies.renderer.ec.warm(!0);
  __dependencies.renderer.En.forEach(n=>{n.belt.visible=n.chair.visible=!0,n.group.visible=!0});
  __dependencies.renderer.ze.show(!0);
  __dependencies.renderer.Jt.compile(__dependencies.renderer.$n,__dependencies.renderer.Ut);
  __dependencies.renderer.Jt.render(__dependencies.renderer.$n,__dependencies.renderer.Ut);
  __dependencies.renderer.ec.warm(!1);
  __dependencies.renderer.$t.set.G.visible=__dependencies.renderer.oi.G.visible=!1;
  __dependencies.renderer.un.calienta(!1);
  if(globalThis.__TRES_CAIDAS_ART__||document.getElementById("bp-art-data")){__dependencies.portraits.v0(!1)}else{document.addEventListener("DOMContentLoaded",()=>__dependencies.portraits.v0(!1),{once:!0})}
  addEventListener("resize",__dependencies.renderer.n_);
  __dependencies.runtime.Eo();
  requestAnimationFrame(__dependencies.loop.m_);
  __dependencies.renderer.A3&&(window.G={bp:{addXP:__dependencies.battlePass.bpAddXP,unlockGold:__dependencies.battlePass.bpUnlockGold,select:__dependencies.battlePassView.bpSelectTier,claimAll:__dependencies.battlePass.bpClaimAll,view:__dependencies.battlePass.bpSetView,state:()=>__dependencies.progress.nt.bp},foro:__dependencies.renderer.$t,cuarto:__dependencies.renderer.oi,cart:__dependencies.renderer.un,pickMode:__dependencies.runtime.Ig,pickOpt:__dependencies.runtime.Pg,lanza:__dependencies.runtime.Lg,shoot:__dependencies.photos.Fg,L:__dependencies.ui.fg,PF:__dependencies.progress.nt,setTab:__dependencies.runtime.Na,develop:__dependencies.photos.x_,spotsOf:()=>__dependencies.runtime.tc,Sim:__dependencies.Sd,I:__dependencies.Du,Q:__dependencies.renderer.on,R:__dependencies.renderer.Jt,F:__dependencies.renderer.En,fx:__dependencies.renderer.ze,pick:__dependencies.roster.ht,spots:__dependencies.runtime.ns,cam:__dependencies.renderer.Ut,stats:__dependencies.loop.Jl,U:__dependencies.geometry.tt,get st(){return __dependencies.runtime.He},tick:__dependencies.loop.Ug,render(){__dependencies.renderer.Jt.info.reset(),__dependencies.renderer.Jt.render(__dependencies.renderer.$n,__dependencies.renderer.Ut)},startMatch:__dependencies.runtime.h_,startDraw:__dependencies.runtime.g0,toMenu:__dependencies.runtime.Eo,toMode:__dependencies.runtime.Qu,toChamp:__dependencies.runtime.Dg,endInfinite:__dependencies.runtime.p_,lot:qr,FOTO:v_,mode:__dependencies.modes.gn,setMap:__dependencies.runtime.p0,MAPS:__dependencies.scenarios.Ln,get map(){return __dependencies.runtime.Ws},set lastMap(n){__dependencies.runtime.wg=n},camP:__dependencies.runtime.Ca,camL:__dependencies.runtime.Gr,setSnap(){__dependencies.runtime.fr=!0},freeze(){__dependencies.runtime.i_=!0}});
}
