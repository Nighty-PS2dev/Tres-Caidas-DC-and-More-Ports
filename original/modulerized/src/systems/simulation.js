/**
 * Physics, collision detection, match rules and deterministic combat simulation.
 *
 * This module owns the simulation state. The legacy adapter calls
 * initializeSimulation() at the original initialization point; exported live
 * bindings keep existing consumers synchronized without a global state mirror.
 */
import { defineExports as ih } from "../core/defineExports.js";

export let Sd;
let uv;
let ki;
let Md;
let Xi;
export let ls;
export let oa;
export let ml;
export let du;
export let pu;
export let Us;
export let gl;
export let ca;
let Ds;
let CT;
let IT;
let rv;
let PT;
let to;
let LT;
let av;
let xd;
let ov;
let NT;
let hv;
export let st;
let eo;
let fv;
let fu;
let yd;
let dv;
export let Nt;
let Zp;
let lv;
let FT;
export let at;
export let Cr;
export let ir;
export let Ir;
export let Fs;
export let Zt;
export let Pe;
let OT;
let $p;
export let SK;
let skW;
let skN;
export let PAN;
let panW;

export function xl(...n){Object.assign(st,hv,...n)}

function DT(n){eo=n|0}

function Si(){eo|=0,eo=eo+1831565813|0;let n=Math.imul(eo^eo>>>15,1|eo);return n=n+Math.imul(n^n>>>7,61|n)^n,((n^n>>>14)>>>0)/4294967296}

function Rt(n,e,t,i,s,r,a){if(fu.n>=fv)return;let l=fu.q[fu.n++];l.t=n,l.a=e,l.b=t,l.x=i,l.y=s,l.z=r,l.v=a}

function no(n,e){let t=e/1.5,i=n/Md-t/2,s=-i-t,r=Math.round(i),a=Math.round(t),l=Math.round(s),o=Math.abs(r-i),c=Math.abs(a-t),u=Math.abs(l-s);return o>c&&o>u?r=-a-l:c>u&&(a=-r-l),r<-ki||r>ki||a<-ki||a>ki?-1:dv[r+ki+(a+ki)*yd]}

function Rr(n,e){let t=no(n,e);return t>=0&&Nt[t].state<=ls}

function Jp(n,e){let t=no(n,e);return t>=0&&Nt[t].state===Xi}

function UT(n,e,t){if(Rr(n,e))return!0;for(let i=0;i<6;i++){let s=i*Math.PI/3;if(Rr(n+Math.cos(s)*t,e+Math.sin(s)*t))return!0}return!1}

export function mu(n){SK=[],skW=4,skN=0,PAN=null,panW=3;let e=0;for(let t of Nt)t.state=n||!st.mask||st.mask(t)?Xi:pu,t.state||e++,t.t=0,t.y=0,t.vy=0,t.dmg=0,t.tilt=0;Pe.tilesLeft=e,Pe.floor=st.respawn?Math.round(e*.36):1}

function pv(n,e){let t=-1,i=1e9;for(let s of Nt)if(s.state===Xi){let r=Math.hypot(s.x-n,s.z-e);r<i&&(i=r,t=s.i)}return t}

function mv(n,e,t,i){n.x=n.px=e,n.z=n.pz=t,n.y=n.py=i,n.vx=n.vy=n.vz=0,n.yaw=Math.atan2(-e,-t),n.grounded=!1,n.coyote=n.jumpBuf=n.dashBuf=n.dashT=n.dashCd=n.dashHit=0,n.airDash=!1,n.slam=n.slamHang=n.knock=n.stun=n.flat=0,n.scale=n.mass=1,n.pan=0,n.pu=-1,n.puT=0,n.inv=n.safe=0,n.out=!1,n.outT=0,n.lastHit=-1,n.lastHitT=0,n.tomCd=0,n.ix=n.iz=0,n.jump=n.dash=!1,n.landT=9}

export function gu(){mu(),fu.n=0;let n=0,e=0;for(let t of at)t.on&&n++;for(let t of at){let i=n===2&&t.on?e++?0:Math.PI:OT[t.i],s=Math.cos(i)*5,r=Math.sin(i)*5;if(!Jp(s,r)){let a=Nt[pv(s,r)];s=a.x,r=a.z}mv(t,s,r,11+t.i*1.6),t.out=!t.on}for(let t of Cr)t.on=!1;for(let t of ir)t.on=!1;for(let t of Ir)t.on=!1;for(let t of Fs)t.on=!1;Zt.on=!1,Object.assign(Pe,{clock:st.mode==="tiempo"?st.goal*60:0,golden:!1,tie:!1,holder:-1,beltIn:.6,cy:0,fall:!1,gust:0,gustIn:5,wx:0,wz:0,rockIn:3}),Pe.t=0,Pe.ropes=st.ropes,Pe.ropeWarn=!1,Pe.collapseIn=2.2,Pe.itemIn=4,Pe.pinIn=11,Pe.alive=n,Pe.winner=-1,Pe.over=!1,Pe.active=!1,Pe.step=0}

export function jp(){for(let n of at)n.lives=st.mode==="vidas"?st.goal:-1,n.caidas=n.pts=n.tumbados=n.topes=n.planchas=n.jitomates=0}

function io(n,e,t,i,s,r){if(n.safe>0)return;let a=Math.sqrt(n.mass);i*=st.push,n.pan>0&&(i*=.4,s*=.6),n.vx=e*i/a,n.vz=t*i/a,n.vy=Math.max(n.vy,s/a),s>0&&(n.grounded=!1,n.y=Math.max(n.y,.02)),n.knock=.5,n.dashT=0,n.slam=0,n.slamHang=0,r>=0&&r!==n.i&&(n.lastHit=r,n.lastHitT=5)}

