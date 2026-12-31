/**
 * Extracted particles system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let yl;
let Mu;
let Ov;
let bu;
let zv;
let Td;
let sr;
let lt;
let Ed;
let rE;

function iE(){let n=document.createElement("canvas");n.width=1024,n.height=256*Ed.length/2;let e=n.getContext("2d");e.textAlign="center",e.textBaseline="middle",e.lineJoin="round",Ed.forEach(([i,s,r],a)=>{let l=a%2*512+256,o=(a>>1)*256+128;e.save(),e.translate(l,o),e.beginPath();let c=18;for(let h=0;h<c*2;h++){let f=h/(c*2)*6.283,p=h%2?.74:1-h*7%5*.035;e[h?"lineTo":"moveTo"](Math.cos(f)*240*p,Math.sin(f)*116*p)}e.closePath(),e.fillStyle=__dependencies.geometry.gt,e.save(),e.translate(5,7),e.fill(),e.restore(),e.fillStyle=s,e.fill(),e.lineWidth=7,e.strokeStyle=__dependencies.geometry.gt,e.stroke(),e.rotate(-.09),e.font='400 124px "League Gothic"';let u=Math.min(1.25,330/e.measureText(i).width);e.scale(u,1),e.lineWidth=15,e.strokeText(i,0,4),e.fillStyle=r,e.fillText(i,0,4),e.restore()});let t=new __dependencies.vendor._i(n);return t.colorSpace=__dependencies.vendor.ln,t.anisotropy=4,t}

function sE(n,e,t){let i=document.createElement("canvas");i.width=i.height=128;let s=i.getContext("2d");s.lineJoin="round",s.beginPath(),s.moveTo(14,10),s.lineTo(114,10),s.lineTo(114,84),s.lineTo(82,84),s.lineTo(64,116),s.lineTo(46,84),s.lineTo(14,84),s.closePath(),s.fillStyle=e,s.fill(),s.lineWidth=8,s.strokeStyle=__dependencies.geometry.gt,s.stroke(),s.fillStyle=t,s.font='400 76px "League Gothic"',s.textAlign="center",s.textBaseline="middle",s.fillText(n,64,51);let r=new __dependencies.vendor._i(i);return r.colorSpace=__dependencies.vendor.ln,r}

function Bv(n){let e=new Mu(640,{aP:3,aV:3,aC:3,aT:4}),t=new __dependencies.vendor.sn({transparent:!1,side:__dependencies.vendor.Un,uniforms:{uTime:__dependencies.geometry.tt.uTime,ink:{value:bu(__dependencies.geometry.gt)}},vertexShader:`attribute vec3 aP, aV, aC; attribute vec4 aT; uniform float uTime; varying vec2 vU; varying vec3 vC; varying float vK, vT, vS;
      void main(){ float t = uTime - aT.x, k = t / aT.y; vU = uv; vC = aC; vK = k; vT = aT.w; vS = aP.x * 3.1 + aP.z;
        if (k < 0.0 || k >= 1.0) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); return; }
        float drag = aT.w > 5.5 ? 2.2 : aT.w < 0.5 ? 1.7 : aT.w < 1.5 ? 3.2 : aT.w < 2.5 ? 4.0 : aT.w < 3.5 ? 1.5 : aT.w < 4.5 ? 0.4 : 0.15;
        float grav = aT.w > 5.5 ? -3.6 : aT.w < 0.5 ? -4.6 : aT.w < 1.5 ? 0.8 : aT.w < 2.5 ? 0.0 : aT.w < 3.5 ? 3.5 : aT.w < 4.5 ? -17.0 : 0.0;
        float land = 0.0;
        if (aT.w > 6.5) {
          float tl = max(0.0, (aP.y + aV.y / drag - 0.05) / (-grav / drag) + 1.0 / drag);
          if (t > tl) {
            vec2 g = aP.xz + aV.xz / drag + vec2(tl * 0.25 + sin(tl * 2.2 + aV.z * 3.0) * 0.45, cos(tl * 1.7 + aV.x * 4.0) * 0.3);
            bool hole = distance(g, vec2(5.196, 0.0)) < 0.95 || distance(g, vec2(4.33, 1.5)) < 0.95 || distance(g, vec2(-2.598, 4.5)) < 0.95 || distance(g, vec2(-0.866, 4.5)) < 0.95 || distance(g, vec2(-2.598, -4.5)) < 0.95 || distance(g, vec2(-3.464, -3.0)) < 0.95;
            if (!hole && length(g) < 8.2) { t = tl; land = 1.0; }
          }
        }
        float fall = aT.w > 5.5 ? grav / drag * (t - (1.0 - exp(-drag * t)) / drag) : 0.5 * grav * t * t;
        vec3 p = aP + aV * (1.0 - exp(-drag * t)) / drag + vec3(0.0, fall, 0.0);
        float s = aT.z; vec2 q = position.xy; ${zv}
        if (aT.w < 0.5) { float a = aP.x * 9.0 + aV.z * 3.0 + t * (4.0 + mod(aV.x * 7.0, 5.0)); float c = cos(a), n = sin(a); q = mat2(c, n, -n, c) * (q * vec2(1.0, 0.62)); q.y *= cos(t * 9.0 + aV.y * 5.0); p.x += sin(t * 3.0 + aV.z) * 0.3; s *= min(1.0, (1.0 - k) * 5.0); }
        else if (aT.w < 1.5) s *= (0.45 + k) * (1.0 - k * k); 
        else if (aT.w < 2.5) s *= sin(k * 3.1416);
        else if (aT.w < 3.5) s *= (1.0 - k); else if (aT.w > 5.5) s *= min(1.0, k * 9.0) * min(1.0, (1.0 - k) * 3.5); else s *= 1.0 - k * 0.6;
        if (aT.w > 4.5 && aT.w < 5.5) { vec3 d = normalize(aV); p += (d * q.x * 13.0 * sin(k * 3.1416) + vec3(-d.z, 0.0, d.x) * q.y) * aT.z; s = 0.0; } else if (aT.w > 5.5) { float a = aP.x * 9.0 + aV.z * 3.0 + t * (1.5 + mod(abs(aV.x) * 7.0, 2.0)); vec2 g2 = mat2(cos(a), sin(a), -sin(a), cos(a)) * q; g2.y *= 0.72 + 0.28 * cos(t * 3.6 + aV.y * 5.0); q = g2; p.x += sin(t * 2.2 + aV.z * 3.0) * 0.45 + t * 0.25; p.z += cos(t * 1.7 + aV.x * 4.0) * 0.3; }      // r\xE1faga: raya larga en la direcci\xF3n del viento
        vec3 off = R * q.x + Up * q.y;
        if (land > 0.5) { p.y = 0.05 + fract(aV.x * 13.0) * 0.03; off = vec3(q.x, 0.0, -q.y) * 1.25; }
        gl_Position = projectionMatrix * viewMatrix * vec4(p + off * s, 1.0); }`,fragmentShader:`uniform vec3 ink; varying vec2 vU; varying vec3 vC; varying float vK, vT, vS;
      void main(){ vec2 q = vU * 2.0 - 1.0; float r = length(q); vec3 c = vC;
        if (vT < 0.5) {} else if (vT < 1.5) { if (r > 1.0) discard; if (r > 0.84) c = ink; }
        else if (vT < 2.5) { float a = atan(q.y, q.x); float e = 0.34 + 0.6 * pow(abs(cos(a * 2.0)), 6.0); if (r > e) discard; }
        else if (vT < 3.5) { if (r > 1.0) discard; c = mix(vec3(1.0, 0.8, 0.12), vC, smoothstep(0.1, 0.65, vK)); }
        else if (vT < 4.5) { if (r > 1.0) discard; if (r > 0.78) c = ink; }
        else if (vT < 5.5) { if (abs(q.y) > 1.0 - q.x * q.x) discard; } else if (vT < 7.5) {
          float h = clamp((q.y + 1.0) * 0.5, 0.0, 1.0), w = 0.12 + 0.76 * pow(h, 0.7);
          float top = 0.92 - 0.34 * q.x * q.x - 0.2 * (1.0 - abs(sin(q.x * 6.5 + vS)));
          float d = min(min(w - abs(q.x), top - q.y), q.y + 0.95);
          if (d < 0.0) discard;
          c = mix(vec3(0.62, 0.12, 0.01), vC, smoothstep(0.05, 0.55, h));
          c = mix(c, vec3(1.0, 0.75, 0.16), smoothstep(0.66, 0.95, h));
          c = mix(c, vec3(0.75, 0.22, 0.01), step(abs(q.x - 0.07 * sin(q.y * 4.0)), 0.04) * step(h, 0.7));
          if (d < 0.09) c = ink;
        } else {
          float a = atan(q.y, q.x) + vS;
          float e = 0.84 + 0.13 * abs(sin(a * 6.0));
          if (r > e) discard;
          c = vec3(1.0, 0.43, 0.02);
          if (r < 0.66 + 0.09 * abs(sin(a * 5.0 + 1.0))) c = vec3(1.0, 0.62, 0.06);
          if (r < 0.42 + 0.07 * abs(sin(a * 4.0 + 2.0))) c = vec3(0.96, 0.33, 0.01);
          if (r < 0.19) c = vec3(1.0, 0.72, 0.12);
          if (r > e - 0.11 || abs(r - 0.66 - 0.09 * abs(sin(a * 5.0 + 1.0))) < 0.035) c = ink;
        }
        gl_FragColor = vec4(c, 1.0); ${Td}`}),i=new __dependencies.vendor.Je(e.g,t);i.frustumCulled=!1,i.renderOrder=6,n.add(i);let s=new Mu(40,{aP:3,aC:3,aT:4}),r=new __dependencies.vendor.sn({transparent:!0,depthWrite:!1,polygonOffset:!0,polygonOffsetFactor:-2,polygonOffsetUnits:-2,uniforms:{uTime:__dependencies.geometry.tt.uTime},vertexShader:`attribute vec3 aP, aC; attribute vec4 aT; uniform float uTime; varying vec2 vU; varying vec3 vC; varying float vK, vT, vS;
      void main(){ float k = (uTime - aT.x) / aT.y; vU = uv * 2.0 - 1.0; vC = aC; vK = k; vT = aT.w; vS = aP.x * 3.1 + aP.z;
        if (k < 0.0 || k >= 1.0) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); return; }
        gl_Position = projectionMatrix * viewMatrix * vec4(aP + vec3(position.x, 0.03, -position.y) * aT.z * 2.0, 1.0); }`,fragmentShader:`varying vec2 vU; varying vec3 vC; varying float vK, vT, vS;
      void main(){ float r = length(vU), a = atan(vU.y, vU.x), al = 0.0; vec3 c = vC;
        if (vT < 0.5) { float e = 1.0 - pow(1.0 - vK, 3.0); float w = 0.2 * (1.0 - vK); al = step(abs(r - e * 0.95), w); if (abs(abs(r - e * 0.95) - w) < 0.02) c = vec3(0.012, 0.003, 0.014); }
        else if (vT < 1.5) { float e = 0.55 + 0.16 * sin(a * 5.0 + vS) + 0.13 * sin(a * 9.0 - vS * 2.0); al = step(r, e * min(1.0, vK * 30.0)) * min(1.0, (1.0 - vK) * 4.0); }
        else { float e = mix(1.0, 0.42, vK); al = step(abs(r - e), 0.07) + step(r, 0.16); al *= step(0.25, fract(a * 1.2732 + vK * 3.0)) + step(r, 0.16); al = min(al, 1.0) * 0.9; }
        if (al < 0.01) discard; gl_FragColor = vec4(c, al); ${Td}`}),a=new __dependencies.vendor.Je(s.g,r);a.frustumCulled=!1,a.renderOrder=7,n.add(a);let l=new Mu(10,{aP:3,aT:4}),o=new __dependencies.vendor.sn({transparent:!0,depthTest:!1,depthWrite:!1,uniforms:{uTime:__dependencies.geometry.tt.uTime,map:{value:iE()}},vertexShader:`attribute vec3 aP; attribute vec4 aT; uniform float uTime; varying vec2 vU; varying float vK;
      void main(){ float t = uTime - aT.x, k = t / aT.y; vK = k; float w = aT.w; vU = (vec2(mod(w, 2.0), ${Ed.length/2-1}.0 - floor(w / 2.0)) + uv) * vec2(0.5, ${2/Ed.length});
        if (k < 0.0 || k >= 1.0) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); return; } ${zv}
        float s = aT.z * (1.0 + 0.7 * exp(-t * 14.0) * cos(t * 30.0) - step(t, 0.03) * 0.6) * min(1.0, (1.0 - k) * 7.0);
        gl_Position = projectionMatrix * viewMatrix * vec4(aP + vec3(0.0, t * 1.1, 0.0) + (R * position.x * 2.0 + Up * position.y) * s, 1.0); }`,fragmentShader:`uniform sampler2D map; varying vec2 vU; varying float vK; void main(){ vec4 c = texture2D(map, vU); if (c.a < 0.02) discard; gl_FragColor = c; ${Td}`}),c=new __dependencies.vendor.Je(l.g,o);c.frustumCulled=!1,c.renderOrder=20,n.add(c);let u=new __dependencies.vendor.Qs;u.index=yl.index,u.setAttribute("position",yl.attributes.position),u.setAttribute("uv",yl.attributes.uv),u.setAttribute("aI",new __dependencies.vendor.li(new Float32Array([0,1,2]),1)),u.instanceCount=3;let h={uF:{value:[0,1,2].map(()=>new __dependencies.vendor.kt)},uS:{value:[0,1,2].map(()=>new __dependencies.vendor.he)},uC:{value:[0,1,2].map(S=>bu(__dependencies.geometry._t[S].main))},uTime:__dependencies.geometry.tt.uTime},f=new __dependencies.vendor.sn({transparent:!0,depthWrite:!1,polygonOffset:!0,polygonOffsetFactor:-3,polygonOffsetUnits:-3,uniforms:h,vertexShader:"attribute float aI; uniform vec4 uF[3]; uniform vec2 uS[3]; uniform vec3 uC[3]; varying vec2 vU; varying vec3 vC; varying vec2 vS; void main(){ int i = int(aI + 0.5); vU = uv * 2.0 - 1.0; vC = uC[i]; vS = uS[i]; gl_Position = projectionMatrix * viewMatrix * vec4(uF[i].xyz + vec3(position.x, 0.0, -position.y) * uF[i].w * 2.0, 1.0); }",fragmentShader:`varying vec2 vU, vS; varying vec3 vC; uniform float uTime; void main(){ float r = length(vU), al; vec3 c = vC;
      if (vS.y < 0.5) { float a = atan(vU.x, vU.y) / 6.2832 + 0.5; float ring = step(abs(r - 0.8), 0.13), line = step(abs(r - 0.8), 0.19); al = line; c = ring > 0.5 ? (a < vS.x ? vC : vec3(0.75, 0.68, 0.55)) : vec3(0.012, 0.003, 0.014); }
      else { float ar = atan(vU.y, vU.x) + uTime * 1.5; float ring = step(abs(r - 0.72), 0.1) * step(0.3, fract(ar * 0.6366)); float cr = step(min(abs(vU.x), abs(vU.y)), 0.05) * step(r, 0.4); al = max(ring, cr) * (vS.x > 0.99 ? 1.0 : 0.45); }
      if (al < 0.01) discard; gl_FragColor = vec4(c, al); ${Td}`}),p=new __dependencies.vendor.Je(u,f);p.frustumCulled=!1,p.renderOrder=8,n.add(p);let g={},d=(S,y)=>g[S*10+y]||=sE("J"+(S+1),__dependencies.geometry._t[y].main,__dependencies.geometry._t[y].tc),v=[0,1,2].map(S=>{let y=new __dependencies.vendor.Ic(new __dependencies.vendor.tl({map:d(S,S),depthTest:!1,transparent:!0}));return y.scale.setScalar(.85),y.renderOrder=15,y.center.set(.5,0),n.add(y),y}),x=()=>__dependencies.geometry.tt.uTime.value;return{p(S,y,w,_,m,b,P,R,A,C){let L=e.next(),F=e.a,B=bu(P);F.aP.array.set3(L,S,y,w),F.aV.array.set3(L,_,m,b),F.aC.array.set3(L,B.r,B.g,B.b),F.aT.array.set4(L,x(),R,A,C)},burst(S,y,w,_,m,b,P,R,A,C){for(let L=0;L<S;L++){let F=sr()*6.283,B=m*(.35+sr()*.65);this.p(y,w,_,Math.cos(F)*B,b*(.4+sr()*.8),Math.sin(F)*B,Array.isArray(P)?P[sr()*P.length|0]:P,R*(.7+sr()*.6),A*(.7+sr()*.6),C)}},confetti(S,y,w,_,m=7,b=9){this.burst(S,y,w,_,m,b,rE,2.1,.3,lt.CONF)},petalos(S,y,w,_,m=8,b=8,P=["#ff8a1c","#ffa51f","#f57a0e","#ffb02a"],R=2.4,A=.32){this.burst(S,y,w,_,m,b,P,R,A,lt.PETAL)},dust(S,y,w,_=4){for(let m=0;m<S;m++){let b=m/S*6.283+sr()*.4;this.p(y+Math.cos(b)*.4,.15,w+Math.sin(b)*.4,Math.cos(b)*_,.6+sr(),Math.sin(b)*_,__dependencies.geometry.Xe,.42+sr()*.2,.42+sr()*.25,lt.PUFF)}},decal(S,y,w,_,m,b){let P=s.next(),R=s.a,A=bu(m);R.aP.array.set3(P,S,0,y),R.aC.array.set3(P,A.r,A.g,A.b),R.aT.array.set4(P,x(),_,w,b)},word(S,y,w,_,m=1.5,b=.75){let P=l.next();l.a.aP.array.set3(P,y,w,_),l.a.aT.array.set4(P,x(),b,m,S)},clear(){for(let S of[e,s,l]){for(let y=0;y<S.n;y++)S.a.aT.array[y*4]=-999;S.lo=0,S.hi=S.n-1}},tags:v,setPick(S){for(let y=0;y<3;y++)S[y]>=0&&(h.uC.value[y]=bu(__dependencies.geometry._t[S[y]].main),v[y].material.map=d(y,S[y]))},show(S){p.visible=S,v.forEach(y=>y.visible=S),this.on=S},on:!0,update(S){if(this.on&&__dependencies.scenarios.Ln[__dependencies.Ws]?.id==="panteon"){let u=__dependencies.geometry.tt.uTime.value;if(Math.abs(u-(this._t||0))>1)this._t=u;while(u>=this._t){this._t+=.045;let f=Math.random()<.09;this.p(-10+Math.random()*19,4.5+Math.random()*3.5,-9+Math.random()*15,(Math.random()-.5)*1.6,0,(Math.random()-.5)*1.6,["#ff8a1c","#ffa51f","#f57a0e","#ffb02a"][Math.random()*4|0],9+Math.random()*2,f?.5+Math.random()*.12:.32+Math.random()*.18,f?lt.FLOR:lt.LLUVIA)}}if(e.flush(),s.flush(),l.flush(),!!this.on)for(let y=0;y<3;y++){let w=__dependencies.at[y],_=h.uF.value[y],m=h.uS.value[y],b=v[y];if(!w.on){_.w=0,b.visible=!1;continue}if(w.out&&__dependencies.st.respawn&&w.lives!==0){_.w=0,b.visible=!1;continue}if(w.out){_.set(w.ax,.05,w.az,1.25),m.set(w.tomCd<=0?1:.5,1),b.visible=!1;continue}let P=w.px+(w.x-w.px)*S,R=w.py+(w.y-w.py)*S,A=w.pz+(w.z-w.pz)*S;_.set(P,.04,A,w.y<-.3?0:.82*w.scale/(1+Math.max(0,R)*.14)),m.set(w.dashCd<=0?1.01:1-w.dashCd/.72,0),b.visible=w.y>-3,b.position.set(P,R+2.55*w.scale+(w.pu===2?.45:0),A)}}}}

export const __bindings = {
  get Bv() { return Bv; },
  set Bv(value) { Bv = value; },
  get lt() { return lt; },
  set lt(value) { lt = value; },
};

export function initializeParticles(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  yl = new __dependencies.vendor.jn(1,1);
  Mu = class{constructor(e,t){this.n=e,this.i=0,this.lo=e,this.hi=-1,this.g=new __dependencies.vendor.Qs,this.g.index=yl.index,this.g.setAttribute("position",yl.attributes.position),this.g.setAttribute("uv",yl.attributes.uv),this.g.instanceCount=e,this.a={};for(let i in t){let s=new __dependencies.vendor.li(new Float32Array(e*t[i]),t[i]);s.setUsage(__dependencies.vendor.hl),this.g.setAttribute(i,s),this.a[i]=s}if(this.a.aT)for(let i=0;i<e;i++)this.a.aT.array[i*4]=-999}next(){let e=this.i;return this.i=(e+1)%this.n,e<this.lo&&(this.lo=e),e>this.hi&&(this.hi=e),e}flush(){if(!(this.hi<0)){for(let e in this.a){let t=this.a[e];t.clearUpdateRanges(),t.addUpdateRange(this.lo*t.itemSize,(this.hi-this.lo+1)*t.itemSize),t.needsUpdate=!0}this.lo=this.n,this.hi=-1}}};
  Ov = {};
  bu = n=>Ov[n]||(Ov[n]=new __dependencies.vendor.rt(n));
  zv = "vec3 R = vec3(viewMatrix[0][0], viewMatrix[1][0], viewMatrix[2][0]); vec3 Up = vec3(viewMatrix[0][1], viewMatrix[1][1], viewMatrix[2][1]);";
  Td = `
#include <colorspace_fragment>
}`;
  sr = Math.random;
  lt = {CONF:0,PUFF:1,STAR:2,FLAME:3,DROP:4,WIND:5,PETAL:6,LLUVIA:7,FLOR:8};
  Ed = [["\xA1ZAS!",__dependencies.geometry.Fe,__dependencies.geometry.At],["\xA1PUM!",__dependencies.geometry.At,__dependencies.geometry.Xe],["\xA1TOMA!",__dependencies.geometry.yu,__dependencies.geometry.Fe],["\xA1BOING!",__dependencies.geometry.ro,__dependencies.geometry.Xe],["\xA1CRACK!",__dependencies.geometry.Xe,__dependencies.geometry.At],["\xA1PLAF!",__dependencies.geometry.At,__dependencies.geometry.Fe],["\xA1SILLAZO!",__dependencies.geometry.ro,__dependencies.geometry.Fe],["\xA1PI\xD1ATA!",__dependencies.geometry.yu,__dependencies.geometry.Xe],...__dependencies.geometry._t.map(n=>[n.grito,n.soft,n.deep]),["+1",__dependencies.geometry.Fe,__dependencies.geometry.At],["\xA1TIEMPO!",__dependencies.geometry.At,__dependencies.geometry.Xe]];
  rE = ["#ff4b97",__dependencies.geometry.Fe,"#17a34f","#2a4be0",__dependencies.geometry.Ti,__dependencies.geometry.Xe,__dependencies.geometry.At];
}
