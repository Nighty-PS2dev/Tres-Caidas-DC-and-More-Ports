/**
 * Extracted runtime system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let Ju;
let He;
let La;
let i_;
let es;
let bo;
let Kl;
let Ms;
let $l;
let yn;
let Xl;
let Zl;
let fr;
let s_;
let $y;
let r_;
let a_;
let Mg;
let Zy;
let Rg;
let Ca;
let Gr;
let Vs;
let ts;
let Li;
let yg;
let ns;
let Sg;
let nc;
let Ws;
let wg;
let Ql;
let o_;
let wo;
let c0;
let Tg;
let Eg;
let l_;
let Mo;
let m0;
let ju;
let hs;
let c_;
let R3;
let tc;
let To;
let So;
let x0;
let f0;
let Ag;
let _g;
let Ng;
let Qi;
let I3;
let P3;
let ai;
let u0;

function p0(n,e){let t=__dependencies.scenarios.Ln[n];if(n===Ws&&!e)return;Ws=n,__dependencies.is.set(t,e),__dependencies.Zu.set(t),__dependencies.d0.set(t);let i=__dependencies.hr.uniforms;i.a.value.set(t.sky[0]),i.b.value.set(t.sky[1]),i.c.value.set(t.sky[2]),i.uStar.value=t.stars?1:0,__dependencies.Ss.have=!!t.sim.ropes,document.body.dataset.map=t.id}

function Cg(n){let e=!wo();c_(),nc(n),n!=="menu"&&__dependencies.flushYu(),o_(!1),e&&(__dependencies.xl(),__dependencies.gu(),__dependencies.ze.clear(),__dependencies.Tm(!0,92,0)),__dependencies.Wi.forEach(t=>t.on=!!__dependencies.input.Kt[t.i]&&__dependencies.roster.ht[t.i]>=0),La=!1,__dependencies.pt("#pause").hidden=!0,__dependencies.pt("#banner").style.visibility="",__dependencies.pt("#champ").hidden=!0,__dependencies.ze.show(!1),__dependencies.En.forEach(t=>t.belt.visible=t.chair.visible=!1),Kl=1,Ms=0,yn=.08,__dependencies.roster.ti.turn=-1,__dependencies.ze.setPick(__dependencies.roster.ht),fr=Ju=!0,__dependencies.pt("#banner").classList.remove("in"),document.activeElement?.blur?.()}

function Na(n){if(__dependencies.input.Ul(),n==="modo")return Qu();let e=!wo();if(He!=="menu"&&Cg("menu"),n==="ropero"&&!__dependencies.input.Kt[__dependencies.ui.ct.who]){let t=__dependencies.input.Kt.indexOf(!0);t<0?(__dependencies.roster.xo(0),__dependencies.ui.ct.who=0):__dependencies.ui.ct.who=t}__dependencies.roster.ti.turn=-1,document.body.dataset.tab=n,To=0,x0=!1,__dependencies.ui.ag(n),m0(n,e),ur(),Ju=fr=!0,Mo=__dependencies.di?1:0}

function Eo(){let n=!wo();Cg("menu"),Na("lobby"),m0("lobby",n)}

function Qu(){let n=!wo();__dependencies.ui.Qd(),Cg("mode"),document.body.dataset.tab="modo",__dependencies.ui.Hl(),__dependencies.ui.Vi(),m0("modo",n),ur(),fr=!0,Mo=1}

function Ig(n,e=-1){if(He!=="mode"||hs)return;let t=__dependencies.modes.gn.i;__dependencies.modes.Sy(n),__dependencies.$e(t===__dependencies.modes.gn.i?"tick":"throw"),__dependencies.ui.Hl(),t!==__dependencies.modes.gn.i&&(__dependencies.un.set(__dependencies.modes.gn.i,__dependencies.modes.Sa(),e),ur())}

function Pg(n,e=-1){He==="mode"&&!hs&&__dependencies.modes.wy(n)&&(__dependencies.$e("tock",.6),__dependencies.ui.Hl(),__dependencies.un.set(__dependencies.modes.gn.i,__dependencies.modes.Sa(),e))}

function Lg(){if(!(He!=="mode"||hs)){if(Ng()<2||__dependencies.di)return g0();__dependencies.hi(),hs=.78,document.body.classList.add("va"),document.activeElement?.blur?.(),__dependencies.un.sale(),ur(),__dependencies.$e("bell",2),__dependencies.$e("roar",1.2),__dependencies.$e("slam"),Qi(.35)}}

function g0(){if(He!=="mode"&&He!=="champ")return;if(Ng()<2)return Eo(),__dependencies.$e("tick"),__dependencies.ui.Kd();__dependencies.hi(),o_(!0),__dependencies.v0(),document.activeElement?.blur?.();let n;do n=Math.random()*__dependencies.scenarios.Ln.length|0;while(n===wg);wg=n,c_(),nc("draw"),__dependencies.pt("#champ").hidden=!0,__dependencies.pt("#banner").classList.remove("in"),__dependencies.Wi.forEach(e=>e.on=!!__dependencies.input.Kt[e.i]&&__dependencies.roster.ht[e.i]>=0),__dependencies.En.forEach(e=>e.belt.visible=e.chair.visible=e.group.visible=!1),__dependencies.ze.clear(),__dependencies.ze.show(!1),p0(n),__dependencies.xl({mode:__dependencies.modes.ji().id,goal:__dependencies.modes.Sa(),respawn:__dependencies.modes.ji().respawn},__dependencies.scenarios.Ln[n].sim),__dependencies.gu(),__dependencies.Ss.reset(),__dependencies.is.rise=1,__dependencies.is.dirty=!0,r_=0,Ql(!0,104),__dependencies.qr.start(n,`${__dependencies.Ku(__dependencies.modes.ji().name)}. ${__dependencies.modes.ji().long(__dependencies.modes.Sa())}.`,__dependencies.di)}

function C3(n){if(f0)return;if(x0){To+=So*n,So*=Math.exp(-3.2*n);return}let e=__dependencies.ui.Gl();if(!e||e.fest||__dependencies.di)return;Ag+=n;let t=Math.min(1,Math.max(0,(Ag%5.4-2.2)/3.2));To=t*t*(3-2*t)*6.2832}

function Jy(n,e,t,i){__dependencies.oi.fit(t.getBoundingClientRect(),__dependencies.on.W,__dependencies.on.H,R3),__dependencies.oi.calma=__dependencies.on.W>__dependencies.on.H*1.05&&!!(__dependencies.ui.Gl()||__dependencies.ui.ct.cat),Li=__dependencies.oi.cam.fov,Vs.copy(__dependencies.oi.cam.C),ts.copy(__dependencies.oi.cam.L),Object.assign(ns[e],{x:0,y:0,z:0,yaw:.14,mode:i?"win":"menu",ghost:!1,show:!0,new:tc[n]!==e}),tc[n]=e,__dependencies.oi.tint(e)}

function ur(){Li=30,Vs.set(0,2.5,11),ts.set(0,1.1,0),__dependencies.Ut.fov=Li,__dependencies.Ut.position.copy(Vs),__dependencies.Ut.lookAt(ts),__dependencies.Ut.updateProjectionMatrix(),__dependencies.Ut.updateMatrixWorld(),ns.forEach(s=>s.show=!1),tc=[-1,-1,-1];let n=ju(),e=He==="menu"&&__dependencies.ui.Gl(),t=__dependencies.$t.on;__dependencies.$t.stage(n==="lobby"&&!e),__dependencies.oi.stage(!!e||n==="ropero");let i=!__dependencies.un.on;if(__dependencies.un.stage(n==="modo"),__dependencies.t_.visible=!__dependencies.un.on,__dependencies.hr.uniforms.uForo.value=__dependencies.$t.on?1:0,e)Jy(0,e.c,__dependencies.pt("#vdoll"),e.fest);else if(n==="lobby"){let s=[0,1,2].map(o=>({c:__dependencies.roster.ht[o],on:__dependencies.roster.ht[o]>=0})),r=o=>s.some(c=>c.c===o);s.forEach((o,c)=>{o.on||(o.c=r(c)?__dependencies.roster.Ri.find(u=>!r(u)):c)});let a=[...document.querySelectorAll("#slots .fig")].map(o=>o.getBoundingClientRect());__dependencies.$t.fit(a,__dependencies.on.W,__dependencies.on.H,__dependencies.on.W/__dependencies.on.H<1.05),__dependencies.$t.cast(s,!t),Li=__dependencies.$t.cam.fov,Vs.copy(__dependencies.$t.cam.C),ts.copy(__dependencies.$t.cam.L);let l=a[1];__dependencies.hr.uniforms.uSol.value.set((l.left+l.width/2)/__dependencies.on.W,1-(l.bottom-Math.min(l.height,l.width*1.9)*.6)/__dependencies.on.H)}else if(n==="ropero"){let s=__dependencies.ui.ct.who;Jy(s,__dependencies.roster.ht[s],__dependencies.pt("#doll"),__dependencies.ui.ct.cat==="f")}else if(n==="modo"){let s=__dependencies.pt("#mlist"),r=s.getBoundingClientRect(),a=__dependencies.on.W<__dependencies.on.H*1.05,l=__dependencies.modes.gn.i,o=(m,b,P)=>Math.max(m,Math.min(P,b)),c=!__dependencies.modes.ji().opts.length,u=a?0:r.height,h=Math.max(60,u*.178),f=Math.round(a?o(44,r.height*.092,104):o(r.width*.098,(r.width-6.5*(u-h)/4.15)/4,Math.min(212,r.width*(r.height<300?.117:.128)))),p=a?r.width:r.width-4*f,g=a?r.height-4*f:r.height,d=a?r.width*.0262:r.height*.0614;for(let[m,b]of[["--sl",f],["--x",d],["--fh",g]])s.style.setProperty(m,b+"px");let v=[0,1,2].filter(m=>__dependencies.input.Kt[m]).map(m=>({c:__dependencies.roster.ht[m],on:!0,j:m}));for(;v.length<2;)v.push({c:__dependencies.roster.Ri.find(m=>!v.some(b=>b.c===m)),on:!1,j:-1});i&&__dependencies.un.set(l,__dependencies.modes.Sa(),-1,!0),__dependencies.un.cast(v),__dependencies.ui.Hm(v.map(m=>m.c),__dependencies.g_);let x=a?o(c?54:94,g*(c?.15:.26),c?130:236):h,M=a?8+(l===4?d:d*.6):g*.014,S=o(10,__dependencies.on.W*(a?.04:.014),34),y=a?0:d*(1-(2*M+x)/g),w=a||hs?0:l?l*f-d*.4:0,_=a||hs||l===4?r.width:l*f+p-d*.4;__dependencies.un.fit({left:w,top:hs?r.top:r.top+(a?l*f:0),width:_-w,height:hs?r.height:g},__dependencies.on.W,__dependencies.on.H,{hf:x,m:M,recto:a,fijo:!!hs,L:a?S:l?l*f-y+S:S,R:a?p-S:l===4?r.width-S:l*f+p-y-S}),Li=__dependencies.un.cam.fov,Vs.copy(__dependencies.un.cam.C),ts.copy(__dependencies.un.cam.L)}}

function u_(){let n=__dependencies.cn.winner<0?0:__dependencies.cn.winner,e=__dependencies.Ut.aspect,t=__dependencies.on.W>760,i=t?8.4:13;Li=30;let s=2*i*Math.tan(Li*Math.PI/360),r=s*e;Vs.set(0,2.2,5+i),ts.set(0,t?1.35:-.35,5);let a=0;ns.forEach(l=>l.show=!1);for(let l=0;l<3;l++){if(!__dependencies.Wi[l].on)continue;let o=ns[__dependencies.roster.ht[l]];if(o)if(o.show=!0,o.hop=o.act=o.y=0,l===n)o.x=t?-r*.27:0,o.z=5,o.yaw=t?.18:0,o.mode="win";else{let c=a++?1:-1;o.x=t?Math.max(-r*.27+(c>0?1.1:-1.95),.95-r*(i+3.4)/i/2):c*1.9,o.z=1.6,o.yaw=c*-.2,o.mode=__dependencies.cn.tie&&__dependencies.Wi[l].pts===__dependencies.Wi[n].pts?"win":"sad"}}}

function h_(){__dependencies.ze.setPick(__dependencies.roster.ht),__dependencies.jp(),bo=0,Rg=0,a_=0,Mg=-1,__dependencies.ui.Gm(),__dependencies.ui.Zd(),d_(),__dependencies.is.rise=1,__dependencies.is.dirty=!0,fr=!1;let n=__dependencies.ui.n0[__dependencies.scenarios.Ln[Ws].id];Ca.set(...n.p),Gr.set(...n.l),__dependencies.Ut.fov=__dependencies.draw.pg(n,__dependencies.Ut.aspect)}

function f_(){__dependencies.hi(),!__dependencies.Ra()&&(He==="menu"?__dependencies.ui.ct.see?__dependencies.ui.Hr():__dependencies.ui.ct.tab!=="lobby"?(__dependencies.$e("tick"),Na("lobby")):Ng()<2?(__dependencies.$e("tick"),__dependencies.ui.Kd()):(__dependencies.$e("pickup"),Qu()):He==="mode"&&es>.25?Lg():He==="champ"&&es>.8?g0():He==="draw"&&__dependencies.qr.skip())}

function d_(){if(__dependencies.gu(),__dependencies.Ss.reset(),__dependencies.is.rise=0,__dependencies.is.dirty=!0,__dependencies.ze.clear(),bo++,Kl=1,Ms=0,yn=.5,s_=-1,nc("intro"),fr=bo===1,__dependencies.ze.show(!0),Ql(!0,98),__dependencies.pi.mode!=="rondas"){__dependencies.ui.Pi(__dependencies.modes.ji().name,`${__dependencies.modes.ji().long(__dependencies.modes.Sa())}, ${__dependencies.scenarios.Ln[Ws].at}`,1.9);return}let n=[0,1,2].filter(e=>__dependencies.pi.goal>1&&__dependencies.Wi[e].caidas===__dependencies.pi.goal-1).map(e=>__dependencies.Ku(__dependencies.roster.ni(e).name));__dependencies.ui.Pi(__dependencies.pi.goal===1?"Ronda \xFAnica":__dependencies.Xy[bo-1]?__dependencies.Xy[bo-1]+" ronda":"Ronda "+bo,n.length?`${n.join(" y ")} a una del cintur\xF3n`:bo===1?`${__dependencies.modes.ji().long(__dependencies.modes.Sa())}, ${__dependencies.scenarios.Ln[Ws].at}`:"",1.9)}

function Wr(n){n===La||!["intro","play","end"].includes(He)||(La=n,__dependencies.pt("#pause").hidden=!n,__dependencies.pt("#banner").style.visibility=n?"hidden":"",__dependencies.pt("#pEnd").hidden=__dependencies.pi.mode!=="infinito"||He==="intro",__dependencies.my(n),n?__dependencies.pt("#pGo").focus({preventScroll:!0}):(document.activeElement?.blur?.(),Zl=0))}

function L3(n){let e=n.a>=0?Sg(n.a):null,t=n.b>=0&&n.b<3?Sg(n.b):null,i=n.a>=0?__dependencies.roster.ni(n.a).main:__dependencies.geometry.Xe;switch(n.t){case"jump":__dependencies.$e("jump",__dependencies.roster.ht[n.a]),e?.poke(5),n.y>-.1&&__dependencies.ze.dust(5,n.x,n.z,2);break;case"land":__dependencies.$e("land",n.v),e?.poke(-Math.min(9,n.v*.6)),n.v>6&&__dependencies.ze.dust(7,n.x,n.z,3);break;case"dash":__dependencies.$e("dash",__dependencies.roster.ht[n.a]),e?.poke(-3),__dependencies.ze.dust(4,n.x,n.z,2.4);break;case"slamStart":e?.poke(5);break;case"slam":__dependencies.$e("slam"),e?.poke(-9),Qi(.5),Ms=Math.max(Ms,.045),__dependencies.ze.decal(n.x,n.z,n.v,.42,__dependencies.geometry.Fe,0),__dependencies.ze.dust(14,n.x,n.z,7),yn+=.12;break;case"hit":__dependencies.$e("hit",.5+n.v*.5),t?.poke(-6),Qi(.42*n.v),Ms=Math.max(Ms,.07*n.v),__dependencies.ze.burst(9,n.x,n.y,n.z,8,4,[__dependencies.geometry.Fe,__dependencies.geometry.Xe],.34,.6,__dependencies.particles.lt.STAR),n.v>=1&&__dependencies.ze.word(I3[P3++%3],n.x,n.y+1.5,n.z,1.35),yn+=.2*n.v,__dependencies.input.Nu(n.b,.8*n.v,140);break;case"clash":__dependencies.$e("hit",1),Qi(.5),Ms=.09,e?.poke(-6),t?.poke(-6),__dependencies.ze.burst(14,n.x,n.y,n.z,9,5,[__dependencies.geometry.Fe,__dependencies.geometry.Xe,__dependencies.geometry.At],.4,.7,__dependencies.particles.lt.STAR),__dependencies.ze.word(4,n.x,n.y+1.5,n.z,1.35),yn+=.25;break;case"chair":__dependencies.$e("chair"),t?.poke(-9),Qi(.8),Ms=.13,__dependencies.ze.burst(18,n.x,n.y,n.z,11,6,[__dependencies.geometry.Fe,__dependencies.geometry.Xe],.5,.85,__dependencies.particles.lt.STAR),__dependencies.ze.word(6,n.x,n.y+1.6,n.z,1.9,1),yn+=.5,__dependencies.input.Nu(n.b,1,260);break;case"squash":__dependencies.$e("hit",1),Qi(.4),t?.poke(-12),__dependencies.ze.word(1,n.x,1.8,n.z,1.4),yn+=.3;break;case"rope":__dependencies.$e("rope"),__dependencies.Ss.pluck(n.b,n.x,n.z,n.v),e?.poke(-5),n.v>7&&(__dependencies.ze.word(3,n.x,n.y+1.4,n.z,1.15,.6),yn+=.08);break;case"crack":__dependencies.$e("crack"),__dependencies.ze.burst(6,n.x,.1,n.z,4,4,[__dependencies.geometry.Xe,__dependencies.geometry.gt],.5,.16,__dependencies.particles.lt.CONF);break;case"tile":__dependencies.$e("tile"),__dependencies.ze.burst(3,n.x,0,n.z,2,2,__dependencies.geometry.Xe,.5,.45,__dependencies.particles.lt.PUFF);break;case"rumble":__dependencies.$e("rumble"),Qi(.18);break;case"ropeWarn":__dependencies.$e("rumble");break;case"ropesOff":__dependencies.Ss.off=__dependencies.Ss.have,__dependencies.$e("bell",2),__dependencies.$e("roar",1),Qi(.4),yn=.9,__dependencies.ui.Pi(__dependencies.Ss.have?"\xA1Sin cuerdas!":"\xA1Se cae la lona!",$y?"":"Lo que se pone rojo no aguanta",2,!0),$y=!0,Ql(!0,108);break;case"restore":__dependencies.Ss.reset(!0),__dependencies.$e("bell",1),__dependencies.$e("fanfare"),__dependencies.ui.Pi("\xA1Lona nueva!","",1.3,!0),Ql(!0,98),yn=.6;break;case"gust":__dependencies.$e("wind",n.v),!n.v&&a_++<3&&__dependencies.ui.Pi("\xA1Viento!","Sopla hacia "+(n.x>0?"la derecha":n.x<0?"la izquierda":n.z>0?"el frente":"el fondo"),1.5,!0);break;case"rockIn":__dependencies.$e("throw"),__dependencies.ze.decal(n.x,n.z,1.7,1.3,__dependencies.geometry.At,2);break;case"cat":__dependencies.$e("bell",1),__dependencies.ui.Pi("\xA1Cae pan de muerto!","",1,!0),__dependencies.ze.petalos(16,n.x,6,n.z,3,3);break;case"pan":__dependencies.$e("bell",2),__dependencies.ze.burst(18,n.x,n.y,n.z,4,6,["#ffc213","#ffffff"],.7,.4,__dependencies.particles.lt.STAR),__dependencies.ui.Pi("\xA1Pan de muerto!","M\xE1s veloz y casi no te mueven",1.4,!0);break;case"skPow":__dependencies.$e("bell",1),__dependencies.ze.burst(12,n.x,n.y,n.z,3,5,["#ff4b97","#ffffff"],.6,.4,__dependencies.particles.lt.STAR);break;case"skUp":__dependencies.$e("slam"),Qi(.2),__dependencies.ze.dust(12,n.x,n.z,3.5),__dependencies.ze.decal(n.x,n.z,1.5,1.3,__dependencies.geometry.At,2),n.v===1&&__dependencies.ui.Pi("\xA1Se abren las tumbas!","Embiste a las calacas para desarmarlas",1.7,!0);break;case"skOut":__dependencies.$e("land",9),__dependencies.ze.dust(8,n.x,n.z,2.5),__dependencies.ze.petalos(14,n.x,.4,n.z,3,6);break;case"skWind":__dependencies.$e("throw");break;case"skPush":__dependencies.ze.dust(6,n.x,n.z,3),__dependencies.ze.word(1,n.x,2.4,n.z,1,.6),__dependencies.$e("hit",.8),Qi(.25),__dependencies.ze.burst(10,n.x,n.y,n.z,5,4,["#fff3d6","#ff8a1c"],.4,.3,__dependencies.particles.lt.STAR);break;case"skDie":__dependencies.$e("hit",1),Qi(.3),__dependencies.ze.petalos(12,n.x,n.y,n.z,3,4);break;case"rock":__dependencies.$e("slam"),Qi(.35),__dependencies.ze.dust(12,n.x,n.z,6),__dependencies.ze.burst(12,n.x,.4,n.z,5,5,[__dependencies.geometry.At,__dependencies.geometry.Ti],.5,.6,__dependencies.particles.lt.FLAME),__dependencies.ze.decal(n.x,n.z,2,.4,__dependencies.geometry.Ti,0),yn+=.1;break;case"golden":__dependencies.$e("bell",3),__dependencies.$e("roar",1.2),yn=1,__dependencies.ui.Pi("Muerte s\xFAbita","Quien se adelante, gana",2,!0),Ql(!0,116);break;case"back":__dependencies.$e("jump",__dependencies.roster.ht[n.a]),__dependencies.ze.decal(n.x,n.z,1.5,.9,i,2);break;case"belt":__dependencies.$e("pickup"),e?.poke(6),__dependencies.ze.burst(16,n.x,n.y+1,n.z,6,6,[__dependencies.geometry.Fe,__dependencies.geometry.Xe],.6,.7,__dependencies.particles.lt.STAR),__dependencies.ze.decal(n.x,n.z,2.2,.5,__dependencies.geometry.Fe,0),yn+=.25,n.v||__dependencies.ui.Pi(`${__dependencies.roster.ni(n.a).name} trae el cintur\xF3n`,"Qu\xEDtenselo con un tope o una plancha",1.6,!0);break;case"pickup":__dependencies.$e("pickup"),e?.poke(6),__dependencies.ze.burst(10,n.x,n.y,n.z,4,4,[i,__dependencies.geometry.Fe],.45,.5,__dependencies.particles.lt.STAR),yn+=.1;break;case"pinata":__dependencies.$e("throw"),__dependencies.ze.decal(n.x,n.z,1.3,1.1,__dependencies.geometry.At,2),__dependencies.ze.word(7,n.x,3.4,n.z,1.35,1.1);break;case"bounce":__dependencies.$e("land",9),__dependencies.ze.dust(6,n.x,n.z,2.5);break;case"kick":__dependencies.$e("hit",.7),Qi(.25),__dependencies.ze.burst(8,n.x,n.y,n.z,6,4,[__dependencies.geometry.At,__dependencies.geometry.Fe],.5,.22,__dependencies.particles.lt.CONF);break;case"boom":__dependencies.$e("boom"),__dependencies.$e("roar",1),Qi(1),Ms=.08,__dependencies.ze.confetti(90,n.x,.8,n.z,12,11),__dependencies.ze.decal(n.x,n.z,3.8,.5,__dependencies.geometry.Ti,0),__dependencies.ze.burst(16,n.x,.8,n.z,9,5,[__dependencies.geometry.Fe,__dependencies.geometry.Xe],.45,1,__dependencies.particles.lt.STAR),__dependencies.ze.dust(16,n.x,n.z,8),yn+=.6;break;case"throw":__dependencies.$e("throw");break;case"splat":__dependencies.$e("splat"),n.v&&(__dependencies.ze.decal(n.x,n.z,1.15,5,__dependencies.geometry.At,1),__dependencies.ze.burst(12,n.x,.2,n.z,5,5,__dependencies.geometry.At,.6,.24,__dependencies.particles.lt.DROP),__dependencies.ze.word(5,n.x,1.5,n.z,1.05,.6));break;case"out":if(__dependencies.$e("fall",__dependencies.roster.ht[n.a]),__dependencies.$e("roar",1.1),__dependencies.Zu.ripple(n.x,n.z),Qi(.3),yn=1,s_=n.a,N3(n.x,n.z),__dependencies.input.Nu(n.a,1,400),__dependencies.pi.respawn){He==="play"&&D3(n);break}if(He==="play"&&n.v>1){let s=__dependencies.roster.ni(n.a),r=n.b>=0?__dependencies.Ku(__dependencies.roster.ni(n.b).name):"";__dependencies.ui.Pi(`${s.name} al p\xFAblico`,r?`${s.f?"La":"Lo"} tumb\xF3 ${r}`:s.f?"Se cay\xF3 solita":"Se cay\xF3 solito",1.5,!0)}break;case"win":U3();break}}

function N3(n,e){let t=__dependencies.scenarios.Ln[Ws].id;t==="xochimilco"?(__dependencies.$e("splat"),__dependencies.ze.burst(34,n,-9,e,5,17,["#d8fff6","#7fe6da",__dependencies.geometry.Xe],1.3,.55,__dependencies.particles.lt.DROP)):t==="volcan"?(__dependencies.$e("boom"),__dependencies.ze.burst(30,n,-9,e,5,15,[__dependencies.geometry.At,__dependencies.geometry.Ti],1.1,1.1,__dependencies.particles.lt.FLAME),__dependencies.ze.burst(14,n,-9,e,6,16,[__dependencies.geometry.Fe,__dependencies.geometry.Ti],1.3,.4,__dependencies.particles.lt.DROP)):t==="nevado"?__dependencies.ze.burst(30,n,-9,e,5,13,["#ffffff","#cfeefb"],1.2,.9,__dependencies.particles.lt.PUFF):t==="luna"?__dependencies.ze.burst(26,n,-9,e,5,13,["#d9d6f7",__dependencies.geometry.Fe,"#ffffff"],1.3,.8,__dependencies.particles.lt.STAR):t==="panteon"?__dependencies.ze.burst(34,n,-9,e,5,16,["#ff8a1c","#ffa51f","#f57a0e","#ffb02a"],2.8,.34,__dependencies.particles.lt.PETAL):__dependencies.ze.confetti(34,n,-7,e,5,13)}

function D3(n){let e=__dependencies.roster.ni(n.a),t=__dependencies.Wi[n.a],i=n.b>=0?__dependencies.roster.ni(n.b):null;__dependencies.pi.mode==="vidas"?t.lives?__dependencies.ui.Pi(`${e.name} pierde una vida`,t.lives===1?"Le queda una":`Le quedan ${t.lives}`,1.3,!0):__dependencies.ui.Pi(`${e.name} ${e.f?"eliminada":"eliminado"}`,"Avienta jitomates desde el p\xFAblico",1.6,!0):__dependencies.pi.mode!=="cinturon"&&(i?__dependencies.ui.Pi(`Punto para ${i.name}`,`Tumb\xF3 a ${__dependencies.Ku(e.name)}`,1.2,!0):__dependencies.ui.Pi(`${e.name} se cae ${e.f?"sola":"solo"}`,"Pierde un punto",1.2,!0))}

function U3(){nc("end"),Kl=.28,yn=1,__dependencies.$e("bell",3),__dependencies.$e("roar",1.6),__dependencies.ui.Zd(__dependencies.cn.winner);let n=__dependencies.Wi[__dependencies.cn.winner],e=__dependencies.roster.ni(__dependencies.cn.winner),t=__dependencies.pi.mode!=="rondas"||n.caidas>=__dependencies.pi.goal;__dependencies.ui.Pi(t?e.f?"\xA1Campeona!":"\xA1Campe\xF3n!":e.name,t?`${__dependencies.Ku(e.name)} gana ${__dependencies.modes.ji().title(__dependencies.pi.goal)}`:n.caidas===__dependencies.pi.goal-1?"A una ronda del cintur\xF3n":n.caidas===1?"Primera ronda a su favor":`${n.caidas} rondas a su favor`,2.6,"win"),__dependencies.ze.show(!1),__dependencies.ze.confetti(70,n.x,2,n.z,8,10)}

function p_(){Wr(!1);let n=__dependencies.Wi.filter(e=>e.on).sort((e,t)=>t.pts-e.pts||t.tumbados-e.tumbados);if(!n.length)return Eo();__dependencies.cn.winner=n[0].i,__dependencies.cn.tie=n.length>1&&n[0].pts===n[1].pts,__dependencies.cn.over=!0,Dg()}

function Dg(){nc("champ"),__dependencies.mu(!0),__dependencies.cn.gust=0,__dependencies.Zt.on=!1;for(let n of __dependencies.Fs)n.on=!1;__dependencies.is.dirty=!0,__dependencies.is.rise=1,__dependencies.Ss.reset(),__dependencies.ze.clear(),__dependencies.ze.show(!1),u_(),fr=!0,__dependencies.pt("#banner").classList.remove("in"),__dependencies.En.forEach((n,e)=>{n.belt.visible=!__dependencies.cn.tie&&e===__dependencies.roster.ht[__dependencies.cn.winner],n.chair.visible=!1}),__dependencies.ui.Xm(__dependencies.cn.winner,__dependencies.progress.Cy(__dependencies.cn.tie?-1:__dependencies.roster.ht[__dependencies.cn.winner],__dependencies.Wi.reduce((n,e)=>n+(e.on?e.tumbados:0),0),Rg)),__dependencies.$e("fanfare"),Ql(!0,92),yn=1;for(let n of[...__dependencies.Cr,...__dependencies.ir,...__dependencies.Ir])n.on=!1}

function F3(){let n=0,e=0,t=0,i=99,s=-99,r=99,a=-99;for(let g of __dependencies.Wi){if(g.out)continue;let d=Math.max(-9,Math.min(9,g.x)),v=Math.max(-9,Math.min(9,g.z));e+=d,t+=v,n++,i=Math.min(i,d),s=Math.max(s,d),r=Math.min(r,v),a=Math.max(a,v)}n?(e/=n,t/=n):(e=t=0,i=r=-4,s=a=4);let l=__dependencies.Ut.aspect,o=He==="end"&&es>.25,c=__dependencies.Wi.some(g=>g.out&&g.on&&(!__dependencies.pi.respawn||g.lives===0))&&!o,u=Math.max((s-i)/Math.min(1.75,l),(a-r)*1.05);c&&(u=Math.max(u,11));let h=o?14:26.6+Math.max(0,u-9)*.45;He==="intro"&&(h=31-Math.min(1,es/2)*2),l<1.45&&(h*=Math.min(2.2,1.45/l)**.85);let f=o?1:c?.12:.26;Li=34,ts.set(e*f,.2,t*f-(o?0:.35)),o&&(ts.y=2.1);let p=o?.52:.84;Vs.set(ts.x*(o?1:.9),Math.sin(p)*h+(o?1.5:0),ts.z+Math.cos(p)*h)}

function jy(n,e){if((He==="intro"||He==="play"||He==="end")&&F3(),fr&&(Ca.copy(Vs),Gr.copy(ts),fr=!1,__dependencies.Ut.fov!==Li&&(__dependencies.Ut.fov=Li),__dependencies.Ut.updateProjectionMatrix()),He==="draw"){let r=__dependencies.ui.n0[__dependencies.scenarios.Ln[Ws].id];Vs.set(...r.p),ts.set(...r.l),Ca.copy(Vs),Gr.copy(ts),Li=__dependencies.draw.pg(r,__dependencies.Ut.aspect),__dependencies.Ut.fov=Li,__dependencies.Ut.updateProjectionMatrix()}let t=1-Math.exp(-(He==="end"?4.5:He==="intro"?2.8:__dependencies.un.on?8:3.4)*e);__dependencies.Ut.fov!==Li&&(__dependencies.Ut.fov=Math.abs(Li-__dependencies.Ut.fov)<.02?Li:__dependencies.Ut.fov+(Li-__dependencies.Ut.fov)*t,__dependencies.Ut.updateProjectionMatrix()),Ca.lerp(Vs,t),Gr.lerp(ts,t),$l=Math.max(0,$l-e*2.1);let i=$l*$l*.55,s=performance.now()*.001;if(__dependencies.Ut.position.set(Ca.x+Math.sin(s*61)*i,Ca.y+Math.sin(s*73+1)*i,Ca.z+Math.sin(s*67+2)*i*.6),He==="champ")__dependencies.di||(__dependencies.Ut.position.x+=Math.sin(s*.35)*.16);else if(__dependencies.$t.on&&!__dependencies.di){let r=__dependencies.$t.mt<4?__dependencies.$t.mouse:[0,0];ai[0]+=(r[0]*.34-ai[0])*(1-Math.exp(-3*e)),ai[1]+=(r[1]*.14-ai[1])*(1-Math.exp(-3*e));let a=__dependencies.$t.push*__dependencies.$t.push*(3-2*__dependencies.$t.push)*.28;__dependencies.Ut.position.x+=Math.sin(__dependencies.geometry.tt.uTime.value*.42)*.24+ai[0],__dependencies.Ut.position.y+=Math.sin(__dependencies.geometry.tt.uTime.value*.31)*.05+ai[1],__dependencies.Ut.position.z-=a}else if(__dependencies.oi.on&&!__dependencies.di){let r=__dependencies.$t.mt<4?__dependencies.$t.mouse:[0,0];ai[0]+=(r[0]*.22-ai[0])*(1-Math.exp(-3*e)),ai[1]+=(r[1]*.08-ai[1])*(1-Math.exp(-3*e)),__dependencies.Ut.position.x+=ai[0],__dependencies.Ut.position.y+=ai[1]}if(__dependencies.un.on){let r=__dependencies.$t.mt<4&&!__dependencies.di?__dependencies.$t.mouse:[0,0],a=__dependencies.un.push*__dependencies.un.push*.22;ai[0]+=(r[0]*.3-ai[0])*(1-Math.exp(-3*e)),ai[1]+=(r[1]*.12-ai[1])*(1-Math.exp(-3*e)),__dependencies.Ut.position.x+=ai[0]+(__dependencies.di?0:Math.sin(__dependencies.geometry.tt.uTime.value*.45)*.16),__dependencies.Ut.position.y+=ai[1],__dependencies.Ut.position.lerp(Gr,a),__dependencies.$t.mt+=e}__dependencies.Ut.lookAt(Gr.x,Gr.y,Gr.z),__dependencies.un.on?(u0+=((hs?0:__dependencies.un.cam.rq)-u0)*(__dependencies.di?1:t),__dependencies.Ut.rotateZ(u0),__dependencies.Ut.updateMatrixWorld(),__dependencies.un.centra(__dependencies.Ut),__dependencies.ui.km(__dependencies.un.fal,__dependencies.un.letrero(__dependencies.Ut,__dependencies.pt("#mlist").offsetTop+__dependencies.pt("#modes").offsetTop))):u0=0}

export const __bindings = {
  get C3() { return C3; },
  set C3(value) { C3 = value; },
  get Ca() { return Ca; },
  set Ca(value) { Ca = value; },
  get Dg() { return Dg; },
  set Dg(value) { Dg = value; },
  get Eg() { return Eg; },
  set Eg(value) { Eg = value; },
  get Eo() { return Eo; },
  set Eo(value) { Eo = value; },
  get Gr() { return Gr; },
  set Gr(value) { Gr = value; },
  get He() { return He; },
  set He(value) { He = value; },
  get Ig() { return Ig; },
  set Ig(value) { Ig = value; },
  get Ju() { return Ju; },
  set Ju(value) { Ju = value; },
  get Kl() { return Kl; },
  set Kl(value) { Kl = value; },
  get L3() { return L3; },
  set L3(value) { L3 = value; },
  get La() { return La; },
  set La(value) { La = value; },
  get Lg() { return Lg; },
  set Lg(value) { Lg = value; },
  get Mg() { return Mg; },
  set Mg(value) { Mg = value; },
  get Mo() { return Mo; },
  set Mo(value) { Mo = value; },
  get Ms() { return Ms; },
  set Ms(value) { Ms = value; },
  get Na() { return Na; },
  set Na(value) { Na = value; },
  get Pg() { return Pg; },
  set Pg(value) { Pg = value; },
  get Qi() { return Qi; },
  set Qi(value) { Qi = value; },
  get Qu() { return Qu; },
  set Qu(value) { Qu = value; },
  get Rg() { return Rg; },
  set Rg(value) { Rg = value; },
  get Sg() { return Sg; },
  set Sg(value) { Sg = value; },
  get To() { return To; },
  set To(value) { To = value; },
  get Wr() { return Wr; },
  set Wr(value) { Wr = value; },
  get Ws() { return Ws; },
  set Ws(value) { Ws = value; },
  get Xl() { return Xl; },
  set Xl(value) { Xl = value; },
  get Zl() { return Zl; },
  set Zl(value) { Zl = value; },
  get Zy() { return Zy; },
  set Zy(value) { Zy = value; },
  get _g() { return _g; },
  set _g(value) { _g = value; },
  get c0() { return c0; },
  set c0(value) { c0 = value; },
  get d_() { return d_; },
  set d_(value) { d_ = value; },
  get es() { return es; },
  set es(value) { es = value; },
  get f_() { return f_; },
  set f_(value) { f_ = value; },
  get fr() { return fr; },
  set fr(value) { fr = value; },
  get g0() { return g0; },
  set g0(value) { g0 = value; },
  get h_() { return h_; },
  set h_(value) { h_ = value; },
  get hs() { return hs; },
  set hs(value) { hs = value; },
  get i_() { return i_; },
  set i_(value) { i_ = value; },
  get ju() { return ju; },
  set ju(value) { ju = value; },
  get jy() { return jy; },
  set jy(value) { jy = value; },
  get l_() { return l_; },
  set l_(value) { l_ = value; },
  get m0() { return m0; },
  set m0(value) { m0 = value; },
  get nc() { return nc; },
  set nc(value) { nc = value; },
  get ns() { return ns; },
  set ns(value) { ns = value; },
  get p0() { return p0; },
  set p0(value) { p0 = value; },
  get p_() { return p_; },
  set p_(value) { p_ = value; },
  get r_() { return r_; },
  set r_(value) { r_ = value; },
  get tc() { return tc; },
  set tc(value) { tc = value; },
  get u_() { return u_; },
  set u_(value) { u_ = value; },
  get ur() { return ur; },
  set ur(value) { ur = value; },
  get wg() { return wg; },
  set wg(value) { wg = value; },
  get wo() { return wo; },
  set wo(value) { wo = value; },
  get yg() { return yg; },
  set yg(value) { yg = value; },
  get yn() { return yn; },
  set yn(value) { yn = value; },
};

export function initializeRuntime(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  Ju = !0;
  He = "load";
  La = !1;
  i_ = !1;
  es = 0;
  bo = 0;
  Kl = 1;
  Ms = 0;
  $l = 0;
  yn = .15;
  Xl = 0;
  Zl = 0;
  fr = !0;
  s_ = -1;
  $y = !1;
  r_ = 0;
  a_ = 0;
  Mg = -1;
  Zy = 0;
  Rg = 0;
  Ca = new __dependencies.vendor.U(0,20,20);
  Gr = new __dependencies.vendor.U;
  Vs = new __dependencies.vendor.U;
  ts = new __dependencies.vendor.U;
  Li = 34;
  yg = new __dependencies.vendor.U;
  ns = __dependencies.geometry._t.map(()=>({x:0,y:0,z:0,yaw:0,hop:0,act:0,mode:"",show:!0,ghost:!1}));
  Sg = n=>__dependencies.En[__dependencies.roster.ht[n]]||null;
  nc = n=>{He=n,es=0,document.body.dataset.s=n==="intro"||n==="end"?"play":n};
  Ws = 0;
  wg = -1;
  Ql = (n,e)=>__dependencies.Tm(n,e+__dependencies.scenarios.Ln[Ws].bpm,__dependencies.scenarios.Ln[Ws].key);
  o_ = n=>{__dependencies.Xr.visible=n,__dependencies.hr.uniforms.uRing.value=__dependencies.geometry.tt.uShow.value=n?0:1,n&&(__dependencies.$t.stage(!1),__dependencies.oi.stage(!1),__dependencies.un.stage(!1),__dependencies.t_.visible=!0,__dependencies.hr.uniforms.uForo.value=0,__dependencies.jl.forEach(e=>e.visible=!1),__dependencies.En.forEach(e=>e.ghost(!1)),__dependencies.ze.tags.forEach(e=>e.scale.setScalar(.85)))};
  wo = ()=>He==="menu"||He==="mode";
  c0 = ["lobby","ropero","modo","tienda","pase","ajustes"];
  Tg = {lobby:["#ffc51f","#ff6a12","#c0125a"],ropero:["#45c8f5","#1587d8","#a5e8fd"],modo:["#9a5ff7","#5630cf","#cbabff"],tienda:["#5a5cec","#2b2b9f","#9a9afa"],pase:["#ffcf24","#c7176c","#4b168a"],ajustes:["#22c9aa","#0a8b87","#93f0db"]};
  Eg = Tg.lobby.map(()=>new __dependencies.vendor.rt);
  l_ = ["ra","rb","rc"];
  Mo = 1;
  m0 = (n,e)=>{Tg[n].forEach((t,i)=>Eg[i].set(t)),__dependencies.En.forEach(t=>t.u.uGC.value.set(Tg[n][1])),e&&l_.forEach((t,i)=>__dependencies.hr.uniforms[t].value.copy(Eg[i]))};
  ju = ()=>He==="mode"?"modo":__dependencies.ui.ct.tab;
  hs = 0;
  c_ = ()=>{hs=0,document.body.classList.remove("va")};
  R3 = 2.62;
  tc = [-1,-1,-1];
  To = 0;
  So = 0;
  x0 = !1;
  f0 = !1;
  Ag = 0;
  _g = ()=>{To=So=Ag=0,x0=!1};
  document.querySelectorAll(".spin").forEach(n=>{let e=0,t=0;n.onpointerdown=i=>{if(!i.button){try{n.setPointerCapture(i.pointerId)}catch{}f0=x0=!0,So=0,e=i.clientX,t=i.timeStamp}},n.onpointermove=i=>{if(!f0)return;let s=(i.clientX-e)*.011,r=Math.max(1,i.timeStamp-t)/1e3;To+=s,So=Math.max(-9,Math.min(9,So*.5+s/r*.5)),e=i.clientX,t=i.timeStamp},n.onpointerup=n.onpointercancel=i=>{i.timeStamp-t>90&&(So=0),f0=!1}});
  Ng = ()=>__dependencies.input.Kt.filter(Boolean).length;
  Qi = n=>{$l=Math.min(1,$l+n*(__dependencies.di?.25:1))};
  I3 = [0,1,2];
  P3 = 0;
  ai = [0,0];
  u0 = 0;
}