function _d(n,e){if(n<0)return;let t=Nt[n];t.state===Xi&&(t.dmg+=e,t.dmg>=2&&(Pe.tilesLeft>1?(t.state=ls,t.t=.55,Pe.tilesLeft--):t.dmg=1),Rt("crack",-1,-1,t.x,0,t.z,t.dmg))}

function zT(n){n.on=!1,Rt("boom",n.last,-1,n.x,n.y,n.z,1);for(let e of at){if(e.out)continue;let t=e.x-n.x,i=e.z-n.z,s=Math.hypot(t,i)||.01;s<3.6&&Math.abs(e.y-n.y)<3&&(io(e,t/s,i/s,17-s*2,8,n.last),e.stun=.35)}for(let e of Nt){if(e.state!==Xi)continue;let t=Math.hypot(e.x-n.x,e.z-n.z);t<1.9&&Pe.tilesLeft>4?(e.state=ls,e.t=.18+t*.12,Pe.tilesLeft--):t<2.9&&_d(e.i,1)}for(let e=0;e<2;e++){let t=la(3.4,n.x,n.z);t>=0&&Kp(Nt[t].x,Nt[t].z,6)}}

function la(n,e,t){let i=0;for(let s of Nt)s.state===Xi&&Math.hypot(s.x-e,s.z-t)>=n&&(lv[i++]=s.i);return i?lv[Si()*i|0]:-1}

function Kp(n,e,t,i){for(let s of Cr)if(!s.on)return s.on=!0,s.type=i??Si()*3|0,s.x=n,s.z=e,s.y=t,s.vy=0,s.t=0,s}

function gv(n,e){for(let t of ir)if(!t.on)return t.on=!0,t.x=t.px=n,t.z=t.pz=e,t.y=t.py=13,t.vx=t.vz=0,t.vy=0,t.fuse=6.2,t.last=-1,Rt("pinata",-1,-1,n,0,e,0),t}

function BT(n,e){if(n.px=n.x,n.py=n.y,n.pz=n.z,n.out)return GT(n,e);let t=n.pu===Ds.TAMAL,i=n.pu===Ds.CHILE;n.scale+=((t?1.6:1)-n.scale)*Math.min(1,e*9),n.mass=t?2.4:1,n.pu>=0&&(n.puT-=e,n.puT<=0&&(Rt("puEnd",n.i,-1,n.x,n.y,n.z,n.pu),n.pu=-1)),n.lastHitT>0&&(n.lastHitT-=e,n.lastHitT<=0&&(n.lastHit=-1)),n.dashCd-=e,n.coyote-=e,n.jumpBuf-=e,n.dashBuf-=e,n.knock-=e,n.stun-=e,n.flat-=e,n.landT+=e,n.inv-=e,n.safe-=e,n.jump&&(n.jumpBuf=.12,n.jump=!1),n.dash&&(n.dashBuf=.12,n.dash=!1);let s=n.stun<=0&&n.flat<=0&&Pe.active,r=s?n.ix:0,a=s?n.iz:0,l=Math.hypot(r,a);if(l>1&&(r/=l,a/=l),s&&n.dashBuf>0&&n.dashCd<=0&&n.dashT<=0&&!n.slam&&(n.grounded||!n.airDash)&&(n.dashBuf=0,l>.2?(n.dashX=r/Math.hypot(r,a),n.dashZ=a/Math.hypot(r,a)):(n.dashX=Math.sin(n.yaw),n.dashZ=Math.cos(n.yaw)),n.dashT=rv,n.dashCd=i?.34:PT,n.dashHit=0,n.airDash=!n.grounded,n.knock=0,n.topes++,n.grounded||(n.vy=Math.max(n.vy,2.6)),Rt("dash",n.i,-1,n.x,n.y,n.z,0)),n.dashT>0){n.dashT-=e;let u=IT*(i?1.12:1);if(n.vx=n.dashX*u,n.vz=n.dashZ*u,n.yaw=Math.atan2(n.dashX,n.dashZ),n.dashT<=0){let h=.42+st.ice*.35;n.vx*=h,n.vz*=h}}else if(n.slam)n.vx*=1-5*e,n.vz*=1-5*e;else if(n.knock>0||!s){let u=n.grounded?4.2*(1-st.ice*.75):.7;n.vx-=n.vx*u*e,n.vz-=n.vz*u*e,n.vx+=(r*16+Pe.wx*2.2)*e,n.vz+=(a*16+Pe.wz*2.2)*e}else{let u=CT*(i?1.36:t?.92:1)*(Pe.holder===n.i?.93:1)*(n.pan>0?1.25:1),h=(n.grounded?62*(1-st.ice):27)*e,f=r*u+Pe.wx-n.vx,p=a*u+Pe.wz-n.vz,g=Math.hypot(f,p);if(g>h?(n.vx+=f/g*h,n.vz+=p/g*h):(n.vx+=f,n.vz+=p),l>.15){let d=Math.atan2(r,a)-n.yaw;d=Math.atan2(Math.sin(d),Math.cos(d)),n.yaw+=d*Math.min(1,16*e)}}s&&n.jumpBuf>0&&n.dashT<=0&&(n.coyote>0?(n.vy=st.jump,n.grounded=!1,n.coyote=0,n.jumpBuf=0,Rt("jump",n.i,-1,n.x,n.y,n.z,0)):!n.slam&&!n.grounded&&n.y>.45&&(n.jumpBuf=0,n.slam=1,n.slamHang=.13,n.vy=0,n.planchas++,Rt("slamStart",n.i,-1,n.x,n.y,n.z,0))),n.slamHang>0?(n.slamHang-=e,n.vy=1.6,n.slamHang<=0&&(n.vy=-25)):n.vy-=st.g*e,n.x+=n.vx*e,n.z+=n.vz*e;let o=n.y;if(n.y+=n.vy*e,Pe.ropes&&n.y<1.35&&n.y>-.3)for(let u=0;u<3;u++){let h=ca[u],f=n.x*h.x+n.z*h.z,p=Us-.25-to*n.scale,g=Math.abs(-n.x*h.z+n.z*h.x),d=n.vx*h.x+n.vz*h.z;if(f>p&&f<Us+.7&&g<gl+.1&&d>0){let v=Math.max(d*1.12,7.5);if(n.vx-=(d+v)*h.x,n.vz-=(d+v)*h.z,n.x-=(f-p)*h.x,n.z-=(f-p)*h.z,n.dashT>0){let x=Math.hypot(n.vx,n.vz)||1;n.dashX=n.vx/x,n.dashZ=n.vz/x,n.dashT=rv}else n.knock=Math.max(n.knock,.28);Rt("rope",n.i,u,n.x,n.y+.8,n.z,d)}}if(n.y<=.001&&o>-.5&&n.vy<=0&&UT(n.x,n.z,.36*n.scale))n.grounded||(Rt("land",n.i,-1,n.x,0,n.z,-n.vy),n.landT=0,n.slam&&kT(n)),n.y=0,n.vy=0,n.grounded=!0,n.coyote=.1,n.airDash=!1,n.runT+=Math.hypot(n.vx,n.vz)*e;else if(n.grounded=!1,n.y<-.3&&n.y>-2.4)for(let u=0;u<6;u++){let h=u*Math.PI/3,f=no(n.x+Math.cos(h)*.4,n.z+Math.sin(h)*.4);f>=0&&Nt[f].state<=ls&&(n.vx-=Math.cos(h)*30*e,n.vz-=Math.sin(h)*30*e)}n.y<LT&&HT(n)}

