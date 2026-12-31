/**
 * Extracted animation system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let Ht;
let Hv;
let cs;
let Ad;
let sm;
let kv;
let aE;
let _l;
let bl;
let Su;
let vs;
let wu;
let rn;
let Z;
let Fn;
let rm;
let ci;
let tn;
let Wt;
let Os;
let Ei;
let On;
let pn;
let Ct;
let ha;
let oE;
let vn;
let lE;
let im;
let Gv;
let cE;
let Rd;
let uE;
let hE;
let fE;
let dE;
let am;
let Sl;
let lo;
let Lr;
let Pr;
let oo;
let pE;
let SC;
let Cd;
let El;
let wl;
let an;
let da;
let Vv;
let Tl;
let Tu;

function Ai(n,e){let t=n.v,i=n.i;t.kind=e,t.t=t.pt=0,t.pt=-1e-6,t.dead=0,t.clip=e==="firma"?cE[i]:e==="entra"?[Rd[i]+(i===5?.62:.5),hE]:e==="susto"?fE:e==="aplaude"?dE[i]:Gv[i][t.n++%2]}

function Ml(n,e,t,i,s){let r=n.v;n.v=am(n.i),e!=="base"&&(Ai(n,e),e==="gesto"&&(n.v.clip=Gv[n.i][t%2]),n.v.t=n.v.pt=i-.6);for(let a=0;a<24;a++)fa(n,.8,.025,{still:!0});if(s)for(let a=0;a<24;a++)s(n),n.apply(.05,16),n.face(.05);n.v=r}

function fa(n,e,t,i){rn=n,Z=n.v,Fn=n.fc,rm=i.on||(()=>{}),Z.dt=t,Z.fly=!1,Z.air=0,Z.x=0,Z.y=.6,Z.sp=.17,Z.lx=Z.rx=0,Z.wing=0,Z.tail=Ht(e*2.4)*.25,Z.snap=0,Fn.px=Fn.py=0;let s=i.still?.8:e+n.i*1.37;lE[n.i](s);let r=!1,a=9;Z.clip?(Z.pt=Z.t,Z.t+=t,Z.t>=Z.clip[0]?(Z.clip=null,Z.kind="",Z.wait=1.6+bl()*3):(Z.snap=0,r=Z.kind!=="gesto",a=Z.kind==="gesto"?13:17,Z.clip[1](Z.t))):!i.still&&(Z.wait-=t)<0&&i.free&&Ai(n,"gesto");let l=i.gaze,o=l?l[0]:i.look||0,c=l?l[1]:0,u=1-Math.exp(-7*t),h=r?0:l?1:.8;if(Z.gx+=(o*h-Z.gx)*u,Z.gy+=(c*h-Z.gy)*u,cs(Z.gx)+cs(Z.gy)>.01){let x=n.tgt,M=r?1:1-Ad(1,cs(Z.gx)+cs(Z.gy))*.7;x[7]=x[7]*M+Z.gx*.75,x[6]-=Z.gy*.35,Fn.px=Su(Fn.px*M+Z.gx*1.3,-1,1),Fn.py=Su(Fn.py+Z.gy,-1,1)}let f=n.tgt,p=n.b,g=!Z.fly;n.set(5,Z.lx-(g?f[0]:0),0,-Z.sp-(g?f[2]+Z.x*1.7:0)),n.set(6,Z.rx-(g?f[0]:0),0,Z.sp-(g?f[2]+Z.x*1.7:0));let d=1-Math.exp(-(Z.fly?26:a+4)*t);n.hy+=(Z.y-n.hy)*d,p[0].position.y=n.hy,p[0].position.x+=(Z.x-p[0].position.x)*d;let v=g?Su((n.hy-.1)/.5,.3,1.08)/sm(.8,Hv(Z.sp)):1;if(p[5].scale.y+=(v-p[5].scale.y)*d,p[6].scale.y=p[5].scale.y,p[7].scale.x+=(1+Z.wing-p[7].scale.x)*d,p[16].rotation.set(0,Z.tail,Z.tail*.6),Z.snap){let x=1-Math.exp(-Z.snap*t);n.cur[7]+=(f[7]-n.cur[7])*x,n.cur[8]+=(f[8]-n.cur[8])*x}return n.apply(t,a),n.face(t),Z.air}

function Id(n,e=3){let t=new __dependencies.geometry.Ot,i="#ffffff",s="#ff0000",r="#00ff00",a="#0000ff",l="#ffff00",o="#00ffff";t.add(__dependencies.geometry.Ge(.93,.95,.05,44),i,{p:[0,-.025,0]}).add(__dependencies.geometry.Ge(1,1,.17,44),a,{p:[0,-.12,0]}).add(__dependencies.geometry.Ge(.94,.98,.26,44),s,{p:[0,-.32,0]}).add(__dependencies.geometry.Ge(1.04,1.07,.08,44),l,{p:[0,-.48,0]}).add(__dependencies.geometry.Ge(.92,.92,6.5,32),s,{p:[0,-3.75,0]});for(let h=0;h<24;h++){let f=(h+.5)/24*Math.PI*2;t.add(__dependencies.geometry.we(.052,8,6),o,{p:[Pr(f)*1,-.12,oo(f)*1]})}let c=__dependencies.geometry.weldGeo(t.build()),u=__dependencies.geometry.wi(.028);return Array.from({length:e},()=>{let h={pA:{value:Lr("#f0249a")},pB:{value:Lr("#ff8bcd")},pC:{value:Lr("#a80f6c")},uLit:{value:1},uHit:{value:9},uPie:{value:new lo(0,0,1)}},f=__dependencies.geometry.Gn({key:"ped",shade:[.5,.34,.62]},g=>{Object.assign(g.uniforms,h),g.vertexShader=g.vertexShader.replace("#include <common>",`#include <common>
varying vec3 vQ;`).replace("#include <begin_vertex>",`#include <begin_vertex>
vQ = position;`),g.fragmentShader=g.fragmentShader.replace("#include <common>",`#include <common>
varying vec3 vQ; uniform vec3 pA, pB, pC, uPie; uniform float uLit, uHit;`).replace("#include <color_fragment>",`
        vec3 m = vColor.rgb, pc; float ang = atan(vQ.x, vQ.z), rr = length(vQ.xz) / 0.93, on = mix(0.34, 1.0, uLit);
        if (m.r > 0.9 && m.b > 0.9) {
          float px = fwidth(rr) * 1.2, sol = 0.6 + 0.17 * abs(fract(ang * 2.5465) - 0.5) * 2.0;
          pc = mix(pA, pB, 0.5 + 0.5 * smoothstep(-0.08, 0.08, sin(ang * 16.0))); pc = mix(pB, pc, smoothstep(sol - px, sol + px, rr)); pc = mix(pA, pc, smoothstep(0.4 - px, 0.4 + px, rr)); pc = mix(pC, pc, smoothstep(0.0, px, abs(rr - 0.9) - 0.025)); pc = mix(pC, pc, smoothstep(0.0, px, abs(rr - sol) - 0.018));
          pc *= mix(0.72, 1.12, smoothstep(1.0, 0.2, rr)) * on;
          float w = uHit * 2.4; totalEmissiveRadiance += vec3(1.0, 0.93, 0.62) * smoothstep(0.13, 0.05, abs(rr - w)) * smoothstep(1.2, 0.2, w);      // onda del golpe
          vec2 q = (vQ.xz - uPie.xy) / vec2(0.5, 0.36); pc *= 1.0 - 0.62 * uPie.z * smoothstep(1.15, 0.35, length(q));                                 // sombra de contacto
        } else if (m.g > 0.9 && m.b > 0.9) { float n = floor((ang / 6.2832 + 0.5) * 24.0), b = step(mod(n - floor(uTime * 7.0), 4.0), 0.5); b = max(b, step(uHit, 0.5) * step(0.5, fract(uHit * 9.0))) * uLit; pc = mix(vec3(0.24, 0.13, 0.05), vec3(1.0, 0.72, 0.2), 0.3 + 0.7 * uLit); totalEmissiveRadiance += vec3(0.8, 0.62, 0.3) * b; }
        else if (m.r > 0.9 && m.g > 0.9) pc = vec3(1.0, 0.54, 0.006) * mix(0.55, 1.0, uLit);
        else if (m.b > 0.9) pc = pC * on; else pc = mix(pA, pC, 0.8 * step(0.5, fract(ang * 3.8197))) * mix(0.8, 1.0, smoothstep(-0.8, -0.2, vQ.y)) * on;
        diffuseColor.rgb = pc;`)}),p=new __dependencies.vendor.Je(c,f);return p.receiveShadow=!0,p.add(new __dependencies.vendor.Je(c,u)),p.visible=!1,p.u=h,n.add(p),p})}

export const __bindings = {
  get Ai() { return Ai; },
  set Ai(value) { Ai = value; },
  get Cd() { return Cd; },
  set Cd(value) { Cd = value; },
  get El() { return El; },
  set El(value) { El = value; },
  get Id() { return Id; },
  set Id(value) { Id = value; },
  get Lr() { return Lr; },
  set Lr(value) { Lr = value; },
  get Ml() { return Ml; },
  set Ml(value) { Ml = value; },
  get Pr() { return Pr; },
  set Pr(value) { Pr = value; },
  get Rd() { return Rd; },
  set Rd(value) { Rd = value; },
  get Sl() { return Sl; },
  set Sl(value) { Sl = value; },
  get Tl() { return Tl; },
  set Tl(value) { Tl = value; },
  get Tu() { return Tu; },
  set Tu(value) { Tu = value; },
  get Vv() { return Vv; },
  set Vv(value) { Vv = value; },
  get am() { return am; },
  set am(value) { am = value; },
  get an() { return an; },
  set an(value) { an = value; },
  get da() { return da; },
  set da(value) { da = value; },
  get fa() { return fa; },
  set fa(value) { fa = value; },
  get lo() { return lo; },
  set lo(value) { lo = value; },
  get oo() { return oo; },
  set oo(value) { oo = value; },
  get pE() { return pE; },
  set pE(value) { pE = value; },
  get wl() { return wl; },
  set wl(value) { wl = value; },
};

export function initializeAnimation(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  Float32Array.prototype.set3=function(n,e,t,i){n*=3,this[n]=e,this[n+1]=t,this[n+2]=i};
  Float32Array.prototype.set4=function(n,e,t,i,s){n*=4,this[n]=e,this[n+1]=t,this[n+2]=i,this[n+3]=s};
  ({sin:Ht,cos:Hv,abs:cs,min:Ad,max:sm,floor:kv,PI:aE} = Math);
  _l = aE*2;
  bl = Math.random;
  Su = (n,e,t)=>sm(e,Ad(t,n));
  vs = (n,e,t)=>(t=Su((t-n)/(e-n),0,1),t*t*(3-2*t));
  wu = (n,e,t)=>{let i=Su((t-n)/(e-n),0,1);return 4*i*(1-i)};
  rn = undefined;
  Z = undefined;
  Fn = undefined;
  rm = undefined;
  ci = (n,e,t)=>rn.set(0,n,e,t);
  tn = (n,e,t)=>rn.set(1,n,e,t);
  Wt = (n,e,t)=>{rn.set(2,n,e,t)};
  Os = n=>rn.set(7,n,0,0);
  Ei = (n,e,t,i=0,s=0,r=0)=>{rn.set(3,n,e,-t),rn.set(17,i,s,-r)};
  On = (n,e,t,i=0,s=0,r=0)=>{rn.set(4,n,-e,t),rn.set(18,i,-s,r)};
  pn = (...n)=>{Ei(...n),On(...n)};
  Ct = (n,e,t)=>{Fn.eL=Fn.eR=n,Fn.brow=e,Fn.jaw=t};
  ha = (n,e)=>{rn.cur[n]=rn.tgt[n]=e%_l};
  oE = n=>Z.pt<n&&Z.t>=n;
  vn = (n,e,t=1)=>{oE(n)&&rm(e,rn,t)};
  lE = [n=>{let e=Ht(n*3.6),t=cs(Hv(n*3.6));Z.y=.54+t*.075,Z.x=e*.09,ci(0,e*.16,e*.07),tn(-.05,-e*.12,-e*.1),Wt(-.06,e*.1,e*.16),Ei(-.35,0,.7+t*.12,-.7,0,1+e*.35),On(-.35,0,.7+t*.12,-.7,0,1-e*.35),Os(.2+t*.12),Z.sp=.2,Ct(1,.5,.35)},n=>{let e=Ht(n*1.7);Z.y=.59+e*.012,ci(0,0,0),tn(-.13-e*.045,Ht(n*.7)*.08,0),Wt(.06,Ht(n*.7)*.16,0),Ei(.1,.25,.98+e*.04,-.15,0,-1.62),On(.1,.25,.98+e*.04,-.15,0,-1.62),Os(.16+e*.04),Z.sp=.3,Ct(.86,-.75,0)},n=>{let e=Ht(n*1.5);(Z.sn-=Z.dt)<0&&(Z.sn=.7+bl()*1.5,Z.hy=[-.75,0,.7,.3,-.35][bl()*5|0],Z.hz=(bl()-.5)*.6),Z.y=.53+e*.014,ci(.08,0,0),tn(.16+e*.03,0,0),rn.set(2,-.14,Z.hy,Z.hz),Z.snap=30,Ei(-.35,0,.3,-.5,0,-1.25),On(-.35,0,.3,-.5,0,-1.25),Os(.06+e*.03),Z.wing=-.06,Z.sp=.13,Ct(1.06,-.35,0)},n=>{let e=Ht(n*1.55),t=Ht(n*1.55+.9);Z.y=.585+cs(e)*.012,Z.x=e*.11,ci(0,e*.2,e*.13),tn(-.06,-e*.12,-e*.21),Wt(-.04,-t*.24,e*.15+.05),Ei(.12,.25,.86,-.15,0,-1.5),On(-.35,0,1+t*.12,-.9,0,1.05+Ht(n*6.2)*.22),Os(.2+cs(t)*.1),Z.sp=.1,Ct(.8,.35,0)},n=>{let e=Ht(n*2.1),t=Ht(n*4.2);Z.y=.46+t*.014,Z.x=e*.13,ci(.16,e*.24,0),tn(.26+t*.03,-e*.1,-e*.08),Wt(-.36,-e*.18,0),Ei(-.8+e*.12,0,.62,-1.15,0,.15),On(-.8-e*.12,0,.62,-1.15,0,.15),Os(.26),Z.sp=.36,Ct(.9,-1,.25+sm(0,e)*.3)},n=>{let e=Ht(n*9),t=Ht(n*1.15),i=t>.35?1:t<-.35?-1:0;Z.y=.54+cs(e)*.008,ci(.06,0,0),tn(.2,i*.12,0),Wt(-.1+e*.012,i*.55,i*.08),Ei(-.95+e*.09,0,.18,-.55,0,-.98),On(-.95-e*.09,0,.18,-.55,0,-.98),Fn.px=i*.9,Os(.14),Z.sp=.13,Z.tail=e*.12,Ct(i?1.05:.78,i?.7:-.5,i?0:.35)}];
  im = n=>{let e=cs(Ht(n*11));pn(-1.15,0,.36+e*.26,-.35,0,-.55-e*.12)};
  Gv = [[[1.5,n=>{let e=Ht(n*15);On(0,0,2,-.2,0,.55+e*.45),Ei(-.2,0,.5,-.4,0,.3),Wt(0,0,-.16),Ct(1.05,.9,.8)}],[1.2,n=>{let e=wu(.22,.72,n);Z.y=n<.22?.42:n<.8?.6:.5,Z.air=e*.55,pn(e?-.3:.3,0,e?2.2:.6,0,0,e?.3:.4),e&&(Z.fly=!0,Z.lx=-.8,Z.rx=.4),Ct(1,1,e?1:.4),vn(.72,"paso",.5)}]],[[1.7,n=>{let e=cs(Ht(n*5))*.18;On(0,0,1.5,0,0,1.75+e),Ei(.1,.2,.7,-.1,0,-1.35),ci(0,-.3,0),Wt(.05,.75,0),Ct(.8,.9,0)}],[1.3,n=>{Wt(.16*Ht(n*8),0,0),Fn.brow=Ht(n*12)>0?1.3:-.4}]],[[1.5,n=>{ha(7,2.9*vs(0,.3,n)*(1-vs(1.05,1.4,n))),Wt(-.05,0,0),rn.tgt[7]=rn.cur[7],Ct(1.12,.6,0)}],[1.2,n=>{Wt(-.1,0,.5*Ht(n*2.6)),Fn.eL=n<.6?.08:1.1,Fn.eR=n>.6?.08:1.1}]],[[1.8,n=>{let e=vs(.75,1,n);n<.8?On(-1.3,0,.35,-1.5,0,-.35):On(-1.25,0,.55+e*.3,-.35,0,.1),Wt(n<.8?.08:-.16,.12,.2),Ct(n>.55&&n<1.1?.06:.85,.5,n>.7&&n<1.1?.7:0),vn(.8,"beso")}],[1.5,n=>{let e=Ht(n*4.2);ci(0,.75,0),Wt(-.05,-.55,.1+e*.06),Ct(.62,.8,0)}]],[[1.2,n=>{let e=n<.5?0:1,t=e?n-.5:n,i=vs(.1,.3,t);(e?Ei:On)(-2.1+i*1.7,.2,.55-i*.75,-.5,0,0),tn(.2,(e?1:-1)*(.5-i),0),Ct(.75,-1.3,.9),vn(.16,"zarpa",1),vn(.66,"zarpa",-1)}],[1.3,n=>{let e=Ht(n*26)*.05;Z.y=.42,Wt(-.25,e,e),tn(.36,0,0),Ct(.6,-1.3,1)}]],[[1.6,n=>{let e=Ht(n*24);pn(-1.35,0,.12,-.9,0,-.75),tn(.3+e*.05,0,0),Wt(-.1+e*.04,0,0),Z.y=.52+e*.012,Ct(.16,-.3,.7+e*.25)}],[1.5,n=>{On(-1.2,0,.1,-1.45,0,-.5),Ei(.1,0,.45),Wt(0,0,.14),Fn.px=0,Ct(n>.8&&n<1.15?.08:1.05,.6,0)}]]];
  cE = [[2.9,n=>{if(n<.28)Z.y=.36,tn(.35,0,0),pn(.9,0,.35,0,0,.1),Ct(.9,.2,0);else if(n<1)Z.air=wu(.28,1,n)*.82,Z.fly=!0,ha(0,-_l*vs(.32,.94,n)),tn(.35,0,0),pn(-1.3,0,.35,-1,0,0),Z.lx=Z.rx=-1.5,Ct(1.1,1,1);else{let e=Ht(n*13);Z.y=n<1.12?.36:.56+cs(e)*.04,tn(-.14,0,e*.06),Wt(-.16,0,-e*.12),pn(0,0,2.15+e*.12,0,0,.35),Z.sp=.3,Ct(1.1,1.2,1.1),n>1.5&&n<2&&(Fn.eR=.06)}vn(1,"cae",.75),vn(1.12,"grito"),vn(1.12,"burbujas")}],[3.5,n=>{if(n<.35)tn(-.2,0,0),pn(.2,0,1.1,0,0,.4),Z.y=.55;else if(n<1.45){let e=cs(Ht((n-.35)*5.7))*.3;pn(0,0,1.6,0,0,1.55+e),tn(-.2,0,0),Wt(.02,0,0),Z.sp=.34,Ct(.85,-.9,.5)}else if(n<2.75){let e=Ht(n*60)*.035;Z.y=.46,tn(.34,e,e),Wt(-.24,e,0),pn(-.85,0,.75,-.5,0,-1.35),Z.sp=.4,Ct(.6,-1.6,1.15)}else Ei(.1,.2,.75,-.1,0,-1.4),On(.1,.2,.75,-.1,0,-1.4),tn(-.18,0,0),Wt(Ht(n*9)*.1,0,0),Ct(.8,Ht(n*14)*1.2,.3);vn(1.5,"fuerza"),vn(1.55,"grito")}],[3.7,n=>{if(n<.45)Z.y=.36,tn(.4,0,0),Wt(-.2,0,0),pn(-.2,0,.2,-.4,0,-1.2),Ct(.5,-1,0);else if(n<2.5){let e=Ht((n-.45)*13);Z.air=(vs(.45,1,n)-vs(1.9,2.5,n))*.55+e*.045,Z.fly=!0,tn(-.12,0,0),Wt(-.05,0,.12*Ht(n*3)),pn(-.1,0,1.75+e*.42,0,0,.1+e*.3),Z.lx=.35,Z.rx=.15,Os(.75-e*.25),Z.wing=.75,Ct(1.2,-1,.9)}else n<3.1?(Z.y=.36,ci(.1,0,0),tn(.4,0,0),Wt(-.5,0,0),Ei(-.7,0,.1,-.3),On(.7,0,.9),Os(.5),Z.wing=.4,Z.sp=.3,Ct(1.15,-1,0)):Ct(1.1,-.6,0);vn(.5,"plumas"),vn(.62,"grito"),vn(1.4,"plumas"),vn(2.5,"paso",.7)}],[3.8,n=>{if(n<1.25)ha(1,_l*2*vs(.1,1.2,n)),rn.set(0,0,0,0),tn(-.12,0,0),Wt(-.05,0,.1),pn(0,0,2.3,0,0,-.75),Z.y=.62,Os(.95),Z.wing=.3,Z.sp=.06,Ct(.85,.6,.3);else if(n<2.5){let e=Ht(n*7);ci(0,.4,.12),tn(-.2,-.1,-.16),Wt(-.12,-.3,.16),Z.x=.1,Ei(.1,.25,.9,-.1,0,-1.55),On(-.1,0,2.45,0,0,-.6+e*.12),Ct(.72,.8,.5)}else{let e=n-2.5;e<.6?On(-1.3,0,.35,-1.5,0,-.35):On(-1.25,0,.85,-.3,0,.1),Wt(e<.6?.08:-.16,0,.16),Ct(e>.4&&e<.9?.06:.85,.7,e>.5&&e<.95?.7:0)}n>.15&&n<1.2&&kv(Z.pt*9)!==kv(n*9)&&rm("petalos",rn,3),vn(1.3,"paso",.6),vn(1.32,"grito"),vn(1.32,"petalos",16),vn(3.1,"beso")}],[3.5,n=>{if(n<.4)Z.y=.3,ci(.3,0,0),tn(.4,0,0),Wt(-.6,0,0),pn(.7,0,.5,-.6),Z.sp=.4,Ct(.6,-1.4,0);else if(n<.88)Z.air=wu(.4,.88,n)*.62,Z.fly=!0,ci(.5,0,0),tn(.1,0,0),Wt(-.5,0,0),pn(-2.3,0,.35,-.3),Z.lx=Z.rx=.7,Ct(.7,-1.4,1);else if(n<1.25)Z.y=.4,ci(.75,0,0),tn(.25,0,0),Wt(-.95,0,0),pn(-1,0,.55,.1),Z.sp=.5,Ct(.6,-1.6,.2);else if(n<2.6){let e=Ht(n*34)*.05,t=vs(1.25,1.5,n);Z.y=.5,ci(.1,0,0),tn(-.22+t*.42,e,0),Wt(-.42,e,e),pn(-.35,0,1.25,-1,0,.75),Z.sp=.44,Ct(.5,-1.8,1.3)}else{let e=vs(2.75,2.95,n);On(-2.1+e*1.7,.2,.55-e*.75,-.5),tn(.2,-.5+e,0),Ct(.8,-1.2,.6)}vn(.88,"cae",1),vn(1.35,"rugido"),vn(1.38,"grito"),vn(2.8,"zarpa",1)}],[4.4,n=>{let e=n>.5&&n<2.75,t=Ht(n*13);if(n<.5)Z.y=.6,tn(-.15,0,0),Wt(-.2,0,0),pn(-.6,0,1.3,-1.2,0,.8),Ct(1.25,1.4,1.2);else if(e){Z.fly=!0,Z.lie=1;let i=Ad(1,(n-.5)/.32);Z.y=.6-.22*i*i,Z.x=.42*i,ha(2,1.5*i*i),ci(0,0,rn.cur[2]),rn.tgt[2]=rn.cur[2],tn(0,0,.04),Wt(0,0,n<1.8?.18:.05),Ei(0,0,n<1.1?1.2:.75,0,0,.3),On(0,0,.35,0,0,.2),Z.lx=n<1.3&&n>.85?t*.3:-.15,Z.rx=.12,Ct(.05,.5,.75),n>1.75&&(Fn.eR=1,Fn.py=.4,Fn.px=n<2.1?-1:n<2.45?1:0,Fn.jaw=.1)}else if(n<3.25)Z.air=wu(2.75,3.25,n)*.75,Z.fly=n<3.2,ha(2,1.5*(1-vs(2.75,2.92,n))),rn.tgt[2]=rn.cur[2],ha(1,_l*vs(2.82,3.2,n)),pn(-.4,0,2.2,0,0,.2),Z.lx=-.7,Z.rx=.4,Ct(1.1,1,1);else{let i=Ht(n*11);Z.y=n<3.36?.4:.58,tn(-.14,0,i*.05),Wt(-.12,0,i*.1),pn(-.15,0,1.75+i*.06,0,0,.55),Z.sp=.3,Z.tail=i*.4,Ct(1.1,1.2,1.1)}vn(.82,"cae",.5),vn(3.25,"paso",.7),vn(3.3,"grito"),vn(3.3,"taran")}]];
  Rd = [.5,.36,.75,.62,.42,.46];
  uE = [n=>{ha(0,_l*2*n),pn(-1.3,0,.35,-1),Z.lx=Z.rx=-1.5},()=>{pn(-1.2,0,.3,-1.6),tn(.3,0,0),Z.lx=Z.rx=-1.3},n=>{let e=Ht(Z.t*30);pn(0,0,1.75+e*.3),Os(1.4),Z.wing=.8,Z.lx=.3,Z.rx=.1},n=>{ha(1,_l*2*n),pn(0,0,2.3,0,0,-.6),Os(1.1),Z.wing=.3},()=>{ci(.8,0,0),Wt(-.7,0,0),pn(-2.3,0,.3),Z.lx=Z.rx=.7},()=>{let n=Ht(Z.t*34);pn(n*.7,0,2.3),Z.lx=n*.8,Z.rx=-n*.8,Wt(-.4,0,0),Ct(1.3,1.4,1.4)}];
  hE = n=>{let e=Rd[rn.i],t=rn.i;if(n<e){let i=n/e;Z.fly=!0,Z.air=5.4*(t===2?(1-i)**1.6:1-i*i),Ct(1.05,-.8,1),uE[t](i)}else t===5?(Z.fly=!0,n<e+.34?(rn.sq=Ad(rn.sq,.36),rn.sqv=0):rn.sq<.7&&(rn.sqv=9),pn(0,0,1.5),Z.sp=.8,Ct(1.2,1,.2)):(Z.y=.32,ci(t===4?.7:.16,0,0),tn(.42,0,0),Wt(n>e+.2?-.62:.2,0,0),On(t===4?-1:-.35,0,.25,0,0,-.2),Ei(.75,0,1.05),Z.sp=.42,Ct(.7,-1.3,0));vn(e,"cae",[.8,1.4,.45,.7,1,.8][t])};
  fE = [.55,n=>{Z.y=.55,Z.air=wu(0,.26,n)*.12,pn(-.6,0,.95,-.9,0,.5),Wt(-.12,0,0),Ct(1.25,1.4,.7)}];
  dE = [[1.7,im],[1.4,n=>{Wt(.12+Ht(n*9)*.12,0,0),Fn.brow=.3}],[1.4,n=>{Wt(-.1,.35*Ht(n*5),.3)}],[1.7,im],[1.5,n=>{On(0,0,2.6,0,0,Ht(n*12)*.12),Z.y=.52+cs(Ht(n*12))*.04,Ct(.8,-.8,1.1)}],[1.7,im]];
  am = n=>({clip:null,t:0,pt:0,dt:0,wait:1+bl()*3,n:bl()*2|0,sn:0,hy:0,hz:0,gx:0,gy:0,air:0,y:.6,x:0,sp:.17,lx:0,rx:0,wing:0,tail:0,fly:!1,snap:0,lie:0,kind:"",i:n});
  Sl = n=>!!n.v.clip;
  lo = __dependencies.vendor.U;
  Lr = n=>new __dependencies.vendor.rt(n);
  ({sin:Pr,cos:oo,tan:pE,abs:SC,min:Cd,max:El,exp:wl,random:an} = Math);
  da = (n,e,t)=>El(e,Cd(t,n));
  Vv = ["#ff4b97",__dependencies.geometry.Fe,"#17a34f","#25b6f2","#ff7417",__dependencies.geometry.Xe,__dependencies.geometry.At];
  Tl = -.52;
  Tu = (n,e,t=1)=>{let i=__dependencies.geometry._t[e],s=n.u;s.pA.value.set(i.main),s.pB.value.set(i.soft),s.pC.value.set(i.deep),s.uLit.value=t};
}
