/**
 * Web Audio effects, ambience and procedural music.
 * The initializer runs at the legacy initialization point; consumers use
 * live bindings for the small public API instead of a global audio singleton.
 */

let Dt;
let Ma;
let Ji;
let zl;
let Gd;
let Vd;
let Fl;
let Wd;
let wm;
let Uu;
let Ol;
let cy;
let uy;
let $E;
let hy;
export let fy;
let ba;
let ZE;
export let xy;
let Zi;
let JE;
let jE;
let KE;

export function hi(){if(Dt){Dt.state==="suspended"&&Dt.resume();return}let n=window.AudioContext||window.webkitAudioContext;if(!n)return;Dt=new n;let e=Dt.createDynamicsCompressor();e.threshold.value=-14,e.ratio.value=5,e.connect(Dt.destination),Ma=Dt.createGain(),Ma.gain.value=Wd?0:.85,Ma.connect(e),Ji=Dt.createGain(),Ji.gain.value=.34,Ji.connect(Ma),zl=Dt.createGain(),zl.gain.value=.8,zl.connect(Ma),Gd=Dt.createBuffer(1,Dt.sampleRate*2,Dt.sampleRate);let t=Gd.getChannelData(0);for(let s=0;s<t.length;s++)t[s]=Math.random()*2-1;let i=Dt.createBufferSource();i.buffer=Gd,i.loop=!0,Fl=Dt.createBiquadFilter(),Fl.type="bandpass",Fl.frequency.value=520,Fl.Q.value=.7,Vd=Dt.createGain(),Vd.gain.value=.03,i.connect(Fl).connect(Vd).connect(Ma),i.start()}

export function dy(n){Wd=n,Ma&&Ma.gain.setTargetAtTime(n?0:.85,Dt.currentTime,.03)}

export function py(n){$E=n,Dt&&(Vd.gain.setTargetAtTime(.025+n*.2,Dt.currentTime,.12),Fl.frequency.setTargetAtTime(480+n*520,Dt.currentTime,.15))}

export function my(n){Dt&&(n?Dt.suspend():Dt.resume())}

function gy(n,e,t,i,s){n.gain.setValueAtTime(1e-4,e),n.gain.linearRampToValueAtTime(s,e+t),n.gain.exponentialRampToValueAtTime(1e-4,e+t+i)}

function Qt(n,e,t,i,s,r=Dt.currentTime,a=zl,l=.004){let o=Dt.createOscillator(),c=Dt.createGain();o.type=n,o.frequency.setValueAtTime(e,r),t!==e&&o.frequency.exponentialRampToValueAtTime(Math.max(20,t),r+i),gy(c,r,l,i,s),o.connect(c).connect(a),o.start(r),o.stop(r+i+.05)}

function Yn(n,e,t,i,s,r,a=Dt.currentTime,l=zl,o=.003){let c=Dt.createBufferSource(),u=Dt.createBiquadFilter(),h=Dt.createGain();c.buffer=Gd,u.type=n,u.Q.value=i,u.frequency.setValueAtTime(e,a),u.frequency.exponentialRampToValueAtTime(t,a+s),gy(h,a,o,s,r),c.connect(u).connect(h).connect(l),c.start(a,Math.random()),c.stop(a+s+.05)}

function QE(){if(!(!wm||!Dt||Dt.state!=="running"))for(Ol<Dt.currentTime&&(Ol=Dt.currentTime+.05);Ol<Dt.currentTime+.22;){let n=60/uy/2,e=(Uu>>3)%8,t=Uu&7,i=(Uu>>6)%3,s=Ol;t%2===0&&(t%4===0?Yn("bandpass",3800,5600,3,n*.85,.32,s,Ji,.03):(Yn("bandpass",5200,5200,3,.05,.26,s,Ji),Yn("bandpass",5200,5200,3,.05,.22,s+n*.5,Ji))),t%4===0&&Qt("sine",135,46,.16,.85,s,Ji);let r=jE[e];if(t===0?Qt("triangle",Zi(r),Zi(r),n*1.7,.75,s,Ji):t===4?Qt("triangle",Zi(r+7),Zi(r+7),n*.9,.65,s,Ji):t===6&&Qt("triangle",Zi(r+12),Zi(r+12),n*.9,.55,s,Ji),t%4===2)for(let a of JE[e])Qt("square",Zi(a),Zi(a),.13,.085,s,Ji,.01),Qt("square",Zi(a)*1.006,Zi(a)*1.006,.13,.06,s,Ji,.01);if(i!==0){let a=KE[e][t];if(a){let l=i===2?12:0;Qt("sawtooth",Zi(a+l),Zi(a+l),n*1.2,.12,s,Ji,.012),Qt("sawtooth",Zi(a+l)*1.007,Zi(a+l)*1.007,n*1.2,.1,s,Ji,.012)}}Ol+=n*(t%2?.94:1.06),Uu++}}