function kT(n){n.slam=0,n.slamHang=0;let e=n.pu===Ds.TAMAL,t=e?3.7:2.7;if(Rt("slam",n.i,-1,n.x,0,n.z,t),_d(no(n.x,n.z),1),e)for(let i=0;i<6;i++){let s=i*Math.PI/3+Math.PI/6;_d(no(n.x+Math.cos(s)*1.7,n.z+Math.sin(s)*1.7),1)}for(let i of at){if(i===n||i.out||i.y>.9||i.y<-.4)continue;let s=i.x-n.x,r=i.z-n.z,a=Math.hypot(s,r)||.01;i.safe>0||(a<.95*n.scale?($p(n,i),i.flat=1,i.stun=1,i.vx=i.vz=0,i.lastHit=n.i,i.lastHitT=5,Rt("squash",n.i,i.i,i.x,.4,i.z,1)):a<t&&($p(n,i),io(i,s/a,r/a,12.5-a*1.6,5.5,n.i),Rt("hit",n.i,i.i,i.x,.7,i.z,.6)))}for(let i of ir)if(i.on){let s=i.x-n.x,r=i.z-n.z,a=Math.hypot(s,r)||.01;a<t&&(i.vx+=s/a*8,i.vz+=r/a*8,i.vy=6,i.last=n.i)}}

function Qp(){let n=-1,e=-1e9,t=0;for(let i of at)i.on&&(i.pts>e?(e=i.pts,n=i.i,t=1):i.pts===e&&t++);return t===1?n:-1}

function em(n){let e=-1,t=-1;for(let s=0;s<9;s++){let r=la(0,0,0);if(r<0)break;let a=Nt[r],l=9-a.ring;for(let o of at)o!==n&&!o.out&&(l=Math.min(l,Math.hypot(o.x-a.x,o.z-a.z)));l-=a.ring*.7,(e<0||l>t)&&(t=l,e=r)}if(e<0){for(let r of Nt)r.state!==pu&&(e<0||r.ring<Nt[e].ring)&&(e=r.i);let s=Nt[e];s.state=Xi,s.y=s.tilt=s.dmg=0}let i=Nt[e];mv(n,i.x,i.z,12),n.inv=n.safe=2.6,Rt("back",n.i,-1,i.x,0,i.z,0)}

function xv(){for(let n of Nt)n.state===ls&&(n.state=Xi,Pe.tilesLeft++)}

function bd(n){let e=at[n];xv(),Pe.over=!0,Pe.winner=n,e.out&&em(e),Rt("win",n,-1,e.x,e.y,e.z,0)}

function vv(){Pe.holder=-1,Zt.on=!1,Pe.beltIn=.5}

function HT(n){if(Pe.over&&n.i===Pe.winner)return em(n);if(n.out=!0,n.outT=0,n.tomCd=1.4,n.ax=0,n.az=0,n.pu=-1,Pe.over){Rt("out",n.i,-1,n.x,n.y,n.z,0);return}let e=n.lastHit;if(e>=0&&at[e].tumbados++,st.respawn){if((st.mode==="tiempo"||st.mode==="infinito")&&(e>=0?at[e].pts++:n.pts--),st.mode==="vidas"&&--n.lives===0&&Pe.alive--,Pe.holder===n.i&&(e>=0&&!at[e].out?(Pe.holder=e,Rt("belt",e,n.i,at[e].x,at[e].y,at[e].z,1)):vv()),Rt("out",n.i,e,n.x,n.y,n.z,2),st.mode==="vidas"&&Pe.alive===1){for(let t of at)if(t.on&&t.lives>0)return bd(t.i)}if(Pe.golden){let t=Qp();t>=0&&bd(t)}return}if(Pe.alive--,Rt("out",n.i,e,n.x,n.y,n.z,Pe.alive),Pe.alive===1){for(let t of at)t.out||(Pe.winner=t.i,t.caidas++);xv(),Pe.over=!0,Rt("win",Pe.winner,n.i,at[Pe.winner].x,at[Pe.winner].y,at[Pe.winner].z,0)}}

function GT(n,e){if(!n.on)return;if(n.outT+=e,n.tomCd-=e,st.respawn&&n.lives!==0){n.jump=n.dash=!1,n.outT>NT&&Pe.active&&!Pe.over&&em(n);return}if(!Pe.active||Pe.over||n.outT<.9){n.jump=n.dash=!1;return}let t=Math.max(1,Math.hypot(n.ix,n.iz));n.ax+=n.ix/t*10.5*e,n.az+=n.iz/t*10.5*e;let i=Math.hypot(n.ax,n.az);if(i>9&&(n.ax*=9/i,n.az*=9/i),(n.jump||n.dash)&&n.tomCd<=0){for(let s of Ir)if(!s.on){let r=Math.atan2(n.az,n.ax)||0;s.on=!0,s.by=n.i,s.t=0,s.tx=n.ax,s.tz=n.az;let a=i<1?n.i*2.1:r;s.sx=Math.cos(a)*15,s.sz=Math.sin(a)*15,s.x=s.sx,s.z=s.sz,s.y=-9,n.tomCd=2.1,n.jitomates++,Rt("throw",n.i,-1,s.sx,-9,s.sz,0);break}}n.jump=n.dash=!1}

function Yp(n,e){if(n.out||e.out||n.y<-1||e.y<-1)return;let t=e.x-n.x,i=e.z-n.z,s=Math.hypot(t,i)||.001,r=n.dashT>0||e.dashT>0?.22:0,a=to*(n.scale+e.scale)+r;if(s>a||Math.abs(n.y-e.y)>1.25*Math.max(n.scale,e.scale))return;let l=t/s,o=i/s,c=n.dashT>0&&e.inv<=0&&!(n.dashHit&1<<e.i)&&n.dashX*l+n.dashZ*o>.1,u=e.dashT>0&&n.inv<=0&&!(e.dashHit&1<<n.i)&&-(e.dashX*l+e.dashZ*o)>.1;if(c&&u&&n.pu!==Ds.SILLA&&e.pu!==Ds.SILLA&&n.mass===e.mass){io(n,-l,-o,10.5,4.5,e.i),io(e,l,o,10.5,4.5,n.i),Rt("clash",n.i,e.i,n.x+t/2,n.y+.9,n.z+i/2,1);return}let h=(n.pu===Ds.SILLA?9:0)+n.mass,f=(e.pu===Ds.SILLA?9:0)+e.mass;if(c&&(!u||h>f||h===f&&Si()<.5))cv(n,e,l,o);else if(u)cv(e,n,-l,-o);else{let p=to*(n.scale+e.scale)-s;if(p<=0)return;let g=n.mass+e.mass,d=e.mass/g,v=n.mass/g;n.x-=l*p*d,n.z-=o*p*d,e.x+=l*p*v,e.z+=o*p*v;let x=(n.vx-e.vx)*l+(n.vz-e.vz)*o;if(x>0){let M=x*1.1;n.vx-=l*M*d,n.vz-=o*M*d,e.vx+=l*M*v,e.vz+=o*M*v}}}

function cv(n,e,t,i){n.dashHit|=1<<e.i,$p(n,e);let s=n.pu===Ds.SILLA,r=9*(s?1.7:1)*(n.pu===Ds.TAMAL?1.4:1)*(n.pu===Ds.CHILE?1.1:1),a=t*.45+n.dashX*.55,l=i*.45+n.dashZ*.55,o=Math.hypot(a,l)||1;io(e,a/o,l/o,r,s?7:4.9,n.i),e.stun=s?.6:.22,e.inv=.75,e.yaw=Math.atan2(-a,-l),n.dashT=0,n.vx=-t*1.5,n.vz=-i*1.5,n.dashCd=Math.min(n.dashCd,.4),Rt(s?"chair":"hit",n.i,e.i,n.x+t*.6,n.y+.9,n.z+i*.6,s?1.7:1),s&&(n.pu=-1,n.puT=0)}

function vd(n,e,t=Pe.floor){n.state===Xi&&Pe.tilesLeft>t&&(n.state=ls,n.t=e,Pe.tilesLeft--)}

function yv(){let n=0;for(let s of Nt)s.state===Xi&&s.ring>n&&(n=s.ring);let e=Pe.step++;if(st.respawn&&Pe.tilesLeft<=Pe.floor+2){Pe.collapseIn=3;return}if(Pe.tilesLeft<=7){let s=la(0,0,0);s>=0&&vd(Nt[s],1.7,0),Rt("rumble",-1,-1,0,0,0,0),Pe.collapseIn=Pe.tilesLeft===1?7:2.6;return}let t=e===0?0:Si()*3|0,i=Si()*6|0;if(t===1){let s=i*Math.PI/3;for(let r of Nt){if(r.ring<Math.max(2,n-2))continue;let a=Math.atan2(r.z,r.x)-s;a=Math.abs(Math.atan2(Math.sin(a),Math.cos(a))),a<.95&&vd(r,1.6+a*.5)}}else if(t===2){let s=Math.min(10,Pe.tilesLeft>>2);for(let r=0;r<s;r++){let a=la(1,0,0);a>=0&&vd(Nt[a],1.6+r*.06)}}else for(let s of Nt)if(s.ring===n&&n>0){let r=Math.atan2(s.z,s.x)-i;r=(r+12.566)%6.2832,vd(s,1.6+r*.22)}Rt("rumble",-1,-1,0,0,0,n),Pe.collapseIn=Math.max(3.1,5.4-e*.35)}

function _v(n,e){n.state=du,n.y=-7-e,n.vy=0,n.dmg=0,n.tilt=0,n.t=0,Pe.tilesLeft++}