export function Tm(n,e=98,t=0){uy=e,hy=t,n&&!wm&&(Uu=0,Ol=0),wm=n,cy||(cy=setInterval(QE,60))}

export function initializeAudio() {
  Dt = undefined;
  Ma = undefined;
  Ji = undefined;
  zl = undefined;
  Gd = undefined;
  Vd = undefined;
  Fl = undefined;
  Wd = !1;
  wm = !1;
  Uu = 0;
  Ol = 0;
  cy = 0;
  uy = 98;
  $E = 0;
  hy = 0;
  fy = ()=>Wd;
  ba = [1.22,.84,1,1.32,.72,1.5];
  ZE = {jump(n){Qt("triangle",250*ba[n],520*ba[n],.14,.28)},dash(n){Yn("bandpass",500,2600,1.4,.2,.5),Qt("sawtooth",180*ba[n],90,.13,.1)},hit(n){Qt("sine",190,48,.2,.9*n),Yn("lowpass",3600,300,.8,.11,.8*n),Qt("square",320,70,.07,.18*n)},chair(){this.hit(1.1);for(let n of[523,811,1290,1733])Qt("square",n,n*.985,.42,.07)},slam(){Qt("sine",130,34,.42,1),Yn("lowpass",1500,120,.7,.26,.9)},land(n){Yn("lowpass",500,120,.7,.08,Math.min(.4,n*.03))},rope(){Qt("triangle",140,255,.3,.5),Qt("sine",280,130,.35,.25)},crack(){Yn("highpass",2500,900,1,.09,.3),Yn("bandpass",900,300,2,.13,.3)},tile(){Yn("bandpass",700,160,1.2,.24,.16)},rumble(){Yn("lowpass",160,70,1,1.3,.8,void 0,void 0,.2);for(let n=0;n<3;n++)Qt("square",740,740,.09,.08,Dt.currentTime+n*.17)},pickup(){[523,659,784,1047].forEach((n,e)=>Qt("square",n,n,.1,.11,Dt.currentTime+e*.055))},boom(){Qt("sine",110,26,.8,1.1),Yn("lowpass",5e3,90,.6,.7,1.1),[880,1175,1568,1319,1760].forEach((n,e)=>Qt("triangle",n,n,.16,.1,Dt.currentTime+.12+e*.06))},splat(){Yn("lowpass",1100,200,3,.14,.7),Qt("sine",260,60,.12,.35)},throw(){Yn("bandpass",400,1400,2,.3,.2)},fall(n){Qt("triangle",780*ba[n],130,.75,.24)},bell(n=1){for(let e=0;e<n;e++){let t=Dt.currentTime+e*.24;for(let[i,s,r]of[[1,.3,1.5],[2.02,.2,1.1],[2.98,.14,.8],[4.2,.1,.5],[5.4,.07,.3]])Qt("sine",830*i,828*i,r,s,t);Yn("highpass",5e3,3e3,1,.03,.4,t)}},card(){Yn("highpass",1800,5200,1,.07,.3),Qt("triangle",210,120,.05,.2)},tock(n){Qt("triangle",300+n*420,170+n*200,.09,.5),Yn("bandpass",1500,700,2,.05,.4)},wind(n){Yn("bandpass",300,1100,.9,n?2.4:1,n?.75:.35,void 0,void 0,n?.5:.3)},clock(){Qt("square",880,880,.06,.12)},tick(){Qt("square",660,660,.05,.09)},latido(){for(let n of[0,.17])Qt("sine",n?74:92,38,.17,.85,Dt.currentTime+n)},cae(){Qt("sine",520,90,.24,.22),Yn("bandpass",2400,420,1.2,.24,.3)},join(n){Qt("square",392*ba[n],392*ba[n],.07,.12),Qt("square",587*ba[n],587*ba[n],.12,.12,Dt.currentTime+.07)},fanfare(){let n=Dt.currentTime+.1;[[392,0],[392,.14],[392,.28],[523,.42],[659,.7],[523,.98],[659,1.12],[784,1.4]].forEach(([e,t])=>{for(let i of[1,1.005,.5])Qt("sawtooth",e*i,e*i,t===1.4?.9:.16,.09,n+t,zl,.015)})},roar(n=1){Yn("bandpass",420,950,.6,1.5*n,.5*n,void 0,void 0,.25)}};
  xy = (n,...e)=>{Dt&&!Wd&&Dt.state==="running"&&ZE[n](...e)};
  Zi = n=>440*2**((n+hy-69)/12);
  JE = [[57,60,64],[57,60,64],[62,65,69],[57,60,64],[64,68,71],[64,68,71],[57,60,64],[56,59,64]];
  jE = [45,45,38,45,40,40,45,40];
  KE = [[76,0,0,74,0,72,0,71],[72,0,69,0,0,0,64,0],[74,0,0,77,0,76,0,74],[76,0,72,0,0,0,0,0],[71,0,0,74,0,72,0,71],[68,0,71,0,76,0,0,0],[72,0,0,71,0,69,0,72],[71,0,68,0,64,0,0,0]];
}