function VT(n){let e=Pe;if(e.cy+=n,!e.fall){!e.ropeWarn&&e.cy>xd-2&&(e.ropeWarn=!0,Rt("ropeWarn",-1,-1,0,0,0,0)),e.cy>xd&&(e.fall=!0,e.ropes=!1,e.collapseIn=1.4,e.step=0,Rt("ropesOff",-1,-1,0,0,0,0));return}if(e.collapseIn-=n,e.collapseIn<=0&&e.cy<xd+ov-4&&yv(),e.cy>xd+ov){for(let t of Nt)t.state===ls?(t.state=Xi,e.tilesLeft++):(t.state===oa||t.state===ml)&&_v(t,t.ring*.9),t.dmg=0;e.fall=e.ropeWarn=!1,e.ropes=st.ropes,e.cy=0,Rt("restore",-1,-1,0,0,0,0)}}

function WT(n){let e=Pe;if(st.wind){if(e.gustIn-=n,e.gustIn<=0)if(e.gust===0){let s=Si()*4|0;e.gx=[1,-1,0,0][s],e.gz=[0,0,1,-1][s],e.gust=1,e.gustIn=1.15,Rt("gust",-1,-1,e.gx,0,e.gz,0)}else e.gust===1?(e.gust=2,e.gustIn=2.4,Rt("gust",-1,-1,e.gx,0,e.gz,1)):(e.gust=0,e.gustIn=5+Si()*3);let t=Math.min(1,n*5),i=e.gust===2?st.wind:0;e.wx+=(e.gx*i-e.wx)*t,e.wz+=(e.gz*i-e.wz)*t}if(st.rocks&&(e.rockIn-=n,e.rockIn<=0)){e.rockIn=1.7+Si()*1.5;let t,i,s=at[Si()*3|0],r=la(0,0,0);if(!s.out&&Si()<.55?(t=s.x+s.vx*.5,i=s.z+s.vz*.5):r>=0&&(t=Nt[r].x,i=Nt[r].z),t!==void 0&&Rr(t,i)){for(let a of Fs)if(!a.on){a.on=!0,a.t=0,a.x=t,a.z=i,a.y=30,Rt("rockIn",-1,-1,t,0,i,0);break}}}if(st.mode==="cinturon"&&e.holder<0){if(Zt.on){Zt.vy-=16*n,Zt.y+=Zt.vy*n,Zt.y<.8&&Zt.y>-.6&&Rr(Zt.x,Zt.z)&&(Zt.y=.8,Zt.vy=0),Zt.y<-9&&vv();for(let t of at)!t.out&&Zt.on&&Math.hypot(t.x-Zt.x,t.z-Zt.z)<.75+to*t.scale&&Math.abs(t.y+.6-Zt.y)<1.5&&(Zt.on=!1,e.holder=t.i,Rt("belt",t.i,-1,t.x,t.y,t.z,0))}else if(e.beltIn-=n,e.beltIn<=0){let t=e.t<2?pv(0,0):la(0,0,0);t>=0&&(Zt.on=!0,Zt.x=Nt[t].x,Zt.z=Nt[t].z,Zt.y=9,Zt.vy=0)}}}

function skNext(from,goal){
if(from<0||goal<0)return -1;if(from===goal)return goal;
let q=[goal],seen=new Set(q);
for(let i=0;i<q.length;i++){let t=Nt[q[i]];for(let m=0;m<6;m++){let j=no(t.x+Math.cos(m*1.0472)*Md,t.z+Math.sin(m*1.0472)*Md);if(j<0||seen.has(j)||Nt[j].state>ls)continue;if(j===from)return q[i];seen.add(j),q.push(j)}}
return -1}

function skStep(n){
if(!st.skel)return;SK||(SK=[],skW=4,skN=0);
let live=Pe.active&&!Pe.over,up=at.filter(p=>!p.out);
let floor=0;for(let t of Nt)t.state===Xi&&floor++;
if(live&&floor>=45&&up.length&&(skW-=n)<=0){
 skW=6+Si()*4;
 if(SK.length<2){
  let c=Nt.filter(t=>t.state===Xi&&t.ring<5&&Rr(t.x,t.z+.6)&&up.every(p=>Math.hypot(p.x-t.x,p.z-t.z)>2.8)&&SK.every(k=>Math.hypot(k.tx-t.x,k.tz-t.z)>3));
  if(c.length){let t=c[Si()*c.length|0];SK.push({id:++skN,tx:t.x,tz:t.z,x:t.x,z:t.z+.6,yaw:0,ph:"tumba",t:0,cd:0,life:0,vy:0,y:0,walk:0,stk:0,who:Si()<.5?up[Si()*up.length|0].i:-1});Rt("skUp",-1,-1,t.x,0,t.z,skN)}
 }
}
for(let o of up)o.pan>0&&(o.pan-=n);
if(live&&!PAN&&(panW-=n)<=0){let c=Nt.filter(t=>t.state===Xi&&t.ring<4);if(c.length){let t=c[Si()*c.length|0];PAN={x:t.x,z:t.z,y:8,t:0};Rt("cat",-1,-1,t.x,0,t.z,0)}panW=6+Si()*3}
if(PAN){PAN.t+=n,PAN.y=Math.max(.5,PAN.y-6*n);for(let o of up)if(Math.hypot(o.x-PAN.x,o.z-PAN.z)<.6+to*o.scale&&Math.abs(o.y+.6-PAN.y)<1.4){o.pan=8,Rt("pan",o.i,-1,o.x,1.2,o.z,0),PAN=null;break}if(PAN&&(!Rr(PAN.x,PAN.z)||PAN.t>18))PAN=null}
for(let k of SK){
 k.t+=n;k.cd-=n;k.pow-=n;k.dodge-=n;
 if(k.ph!=="caer"&&k.ph!=="roto"&&(!Rr(k.x,k.z)||!Rr(k.tx,k.tz)&&(k.ph==="tumba"||k.ph==="salir")))k.ph="caer",k.t=0;
 if(k.ph==="caer"){k.vy-=20*n,k.y+=k.vy*n;k.t>.35&&(k.ph="roto",k.t=0,Rt("skDie",-1,-1,k.x,k.y+.9,k.z,0));continue}
 if((!live||floor<38)&&k.ph!=="roto")k.ph="roto",k.t=0,Rt("skDie",-1,-1,k.x,.9,k.z,0);
 if(k.ph==="tumba"){k.t>1.3&&(k.ph="salir",k.t=0,Rt("skOut",-1,-1,k.x,0,k.z,0));continue}
 if(k.ph==="salir"){k.t>1.7&&(k.ph="caza",k.t=0);continue}
 if(k.ph!=="caza"&&k.ph!=="golpe")continue;
 k.life+=n;
 let dasher=up.find(o=>o.dashT>0&&Math.abs(o.y)<1.6&&Math.hypot(o.x-k.x,o.z-k.z)<.65+to*o.scale);
 if(dasher&&!(k.dodge>0)){k.ph="roto",k.t=0,Rt("skDie",dasher.i,-1,k.x,.9,k.z,0);continue}
 if(k.ph==="golpe"){let o=at[k.hit];
  if(k.t<.18&&!o.out)k.yaw=Math.atan2(o.x-k.x,o.z-k.z);
  if(!k.done&&k.t>=.22){k.done=1;let dx=o.x-k.x,dz=o.z-k.z,d=Math.hypot(dx,dz)||.01;
   !o.out&&d<1+to*o.scale&&o.y<1.2&&o.y>-.3&&o.safe<=0&&(io(o,dx/d,dz/d,k.pow>0?12:8.5,3.2,-1),Rt("skPush",-1,o.i,o.x,.9,o.z,0))}
  if(k.t>.55)k.ph="caza",k.t=0,k.cd=.9,k.chk=0,k.ox=k.x,k.oz=k.z;
  continue}
 if(k.life>14){k.ph="roto",k.t=0,Rt("skDie",-1,-1,k.x,.9,k.z,0);continue}
 for(let o of up){let key=o.i+":"+o.topes;if(o.dashT>0&&k.seen!==key&&Math.hypot(o.x-k.x,o.z-k.z)<2.8){k.seen=key;if(Si()<.55){let m=Si()<.5?1:-1;k.ex=-o.dashZ*m,k.ez=o.dashX*m,Rr(k.x+k.ex*1.4,k.z+k.ez*1.4)||(k.ex=-k.ex,k.ez=-k.ez),k.dodge=.3}}}
 if(k.dodge>0){let x=k.x+k.ex*6*n,z=k.z+k.ez*6*n;Rr(x,z)&&(k.x=x,k.z=z);continue}
 let p=k.who>=0&&!at[k.who].out?at[k.who]:null,best=1e9;
 if(!p)for(let o of up){let d=Math.hypot(o.x-k.x,o.z-k.z);d<best&&(best=d,p=o)}
 if(!p)continue;
 let d=Math.hypot(p.x-k.x,p.z-k.z);
 if(k.cd<=0&&d<.7+to*p.scale&&p.y<1.2&&p.y>-.3&&p.safe<=0){k.ph="golpe",k.t=0,k.done=0,k.hit=p.i,Rt("skWind",-1,-1,k.x,1,k.z,0);continue}
 let it=null,md=5;for(let c of [PAN&&PAN.t>5?PAN:null,...Cr.filter(c=>c.on)])if(c&&c.y<1.5&&Rr(c.x,c.z)){let m=Math.hypot(c.x-k.x,c.z-k.z);m<md&&(md=m,it=c)}
 if(it&&md<.7){k.pow=8,it===PAN?PAN=null:it.on=!1,Rt("skPow",-1,-1,k.x,1.4,k.z,0);continue}
 let gx=it?it.x:p.x,gz=it?it.z:p.z,from=no(k.x,k.z),goal=Rr(gx,gz)?no(gx,gz):pv(gx,gz),nx=skNext(from,goal);
 if(nx>=0&&(it||d>.9)){
  let tx=Nt[nx].x,tz=Nt[nx].z;from===goal&&Rr(gx,gz)&&(tx=gx,tz=gz);
  let spd=(k.cd>0?2.6:3.5)*(k.pow>0?1.4:1),go=(x,z)=>{let m=Math.hypot(x-k.x,z-k.z),v=Math.min(spd*n,m),a=Math.atan2(x-k.x,z-k.z),px=k.x+Math.sin(a)*v,pz=k.z+Math.cos(a)*v;if(m<.02||!Rr(px,pz))return!1;let da=Math.atan2(Math.sin(a-k.yaw),Math.cos(a-k.yaw));return k.yaw+=da*Math.min(1,12*n),k.x=px,k.z=pz,k.walk+=v,!0};
  go(tx,tz)||go(Nt[from].x,Nt[from].z)
 }
 k.chk=(k.chk||0)+n;
 if(k.chk>1.8){Math.hypot(k.x-k.ox,k.z-k.oz)<.35&&d>1.6&&p.y<.5&&Rr(p.x,p.z)&&++k.stk>1&&(k.ph="roto",k.t=0,skW=Math.min(skW,1.5),Rt("skDie",-1,-1,k.x,.9,k.z,0));k.chk=0,k.ox=k.x,k.oz=k.z}
 for(let o of SK)if(o!==k&&o.ph==="caza"){let ex=k.x-o.x,ez=k.z-o.z,m=Math.hypot(ex,ez);m<.8&&m>.01&&Rr(k.x+ex*n,k.z+ez*n)&&(k.x+=ex/m*n,k.z+=ez/m*n)}
}
SK=SK.filter(k=>!(k.ph==="bajar"&&k.t>1.1||k.ph==="roto"&&k.t>1.5||k.ph==="caer"&&k.y<-14));
}

export function tm(n=uv){let e=Pe;e.active&&(e.t+=n);let t=Si()*3|0;for(let i=0;i<3;i++)BT(at[(i+t)%3],n);Yp(at[0],at[1]),Yp(at[1],at[2]),Yp(at[0],at[2]);for(let i=0;i<Zp;i++){let s=Nt[i];s.state===ls?(s.t-=n,s.t<=0&&(s.state=oa,s.vy=-1,s.tx=Si()*2-1,s.tz=Si()*2-1,s.tilt=0,Rt("tile",-1,-1,s.x,0,s.z,0))):s.state===oa?(s.vy-=20*n,s.y+=s.vy*n,s.tilt+=n*1.6,s.y<-26&&(s.state=ml,s.t=0)):s.state===du?(s.y+=17*n,s.y>=0&&(s.y=0,s.state=Xi)):s.state===ml&&st.respawn&&!e.fall&&(s.t+=n)>3.2&&_v(s,0)}for(let i of Cr)if(i.on){i.t+=n;let s=Rr(i.x,i.z);if(i.vy-=14*n,i.vy<-7&&(i.vy=-7),i.y+=i.vy*n,s&&i.y<.75&&(i.y=.75,i.vy=0),i.y<-12||i.t>13){i.on=!1;continue}for(let r of at)if(!r.out&&Math.hypot(r.x-i.x,r.z-i.z)<.6+to*r.scale&&Math.abs(r.y+.6-i.y)<1.4){i.on=!1,r.pu=i.type,r.puT=[6.5,7.5,14][i.type],r.dashCd=0,Rt("pickup",r.i,i.type,r.x,r.y+1,r.z,0);break}}for(let i of ir)if(i.on){if(i.px=i.x,i.py=i.y,i.pz=i.z,i.vy-=20*n,i.x+=i.vx*n,i.y+=i.vy*n,i.z+=i.vz*n,i.y<.72&&i.y>-.2&&Rr(i.x,i.z)&&(i.y=.72,i.vy<-3?(Rt("bounce",-1,-1,i.x,0,i.z,-i.vy),i.vy*=-.5):i.vy=0,i.vx-=i.vx*1.5*n,i.vz-=i.vz*1.5*n),e.ropes&&i.y<1.6)for(let r=0;r<3;r++){let a=ca[r],l=i.x*a.x+i.z*a.z,o=i.vx*a.x+i.vz*a.z;l>Us-.9&&l<Us+.6&&o>0&&(i.vx-=2*o*a.x,i.vz-=2*o*a.z,Rt("rope",-1,r,i.x,i.y,i.z,o))}i.fuse-=n;for(let r of at)if(!r.out){let a=i.x-r.x,l=i.z-r.z,o=Math.hypot(a,l)||.01;if(o<.75+to*r.scale&&Math.abs(r.y+.7-i.y)<1.5){let c=a/o,u=l/o;if(r.dashT>0)i.vx=(c*.3+r.dashX*.7)*17,i.vz=(u*.3+r.dashZ*.7)*17,i.vy=4.5,i.last=r.i,r.dashT=0,r.vx*=.1,r.vz*=.1,Rt("kick",r.i,-1,i.x,i.y,i.z,0);else{let h=.75+to*r.scale-o;i.x+=c*h,i.z+=u*h;let f=Math.max(0,r.vx*c+r.vz*u);i.vx=c*Math.max(3,f*1.25),i.vz=u*Math.max(3,f*1.25),i.last=r.i}}}i.y<-11?i.on=!1:i.fuse<=0&&zT(i)}for(let i of Fs)if(i.on&&(i.t+=n/1.3,i.y=30*(1-i.t*i.t),i.t>=1)){if(i.on=!1,!Rr(i.x,i.z))continue;Rt("rock",-1,-1,i.x,0,i.z,0),_d(no(i.x,i.z),1);for(let s of at)if(!s.out&&s.y<1.8&&s.y>-.5){let r=s.x-i.x,a=s.z-i.z,l=Math.hypot(r,a)||.01;l<1.9&&(io(s,r/l,a/l,9.5,5,-1),Rt("hit",-1,s.i,s.x,.8,s.z,.5))}}for(let i of Ir)if(i.on){i.t+=n/.72;let s=Math.min(1,i.t);if(i.x=i.sx+(i.tx-i.sx)*s,i.z=i.sz+(i.tz-i.sz)*s,i.y=-9*(1-s)+.3*s+Math.sin(s*Math.PI)*9,s>=1){i.on=!1,Rt("splat",i.by,-1,i.tx,0,i.tz,Rr(i.tx,i.tz)?1:0);for(let r of at)if(!r.out){let a=r.x-i.tx,l=r.z-i.tz,o=Math.hypot(a,l)||.01;o<1.75&&r.y<2&&r.y>-.5&&(io(r,a/o,l/o,8.2,4,i.by),Rt("hit",i.by,r.i,r.x,.8,r.z,.4))}}}skStep(n);if(!(!e.active||e.over)&&(WT(n),!e.over)){if(st.mode==="tiempo"&&!e.golden){if(e.clock-=n,e.clock<=0){e.clock=0;let i=Qp();if(i>=0)return bd(i);e.golden=!0,Rt("golden",-1,-1,0,0,0,0)}}else if(st.mode==="infinito")e.clock+=n;else if(st.mode==="cinturon"&&e.holder>=0){let i=at[e.holder];if(i.pts+=n,i.pts>=st.goal)return i.pts=st.goal,bd(i.i)}if(st.respawn?VT(n):e.fall?(e.collapseIn-=n,e.collapseIn<=0&&e.tilesLeft>0&&yv()):(!e.ropeWarn&&e.t>av-2&&(e.ropeWarn=!0,Rt("ropeWarn",-1,-1,0,0,0,0)),e.t>av&&(e.fall=!0,e.ropes=!1,Rt("ropesOff",-1,-1,0,0,0,0))),e.itemIn-=n,e.itemIn<=0){let i=la(0,0,0);i>=0&&Kp(Nt[i].x,Nt[i].z,12),e.itemIn=5.5+Si()*3}if(e.pinIn-=n,e.pinIn<=0){let i=la(0,0,0);if(i>=0){let s=Jp(Nt[i].x*.7,Nt[i].z*.7)?.7:1;gv(Nt[i].x*s,Nt[i].z*s)}e.pinIn=13+Si()*5}}}

export function initializeSimulation() {
  Sd = {};
  ih(Sd,{APOTHEM:()=>Us,DT:()=>uv,FALL:()=>oa,GONE:()=>ml,HALF_SIDE:()=>gl,OFF:()=>pu,PU:()=>Ds,RINGS:()=>ki,RISE:()=>du,ROPE_N:()=>ca,S3:()=>Md,SOLID:()=>Xi,WARN:()=>ls,belt:()=>Zt,cfg:()=>st,configure:()=>xl,events:()=>fu,items:()=>Cr,leader:()=>Qp,pinatas:()=>ir,players:()=>at,resetMatch:()=>jp,resetRound:()=>gu,resetTiles:()=>mu,rnd:()=>Si,rocks:()=>Fs,safeAt:()=>Jp,setSeed:()=>DT,solidAt:()=>Rr,spawnItem:()=>Kp,spawnPinata:()=>gv,step:()=>tm,tileAt:()=>no,tiles:()=>Nt,tomatoes:()=>Ir,world:()=>Pe});
  uv = .008333333333333333;
  ki = 5;
  Md = Math.sqrt(3);
  Xi = 0;
  ls = 1;
  oa = 2;
  ml = 3;
  du = 4;
  pu = 5;
  Us = 8.35;
  gl = Us/Md;
  ca = [0,1,2].map(n=>{let e=-Math.PI/2+n*2*Math.PI/3;return{x:Math.cos(e),z:Math.sin(e)}});
  Ds = {CHILE:0,TAMAL:1,SILLA:2};
  CT = 6.7;
  IT = 17;
  rv = .2;
  PT = .72;
  to = .55;
  LT = -9;
  av = 13;
  xd = 20;
  ov = 21;
  NT = 1.9;
  hv = {mode:"rondas",goal:3,respawn:!1,ropes:!0,g:25,jump:9.2,push:1,ice:0,wind:0,rocks:0,skel:0,mask:null};
  st = {...hv};
  eo = Date.now()&2147483647||1;
  fv = 128;
  fu = {n:0,q:Array.from({length:fv},()=>({t:"",a:-1,b:-1,x:0,y:0,z:0,v:0}))};
  yd = ki*2+1;
  dv = new Int16Array(yd*yd).fill(-1);
  Nt = [];
  for(let n=-ki;n<=ki;n++)for(let e=-ki;e<=ki;e++){let t=Math.max(Math.abs(e),Math.abs(n),Math.abs(e+n));t>ki||(dv[e+ki+(n+ki)*yd]=Nt.length,Nt.push({i:Nt.length,q:e,r:n,ring:t,x:Md*(e+n/2),z:1.5*n,state:Xi,t:0,y:0,vy:0,dmg:0,tilt:0,tx:0,tz:0}))}
  Zp = Nt.length;
  lv = new Int16Array(Zp);
  FT = n=>({i:n,on:!0,x:0,y:0,z:0,px:0,py:0,pz:0,vx:0,vy:0,vz:0,yaw:0,grounded:!1,coyote:0,jumpBuf:0,dashBuf:0,dashT:0,dashX:0,dashZ:0,dashCd:0,dashHit:0,airDash:!1,slam:0,slamHang:0,knock:0,stun:0,flat:0,scale:1,mass:1,pu:-1,puT:0,inv:0,out:!1,outT:0,lastHit:-1,lastHitT:0,ax:0,az:0,tomCd:0,ix:0,iz:0,jump:!1,dash:!1,caidas:0,pts:0,lives:-1,safe:0,tumbados:0,topes:0,planchas:0,jitomates:0,runT:0,landT:9});
  at = [0,1,2].map(FT);
  Cr = Array.from({length:4},()=>({on:!1,type:0,x:0,y:0,z:0,vy:0,t:0}));
  ir = Array.from({length:2},()=>({on:!1,x:0,y:0,z:0,px:0,py:0,pz:0,vx:0,vy:0,vz:0,fuse:0,last:-1}));
  Ir = Array.from({length:6},()=>({on:!1,x:0,y:0,z:0,sx:0,sz:0,tx:0,tz:0,t:0,by:0}));
  Fs = Array.from({length:4},()=>({on:!1,x:0,y:0,z:0,t:0}));
  Zt = {on:!1,x:0,y:0,z:0,vy:0};
  Pe = {clock:0,golden:!1,tie:!1,holder:-1,beltIn:0,cy:0,fall:!1,floor:1,gust:0,gustIn:0,gx:0,gz:0,wx:0,wz:0,rockIn:0,t:0,ropes:!0,ropeWarn:!1,collapseIn:0,itemIn:0,pinIn:0,alive:3,winner:-1,over:!1,active:!1,step:0,tilesLeft:Zp};
  OT = [Math.PI*.83,-Math.PI/2,Math.PI*.17];
  $p = (n,e)=>{Pe.holder===e.i&&!Pe.over&&(Pe.holder=n.i,Rt("belt",n.i,e.i,n.x,n.y,n.z,1))};
  SK = undefined;
  skW = undefined;
  skN = undefined;
  PAN = null;
  panW = 3;
}
