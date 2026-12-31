/**
 * Extracted scenarios system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let _u;
let YT;
let $T;
let ZT;
let JT;
let Ln;
let dn;
let jT;
let ao;
let Ev;
let Yi;
let KT;
let Lv;
let hC;
let vl;
let QT;
let eE;
let tE;
let nm;
let nE;

function Av(n,e){let t=[],i=(s,r,a=46)=>{for(let l=s,o=0;l<a;l+=r,o++){let c=Math.floor(6.283*l/1.8);for(let u=0;u<c;u++){let h=(u+o%2*.5)/c*6.2832,f=Math.cos(h)*l,p=Math.sin(h)*l;p<21&&t.push([f,dn-.2+Math.max(0,l-13)*.36,p])}}};if(n==="arena")i(1.2,1.72);else if(n==="xochimilco")i(29,2,46);else if(n==="volcan")i(27,1.9,48);else if(n==="panteon")return i(20,2.4,46),t.filter(()=>e()<.5).map(s=>[s[0],dn,s[2]]);else return n==="nevado"?(i(13,2.6,44),t.filter(()=>e()<.42).map(s=>[s[0],dn,s[2]])):n==="luna"?(i(11,2.1,44),t.filter(()=>e()<.5).map(s=>[s[0],dn,s[2]])):(i(13,2.3,40),t.filter(()=>e()<.24).map(s=>[s[0],dn-.1,s[2]]));return t}

function SKvis(root){
let G=new __dependencies.vendor.Mn;root.add(G);let mat,ink,geo,pool=new Map,pan,night=!1,veil,btn;
function ui(on){
 if(!veil){veil=document.createElement("div"),veil.style.cssText="position:fixed;inset:0;pointer-events:none;mix-blend-mode:multiply;background:radial-gradient(ellipse at 50% 55%,#b4bcff 0%,#5a4db0 45%,#1a1248 85%)",__dependencies.Jt.domElement.after(veil);
  btn=document.createElement("button"),btn.style.cssText="position:fixed;right:12px;bottom:calc(12px + env(safe-area-inset-bottom,0px));z-index:60;padding:10px 16px;border:3px solid #1d0b1f;border-radius:10px;background:#fff6e2;color:#1d0b1f;font:700 16px sans-serif;cursor:pointer",document.body.append(btn);
  let flip=()=>{night=!night,btn.blur()};btn.onclick=flip,addEventListener("keydown",e=>{e.code==="KeyN"&&!e.repeat&&btn.style.display!=="none"&&flip()})}
 btn.style.display=on?"":"none",btn.textContent=night?"De d\xEDa (N)":"De noche (N)",veil.style.display=on&&night?"":"none"
}
const B="#fff3d6",D="#2c1454",O="#ff8a1c",Y="#ffd23a";
const make=f=>{let b=new __dependencies.geometry.Ot;f(b);return b.build()};
const part=(g,x=0,y=0,z=0)=>{let o=new __dependencies.vendor.Mn,a=new __dependencies.vendor.Je(g,mat),c=new __dependencies.vendor.Je(g,ink);a.renderOrder=c.renderOrder=4,a.frustumCulled=c.frustumCulled=!1,o.add(a,c),o.position.set(x,y,z);return o};
function init(){
mat=__dependencies.geometry.Gn({key:"calaca"}),ink=__dependencies.geometry.wi(.028);
geo={
 torso:make(b=>{b.add(__dependencies.geometry.Ge(.05,.05,.6,6),B,{p:[0,.86,-.04]});for(let i=0;i<4;i++)b.add(new __dependencies.vendor.Xa(.22-i*.022,.032,5,14),B,{p:[0,1.14-i*.1,0],r:[Math.PI/2,0,0],s:[1,.75,1]});b.add(__dependencies.geometry.Ve(.07,.38,.05),B,{p:[0,.99,.15]}).add(new __dependencies.vendor.Xa(.13,.06,5,10),B,{p:[0,.6,0],r:[1.2,0,0]});for(let x of[-.27,.27])b.add(__dependencies.geometry.we(.085,7,5),B,{p:[x,1.19,0]})}),
 head:make(b=>{b.add(__dependencies.geometry.we(.31,14,11),B,{p:[0,1.6,0],s:[1,1.02,.95]}).add(__dependencies.geometry.Ve(.3,.12,.2),B,{p:[0,1.38,.13]}).add(__dependencies.geometry.Ve(.24,.08,.18),B,{p:[0,1.25,.11]});for(let x of[-.12,.12]){b.add(__dependencies.geometry.we(.095,9,7),D,{p:[x,1.6,.235],s:[1,1.1,.7]}).add(new __dependencies.vendor.Xa(.11,.022,5,14),x<0?"#ff4b97":"#19a7a0",{p:[x,1.6,.29]}).add(__dependencies.geometry.we(.03,6,4),Y,{p:[x,1.6,.31]}).add(__dependencies.geometry.we(.07,6,4),B,{p:[x*1.7,1.47,.19]})}b.add(__dependencies.geometry.fn(.05,.09,3),D,{p:[0,1.49,.29],r:[Math.PI,0,0]});for(let i=-3;i<=3;i++)b.add(__dependencies.geometry.Ve(.032,.06,.03),"#ffffff",{p:[i*.038,1.345,.23]}).add(__dependencies.geometry.Ve(.012,.11,.02),D,{p:[i*.038+.019,1.315,.232]});for(let i=0;i<6;i++){let q=i*1.047;b.add(__dependencies.geometry.we(.035,5,4),O,{p:[Math.cos(q)*.06,1.77+Math.sin(q)*.06,.25]})}b.add(__dependencies.geometry.we(.04,6,4),Y,{p:[0,1.77,.27]})}),
 arm:make(b=>{b.add(__dependencies.geometry.Ge(.035,.035,.28,5),B,{p:[0,-.14,0]}).add(__dependencies.geometry.we(.06,6,5),B,{p:[0,-.3,0]}).add(__dependencies.geometry.Ge(.03,.042,.28,5),B,{p:[0,-.44,0]}).add(__dependencies.geometry.we(.065,6,5),B,{p:[0,-.6,0]});for(let x of[-.05,0,.05])b.add(__dependencies.geometry.Ve(.028,.11,.03),B,{p:[x,-.69,0]})}),
 leg:make(b=>{b.add(__dependencies.geometry.Ge(.048,.048,.28,5),B,{p:[0,-.14,0]}).add(__dependencies.geometry.we(.072,6,5),B,{p:[0,-.29,0]}).add(__dependencies.geometry.Ge(.036,.052,.28,5),B,{p:[0,-.43,0]}).add(__dependencies.geometry.Ve(.14,.08,.27),B,{p:[0,-.56,.07]})}),
 pan:make(b=>{let R=.46,H=.34,put=(q,a,r,col,up=0,sc=1)=>b.add(__dependencies.geometry.we(r,8,6),col,{p:[Math.sin(q)*Math.cos(a)*R,Math.cos(q)*H+up,Math.sin(q)*Math.sin(a)*R],s:sc});
 b.add(__dependencies.geometry.we(R,22,14),"#d98a2e",{s:[1,H/R,1]}).add(__dependencies.geometry.we(R*.97,22,10),"#a85a1c",{p:[0,-.05,0],s:[1,.5,1]}).add(__dependencies.geometry.we(R*.8,18,10),"#eaa23e",{p:[0,.075,0],s:[1,.62,1]});
 for(let j=0;j<4;j++){let a=j*1.5708+.785;for(let q of[.45,.92,1.36])b.add(__dependencies.geometry.we(.075,10,8),"#f7c46a",{p:[Math.sin(q)*Math.cos(a)*R,Math.cos(q)*H+.012,Math.sin(q)*Math.sin(a)*R],r:[0,-a,-q*.8],s:[1.75,.85,1]})}
 b.add(__dependencies.geometry.we(.125,14,10),"#f7c46a",{p:[0,H+.055,0]})}),
 sugar:make(b=>{for(let i=0;i<46;i++){let q=.3+(i*.618%1)*.9,a=i*2.399;b.add(__dependencies.geometry.Ve(.02,.016,.02),"#fffdf5",{p:[Math.sin(q)*Math.cos(a)*.468,Math.cos(q)*.348,Math.sin(q)*Math.sin(a)*.468],r:[i,a,i*2]})}}),
 tomb:make(b=>{b.add(__dependencies.geometry.Ve(1,1.05,.26),"#8d7ab0",{p:[0,.52,-.25]}).add(__dependencies.geometry.Ge(.5,.5,.26,14),"#8d7ab0",{p:[0,1.05,-.25],r:[Math.PI/2,0,0]}).add(__dependencies.geometry.Ve(.1,.55,.05),D,{p:[0,1.08,-.1]}).add(__dependencies.geometry.Ve(.34,.1,.05),D,{p:[0,1.16,-.1]}).add(__dependencies.geometry.Ve(1.2,.16,.5),"#5a3a78",{p:[0,.08,-.22]});for(let i=0;i<7;i++)b.add(__dependencies.geometry.we(.11+(i%3)*.02,6,5),i%2?O:Y,{p:[-.6+i*.2,.18,.02+(i%2)*.08]});for(let i=0;i<8;i++){let a=i*.785;b.add(__dependencies.geometry.we(.16,6,4),"#5b2a1e",{p:[Math.cos(a)*.55,0,.55+Math.sin(a)*.4],s:[1,.55,1]})}})
};
}
function spawn(){
 let tomb=part(geo.tomb),body=new __dependencies.vendor.Mn,legs=[-.11,.11].map(x=>part(geo.leg,x,.6,0)),arms=[-.3,.3].map(x=>part(geo.arm,x,1.18,0)),torso=part(geo.torso),head=part(geo.head);
 body.add(torso,head,...legs,...arms),G.add(tomb,body);return{tomb,body,legs,arms,head}
}
return{update(time){
 let on=!!__dependencies.st.skel&&Ln[__dependencies.Ws]?.id==="panteon"&&(__dependencies.He==="play"||__dependencies.He==="intro"||__dependencies.He==="end"),list=on&&__dependencies.SK?__dependencies.SK:[];
 ui(on);on&&!geo&&init();
 if(on&&!pan){pan=part(geo.pan),pan.add(new __dependencies.vendor.Je(geo.sugar,mat)),pan.children[2].frustumCulled=!1,pan.children[2].renderOrder=4,G.add(pan)}
 if(pan)pan.visible=on&&!!__dependencies.PAN,__dependencies.PAN&&(pan.position.set(__dependencies.PAN.x,__dependencies.PAN.y+.15+Math.sin(time*4)*.12,__dependencies.PAN.z),pan.rotation.y=time*1.8,pan.scale.setScalar(1.7+Math.sin(time*6)*.08))
 let seen=new Set;
 for(let k of list){
  let v=pool.get(k.id);v||pool.set(k.id,v=spawn()),seen.add(k.id);
  let u=Math.min(1,k.t/1.2),rise=k.ph==="tumba"?1-Math.pow(1-u,3):1,sink=k.ph==="bajar"?Math.min(1,k.t):0;
  v.tomb.position.set(k.tx+(k.ph==="tumba"?Math.sin(time*55)*.04*(1-u):0),-1.8*(1-rise)-1.8*sink+(k.ph==="caer"?k.y:0),k.tz);
  let b=v.body,w=k.walk*5,t=k.t,c=x=>Math.max(0,Math.min(1,x)),mix=(a,b,x)=>a+(b-a)*c(x);
  let y=0,tilt=.14,arm=-1.25+Math.sin(time*9+k.id)*.2,spread=0,leg=Math.sin(w)*.8,nod=0,fwd=0,sq=1,shake=0;
  if(k.ph==="salir"){leg=0,tilt=0;
   if(t<.5)y=mix(-2.6,-1.75,t/.3),arm=-3+Math.sin(t*28)*.35,spread=.3;
   else if(t<.95)y=mix(-1.75,-.9,(t-.5)/.45),arm=mix(-3,-1.4,(t-.5)/.45),spread=.6,shake=Math.sin(t*40)*.05,nod=-.35;
   else if(t<1.3){let q=(t-.95)/.35;y=mix(-.9,0,q)+Math.sin(q*3.14)*.9,arm=-2.6,spread=.8,leg=1-q}
   else{let q=(t-1.3)/.4;sq=1-Math.sin(c(q*2)*3.14)*.18,arm=-2.4,spread=1,nod=-.4,shake=Math.sin(t*55)*.09*(1-c(q))}
  }else if(k.ph==="golpe"){leg=0;
   if(t<.18){let q=c(t/.15);tilt=-.35*q,arm=mix(-1.25,-3.1,q),sq=1+.1*q,shake=Math.sin(t*60)*.03}
   else if(t<.3){let q=c((t-.18)/.05);tilt=mix(-.35,.6,q),arm=mix(-3.1,-.9,q),fwd=.45*q,sq=1.1-.2*q,nod=.3}
   else{let q=c((t-.3)/.23);tilt=mix(.6,.14,q),arm=mix(-.9,-1.25,q),fwd=.45*(1-q),sq=mix(.9,1,q)}
  }else if(k.ph==="caza")y=Math.abs(Math.sin(w))*.09;
  else leg=0,y=-1.9*sink+(k.ph==="caer"||k.ph==="roto"?k.y:0);
  b.visible=k.ph!=="tumba";
  b.position.set(k.x+Math.sin(k.yaw)*fwd+shake,y,k.z+Math.cos(k.yaw)*fwd);
  b.rotation.order="YXZ",b.rotation.set(tilt,k.yaw,shake);
  v.legs.forEach((l,i)=>l.rotation.x=i?-leg:leg);
  v.arms.forEach((a,i)=>a.rotation.set(arm,0,(i?1:-1)*spread));
  v.head.rotation.z=Math.sin(time*7+k.id)*.07+shake*2,v.head.position.z=nod*.2,v.head.position.y=-Math.abs(nod)*.08;
  if(k.ph==="roto"){let q=Math.min(1,k.t/1.5),z=1.25*(1-q*.3);
   b.scale.setScalar(z),b.rotation.y=k.yaw+q*q*2.5,v.tomb.scale.setScalar(Math.max(.01,1-q)),v.tomb.position.y=k.y;
   v.head.visible=q<.3,v.arms.forEach(a=>a.visible=q<.48),b.children[0].visible=q<.66,v.legs.forEach(l=>l.visible=q<.84);
   let now=__dependencies.geometry.tt.uTime.value;
   if(q<.9&&now>(v.next||0)){v.next=now+.035;
    let h=q<.3?1.95:q<.48?1.4:q<.66?1.1:.5,col=()=>["#ff8a1c","#ffa51f","#f57a0e","#ffd23a"][Math.random()*4|0];
    for(let m=0;m<4;m++){let a=Math.random()*6.283,f=m<2;__dependencies.ze.p(k.x+Math.cos(a)*.25,k.y+h+(Math.random()-.5)*.4,k.z+Math.sin(a)*.25,Math.cos(a)*2.2,1.5+Math.random()*3,Math.sin(a)*2.2,col(),2+Math.random(),f?.42+Math.random()*.16:.3,f?__dependencies.lt.FLOR:__dependencies.lt.LLUVIA)}
    q<.6&&__dependencies.ze.p(k.tx,k.y+.4+Math.random(),k.tz-.3,(Math.random()-.5)*2,2+Math.random()*2,(Math.random()-.5)*2,col(),2,.38,__dependencies.lt.FLOR)
   }
  }
  else{let z=k.pow>0?1.55:1.25;b.scale.set(z*(2-sq),z*sq,z*(2-sq))}
 }
 for(let[id,v]of pool)seen.has(id)||(G.remove(v.tomb,v.body),pool.delete(id))
}}}

function Rv(n){let sk=SKvis(n);let e=__dependencies.geometry.Gn({key:"esc"}),t=__dependencies.geometry.wi(.07),i={};for(let o of Ln)if(Ev[o.id]){let c=new __dependencies.geometry.Ot,u=new __dependencies.vendor.Mn;Ev[o.id](c,jT(o.id.length*977));let h=__dependencies.geometry.weldGeo(c.build()),f=new __dependencies.vendor.Je(h,e),p=new __dependencies.vendor.Je(h,t);f.renderOrder=4,p.renderOrder=4,f.frustumCulled=p.frustumCulled=!1,u.add(f,p),u.visible=!1,n.add(u),i[o.id]=u}let s={uK:{value:0},g0:{value:new __dependencies.vendor.rt},g1:{value:new __dependencies.vendor.rt},g2:{value:new __dependencies.vendor.rt},fog:{value:new __dependencies.vendor.rt},uTime:__dependencies.geometry.tt.uTime,uDot:__dependencies.geometry.tt.uDot},r=new __dependencies.vendor.sn({uniforms:s,vertexShader:"varying vec2 w; void main(){ vec4 p = modelMatrix * vec4(position, 1.0); w = p.xz; gl_Position = projectionMatrix * viewMatrix * p; }",fragmentShader:`
      varying vec2 w; uniform int uK; uniform vec3 g0, g1, g2, fog; uniform float uTime, uDot;
      float h(vec2 p){ return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
      vec3 vor(vec2 p, float mv){ vec2 n = floor(p), f = fract(p); float a = 9.0, b = 9.0, id = 0.0;
        for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { vec2 g = vec2(float(i), float(j)); float q = h(n + g), s = h(n + g + 19.3); vec2 o = 0.5 + 0.42 * sin(vec2(q, s) * 6.2832 + uTime * mv); float d = length(g + o - f); if (d < a) { b = a; a = d; id = q; } else if (d < b) b = d; }
        return vec3(a, b, id); }
      void main(){
        vec2 hp = mat2(0.7071, -0.7071, 0.7071, 0.7071) * gl_FragCoord.xy / uDot; float dot0 = length(fract(hp) - 0.5); vec3 c = g0;
        if (uK == 1) { vec3 v = vor(w * vec2(0.16, 0.26), 0.55); float e = v.y - v.x; c = mix(g1, g0, step(0.0, dot0 - 0.62 + smoothstep(0.0, 0.7, e))); c = mix(c, g2, step(e, 0.035 + 0.02 * sin(uTime + v.z * 9.0))); }
        else if (uK == 2) { vec3 v = vor(w * 0.2, 0.12); float e = v.y - v.x, g = 0.13 + 0.04 * sin(uTime * 1.6 + v.z * 20.0); c = e < g * 0.5 ? g2 : e < g ? g1 : mix(g0, g1, 0.55 * step(dot0, 0.5 - (e - g) * 1.5)); }
        else if (uK == 6) {
          float r = length(w), a = atan(w.y, w.x), side = abs(sin(a * 3.0 + 1.5708)) * r / 3.0;
          vec2 q = w / vec2(4.2, 3.4), f = abs(fract(q) - 0.5);
          c = (f.x < 0.37 && f.y < 0.34) ? mix(g0, g1, step(dot0, 0.42 - f.y)) : g0;
          if (r < 17.0) c = mix(g1, g0, step(0.46, max(fract(r / 1.6), fract(a * 14.0 / 6.2832 * 2.0 + floor(r / 1.6) * 0.5)) - 0.46));
          float petals = h(floor(w * 3.2));
          if ((side < 1.5 && r > 12.0) || abs(r - 13.0) < 0.9) c = petals > 0.55 ? g2 : petals > 0.25 ? g2 * 0.72 : g1;
          if (abs(side - 1.75) < 0.16 && r > 14.0) c = vec3(0.9, 0.75, 0.5);
        }
        else if (uK == 3) { float k = sin(w.x * 0.2 + sin(w.y * 0.27) * 1.5) + sin(w.y * 0.31 - w.x * 0.08), f = fract(k * 1.2); c = mix(g0, g1, step(dot0, 0.62 * smoothstep(0.35, 1.0, f))); c = mix(c, g2, step(0.965, f)); }
        else if (uK == 4) { vec3 v = vor(w * 0.13, 0.0); float r = 0.1 + v.z * 0.2; c = v.x < r ? g1 : v.x < r + 0.045 ? g2 : mix(g0, g1, step(dot0, 0.34 * smoothstep(0.3, 0.9, v.x))); }
        else { vec2 q = abs(fract(w / 8.4) - 0.5); c = mix(g1, g0, step(0.12, min(q.x, q.y))); float d = min(q.x, q.y); c = mix(c, g2, step(d, 0.008) * step(0.5, fract((w.x + w.y) * 0.4)) * 0.8); }
        c = mix(c, fog, smoothstep(22.0, 62.0, length(w)) * 0.85); gl_FragColor = vec4(c, 1.0);
        #include <colorspace_fragment>
      }`}),a=new __dependencies.vendor.Je(new __dependencies.vendor.Ga(95,40),r);a.rotation.x=-Math.PI/2,a.position.y=dn+.02,a.renderOrder=6,a.visible=!1,a.frustumCulled=!1,n.add(a);let l=null;return{set(o){for(let c in i)i[c].visible=c===o.id;l=i[o.id]?o:null,a.visible=!!o.ground,o.ground&&(s.uK.value=o.ground[0],[s.g0,s.g1,s.g2].forEach((c,u)=>c.value.set(o.ground[u+1])),s.fog.value.set(o.crowd[0]))},update(o){sk.update(o);if(l?.id==="xochimilco"){let c=i.xochimilco;c.position.y=Math.sin(o*1.1)*.12,c.rotation.y=Math.sin(o*.25)*.006}}}}

function Iv(n){let e=new __dependencies.vendor.sn({depthWrite:!1,uniforms:{uTime:__dependencies.geometry.tt.uTime,uDot:__dependencies.geometry.tt.uDot,uStar:{value:0},uRing:{value:0},uForo:{value:0},uSol:{value:new __dependencies.vendor.he(.5,.5)},ra:{value:Yi("#ffd02e")},rb:{value:Yi("#ff9f12")},rc:{value:Yi("#ffe27a")},uRes:{value:new __dependencies.vendor.he(1,1)},a:{value:Yi(__dependencies.geometry.Fe)},b:{value:Yi(__dependencies.geometry.Ti)},c:{value:Yi(__dependencies.geometry.yu)}},vertexShader:"varying vec2 v; void main(){ v = uv; gl_Position = vec4(position.xy, 1.0, 1.0); }",fragmentShader:`
      varying vec2 v; uniform float uTime, uDot, uStar; uniform vec2 uRes;
      float h(vec2 p){ return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); } uniform vec3 a, b, c, ra, rb, rc; uniform float uRing, uForo; uniform vec2 uSol;
      void main(){
        vec3 col = mix(b, a, smoothstep(0.42, 0.92, v.y)); col = mix(c, col, smoothstep(-0.05, 0.5, v.y));
        vec2 p = (v - vec2(0.5, 0.46)) * vec2(uRes.x / uRes.y, 1.0);
        float r = length(p);
        float _rc = min(0.6, max(0.0, 0.62 - r * 0.42));
        float ray = _rc > 0.0 ? smoothstep(-0.04, 0.04, sin(atan(p.y, p.x) * 13.0 + uTime * 0.07)) : 0.0;
        vec2 hp = mat2(0.7071, -0.7071, 0.7071, 0.7071) * gl_FragCoord.xy / (uDot * 1.5);
        float dots = 1.0 - smoothstep(0.0, 0.12, length(fract(hp) - 0.5) - ray * _rc);
        col = mix(col, mix(col, a, 0.75) * 1.04, dots * 0.55);
        if (uStar > 0.5) { vec2 q = v * vec2(uRes.x / uRes.y, 1.0) * 26.0, n = floor(q); float s = h(n), t = 0.5 + 0.5 * sin(uTime * (1.0 + s * 3.0) + s * 40.0); vec2 f = fract(q) - 0.5 - 0.3 * (vec2(h(n + 7.0), h(n + 13.0)) - 0.5); col = mix(col, vec3(1.0, 0.95, 0.75), step(0.62, s) * step(abs(f.x) + abs(f.y), 0.05 + 0.09 * fract(s * 91.0) * t)); }
        // anillos del men\xFA: bandas anchas que se abren despacio desde el centro
        if (uRing > 0.0) { float R = length((v - vec2(0.5, 0.48)) * vec2(uRes.x / uRes.y, 1.0)), q = R * 4.6 - uTime * 0.09, n = floor(q), f = fract(q), w = 0.4 + 0.42 * h(vec2(n, 3.0)), e = fwidth(q) * 1.2; vec3 k = mix(ra, rb, smoothstep(0.1, 1.05, R)); float band = smoothstep(0.0, e, f) * smoothstep(w + e, w, f); k = mix(k, rc, band * (0.1 + 0.32 * f / w) * smoothstep(0.08, 0.3, R)); float l = fract(q * 0.5 + 0.31); k = mix(k, rc, 0.34 * smoothstep(0.0, e, l) * smoothstep(0.045 + e, 0.045, l) * smoothstep(0.12, 0.3, R)); col = mix(col, k, uRing); }
        // lobby: sol de cartel detr\xE1s de los luchadores, noche hacia las orillas y reflectores que barren el cielo
        if (uForo > 0.0) { float asp = uRes.x / uRes.y; vec2 s = (v - uSol) * vec2(asp, 1.0); float R = length(s * vec2(0.86, 1.0)), A = atan(s.y, s.x), e = fwidth(R);
          vec2 g = mat2(0.7071, -0.7071, 0.7071, 0.7071) * gl_FragCoord.xy / (uDot * 2.1); float dt = length(fract(g) - 0.5), q = R + (dt - 0.36) * 0.17;
          float ry = smoothstep(-0.05, 0.05, sin(A * 15.0 + uTime * 0.13)); vec3 k = mix(vec3(1.0, 0.86, 0.36), ra, step(0.2, R)); k = mix(k, rb, smoothstep(0.0, 0.02, q - 0.36 - ry * 0.07)); k = mix(k, rc, smoothstep(0.0, 0.02, q - 0.56 - ry * 0.11)); k = mix(k, vec3(0.072, 0.006, 0.07), smoothstep(0.0, 0.02, q - 0.86 - ry * 0.12));
          k = mix(k, vec3(1.0, 0.95, 0.7), 0.7 * smoothstep(e, 0.0, abs(R - 0.2) - 0.004)); float on = fract(uTime * 0.22); k = mix(k, k * 1.35 + 0.03, smoothstep(0.03, 0.0, abs(R - on * 1.3)) * (1.0 - on));
          for (int i = 0; i < 4; i++) { float f = float(i), x = (f - 1.5) * 0.62 * asp * 0.5, an = 0.42 * sin(uTime * (0.23 + f * 0.06) + f * 2.1) - x * 0.45; vec2 o = vec2((v.x - 0.5) * asp - x, 1.12 - v.y); float w = abs(o.x * cos(an) - o.y * sin(an)), h = o.x * sin(an) + o.y * cos(an); k += vec3(1.0, 0.62, 0.3) * 0.2 * smoothstep(0.045 + h * 0.13, 0.03 + h * 0.1, w) * smoothstep(1.05, 0.1, h); }
          col = mix(col, k, uForo); }
        gl_FragColor = vec4(col, 1.0);
        #include <colorspace_fragment>
      }`}),t=new __dependencies.vendor.Je(KT,e);return t.frustumCulled=!1,t.renderOrder=2,n.add(t),e}

function Pv(n){let e=new __dependencies.geometry.Ot;e.add(new __dependencies.vendor.Xn(.34,.5,1.1,6,1,!0),"#ff0000",{p:[0,.55,0]}).add(__dependencies.geometry.we(.36,6,5),"#00ff00",{p:[0,1.42,0]});for(let h of[-1,1])e.add(new __dependencies.vendor.Xn(.1,.13,.85,4,1,!0),"#0000ff",{p:[h*.5,1.35,0],r:[0,0,-h*.25]});let t=__dependencies.geometry.weldGeo(e.build()),i=new __dependencies.vendor.Qs;t.index&&i.setIndex(t.index),i.setAttribute("position",t.attributes.position),i.setAttribute("normal",t.attributes.normal),i.setAttribute("color",t.attributes.color);let s={},r=1,a=null;for(let h of Ln){let f=Av(h.id,Math.random);for(let d=f.length-1;d>0;d--){let v=Math.random()*(d+1)|0;[f[d],f[v]]=[f[v],f[d]]}let p=new Float32Array(f.length*3),g=new Float32Array(f.length*4),ag=new Float32Array(f.length*4);f.forEach((d,v)=>{let ox=d[0]+(Math.random()-.5)*.4,oz=d[2]+(Math.random()-.5)*.4;p[v*3]=ox,p[v*3+1]=d[1],p[v*3+2]=oz;let an=Math.atan2(-ox,-oz),d0=Math.hypot(ox,oz);ag[v*4]=an,ag[v*4+1]=d0,ag[v*4+2]=Math.cos(an),ag[v*4+3]=Math.sin(an);for(let x=0;x<4;x++)g[v*4+x]=Math.random()}),s[h.id]={n:f.length,off:new __dependencies.vendor.li(p,3),rnd:new __dependencies.vendor.li(g,4),geo:new __dependencies.vendor.li(ag,4)}}i.setAttribute("aOff",s.arena.off),i.setAttribute("aR",s.arena.rnd),i.setAttribute("aGeo",s.arena.geo),a=s.arena,i.instanceCount=a.n;let l={uTime:__dependencies.geometry.tt.uTime,uDot:__dependencies.geometry.tt.uDot,uHype:{value:0},uEar:{value:0},uRip:{value:[0,1,2].map(()=>new __dependencies.vendor.U(0,0,-99))},fog:{value:Yi(__dependencies.geometry.Ti)},t0:{value:Yi("#3a0b33")},t1:{value:Yi("#8c1150")},t2:{value:Yi("#c01a55")},t3:{value:Yi("#5b0f45")},hi:{value:Yi("#ff9a2a")}},o=new __dependencies.vendor.sn({uniforms:l,vertexColors:!0,vertexShader:`
      attribute vec3 aOff; attribute vec4 aR; attribute vec4 aGeo; uniform float uTime, uHype, uEar; uniform vec3 uRip[3];
      varying float vL; varying float vFog; varying float vTone; varying vec3 vPart;
      void main(){
        float ang = aGeo.x, d0 = aGeo.y, cs = aGeo.z, sn = aGeo.w;
        float jump = abs(sin(uTime * (2.4 + aR.x * 2.2) + aR.y * 40.0)) * (0.10 + uHype * (0.5 + aR.z));
        if (d0 >= 10.0) { float _sv = sin(ang + uTime * 1.1); if (_sv > 0.0) jump += pow(_sv, 14.0) * 0.9; }
        for (int i = 0; i < 3; i++) { if (uRip[i].z > -10.0) { float t = uTime - uRip[i].z; if (t > 0.0 && t < 5.0) { float d = distance(aOff.xz, uRip[i].xy) - t * 11.0; jump += exp(-d * d * 0.22 - t * 1.1) * 2.6; } } }
        vec3 p = position; float arms = clamp(jump * 1.3 + (aR.w - 0.6) * 1.4, 0.0, 1.0);
        if (color.b > 0.5) { if (uEar > 0.5) { p.x *= 0.42; p.y += 0.72 + 0.12 * arms; } else p.y = mix(0.62, p.y, arms); }
        p *= 0.92 + aR.z * 0.24;
        p.xz = mat2(cs, -sn, sn, cs) * p.xz;
        vec3 n = normal; n.xz = mat2(cs, -sn, sn, cs) * n.xz;
        p += aOff; p.y += jump;
        vL = dot(n, normalize(vec3(0.25, 0.9, 0.35))) + 0.12; vFog = smoothstep(16.0, 46.0, d0); vTone = aR.w; vPart = color;
        gl_Position = projectionMatrix * viewMatrix * vec4(p, 1.0);
      }`,fragmentShader:`
      varying float vL, vFog, vTone; varying vec3 vPart; uniform vec3 fog, t0, t1, t2, t3, hi; uniform float uDot;
      void main(){
        vec3 col = vTone < 0.36 ? t0 : vTone < 0.62 ? t3 : vTone < 0.85 ? t1 : t2;
        if (vPart.r < 0.5) col = mix(col, t2, 0.4);
        vec2 hp = mat2(0.7071, -0.7071, 0.7071, 0.7071) * gl_FragCoord.xy / uDot;
        float r = clamp(vL, 0.0, 1.0) * 0.62;
        col = mix(col, mix(col, hi, 0.5), 1.0 - smoothstep(-0.08, 0.08, length(fract(hp) - 0.5) - r));
        col = mix(col, fog, vFog * 0.82);
        gl_FragColor = vec4(col, 1.0);
        #include <colorspace_fragment>
      }`}),c=new __dependencies.vendor.Je(i,o);c.frustumCulled=!1,c.renderOrder=5,n.add(c);let u=0;return{u:l,setDensity:h=>{r=h,i.instanceCount=Math.floor(a.n*h)},set(h){a=s[h.id],i.setAttribute("aOff",a.off),i.setAttribute("aR",a.rnd),i.setAttribute("aGeo",a.geo),i.instanceCount=Math.floor(a.n*r),l.uEar.value=h.ears?1:0,["fog","t0","t1","t2","t3","hi"].forEach((f,p)=>l[f].value.set(h.crowd[p]))},ripple(h,f){l.uRip.value[u++%3].set(h,f,__dependencies.geometry.tt.uTime.value)}}}

function Cv(n,e,t){n.width=n.height=t;let i=n.getContext("2d"),s=d=>d/(2*Lv)*t,[r,a,l]=e.mat,o=e.id==="azotea";i.fillStyle=r,i.fillRect(0,0,t,t),i.translate(t/2,t/2);let c=(d,v)=>{i.beginPath();for(let x=0;x<6;x++){let M=x*Math.PI/3,S=s(d)/Math.cos(Math.PI/6);i[x?"lineTo":"moveTo"](Math.cos(M)*S,Math.sin(M)*S)}i.closePath(),i.fillStyle=v,i.fill()};o?(i.fillStyle=a,i.fillRect(-t/2,-t/2,t,t),i.fillStyle="#ffe3c4",i.fillRect(s(-5.35),s(-5.2),s(10.7),s(10.4)),i.fillStyle=r,i.fillRect(s(-5.12),s(-4.97),s(10.24),s(9.94))):(c(12,a),c(6.82,"#fffaf0"),c(6.6,r)),i.fillStyle=l;for(let d=-46;d<=46;d++)for(let v=-46;v<=46;v++){let x=(v+(d&1)*.5)*.17,M=d*.147,S=Math.hypot(x,M);if(o&&(Math.abs(x)>5||Math.abs(M)>4.85))continue;let y=.088*Math.min(1,Math.max(0,(6.2-S)/3.4));y>.01&&(i.beginPath(),i.arc(s(x),s(M),s(y),0,7),i.fill())}let u=(d,v,x,M)=>{i.fillStyle=M,i.beginPath(),i.arc(s(d),s(v),s(x),0,7),i.fill()},h=(d,v,x,M,S,y)=>{i.fillStyle=y,i.beginPath(),i.ellipse(s(d),s(v),s(x),s(M),S,0,7),i.fill()},f=(d,v,x)=>{i.strokeStyle=x,i.lineWidth=s(v),i.beginPath(),i.arc(0,0,s(d),0,7),i.stroke()},p=(d,v,x,M,S)=>{i.fillStyle=S,i.font=`400 ${s(x)}px "${v}"`,i.fillText(d,0,s(M))};if(i.textAlign="center",i.textBaseline="alphabetic",e.id==="arena")u(0,0,3.05,__dependencies.geometry.At),f(2.82,.07,__dependencies.geometry.Xe),p("3","Titan One",3.6,.82,__dependencies.geometry.Xe),p("CA\xCDDAS","League Gothic",1.35,2.02,__dependencies.geometry.Xe);else if(e.id==="xochimilco"){for(let d=0;d<2;d++)for(let v=0;v<12;v++){let x=(v+d*.5)/12*6.2832,M=d?1.35:1.75;h(Math.cos(x)*M,Math.sin(x)*M,d?.8:1,.36,x,d?"#ffc213":"#e0246c")}u(0,0,.75,"#ff7417");for(let d=0;d<3;d++){let v=-Math.PI/2+d*2.0944;i.save(),i.rotate(v+Math.PI/2);for(let x=0;x<5;x++){let M=(x-2)*1.35;for(let S=0;S<6;S++)h(M+Math.cos(S*1.047)*.26,-5.95+Math.sin(S*1.047)*.26,.22,.22,0,x%2?"#e0246c":"#ff7417");u(M,-5.95,.16,"#ffc213")}i.restore()}}else if(e.id==="volcan"){f(3.05,.5,"#d8202f"),f(3.5,.16,"#ffc213"),i.strokeStyle="#d8202f",i.lineWidth=s(.13),i.lineCap="round";for(let d=0;d<9;d++){let v=d/9*6.2832+.2;i.beginPath(),i.moveTo(s(Math.cos(v)*3.2),s(Math.sin(v)*3.2));for(let x=1;x<5;x++){let M=v+((x*7+d*3)%5-2)*.05,S=3.2+x*.62;i.lineTo(s(Math.cos(M)*S),s(Math.sin(M)*S))}i.stroke()}}else if(e.id==="nevado"){i.strokeStyle="#1f62ad",i.lineCap="round";for(let d=0;d<6;d++){i.save(),i.rotate(d*Math.PI/3),i.lineWidth=s(.26),i.beginPath(),i.moveTo(0,0),i.lineTo(0,s(-2.9));for(let[v,x]of[[-1.25,.65],[-2.05,.8]])i.moveTo(s(-x),s(v-x*.75)),i.lineTo(0,s(v)),i.lineTo(s(x),s(v-x*.75));i.stroke(),i.restore()}u(0,0,.42,"#d8433f")}else if(e.id==="luna"){u(0,0,2.2,"#3a2a86");let d="#fff3c4";h(.25,.75,1.12,.85,-.15,d),h(-.68,-.18,.62,.52,.2,d),h(-.62,-1.15,.2,.72,.16,d),h(-.12,-1,.2,.7,.55,d),u(1.32,.55,.3,d),h(-.55,1.3,.55,.2,.1,d),h(.75,1.42,.62,.22,-.05,d),u(-.88,-.24,.09,"#3a2a86")}else if(e.id==="panteon"){
let d="#fff6e2",k="#2c1454",P="#ff4b97",T="#19a7a0",O="#ff8a1c",Y="#ffd23a";
u(0,0,4.15,k),u(0,0,3.98,P),u(0,0,3.82,k);
for(let a=0;a<24;a++){let l=a*Math.PI/12;h(Math.cos(l)*3.12,Math.sin(l)*3.12,.66,.34,l,a%2?O:"#f2690d")}
for(let a=0;a<20;a++){let l=a*Math.PI/10+.16;h(Math.cos(l)*2.68,Math.sin(l)*2.68,.5,.27,l,Y)}
u(0,0,2.5,k);
h(0,-.3,1.95,1.72,0,d),h(0,1.15,1.28,.98,0,d);
for(let x of[-.76,.76]){for(let a=0;a<10;a++){let l=a*.6283;u(x+Math.cos(l)*.55,-.22+Math.sin(l)*.55,.17,x<0?P:T)}u(x,-.22,.52,k),u(x,-.22,.2,O),u(x,-.22,.08,Y),u(x*1.95,.55,.2,P),u(x*1.95,.55,.08,Y),u(x*1.35,1.05,.09,T)}
for(let x of[-.14,.14])h(x,.55,.24,.15,x<0?.9:-.9,k);
h(0,.74,.09,.16,0,k);
for(let a=0;a<6;a++){let l=a*1.047;u(Math.cos(l)*.3,-1.38+Math.sin(l)*.3,.19,a%2?P:O)}u(0,-1.38,.2,Y);
for(let x of[-1,1])h(x*.78,-1.2,.3,.11,x*-.5,T),u(x*1.3,-.98,.1,P);
i.strokeStyle=k,i.lineCap="round",i.lineWidth=s(.09),i.beginPath(),i.moveTo(s(-.9),s(1.25)),i.quadraticCurveTo(0,s(1.6),s(.9),s(1.25)),i.stroke();
for(let a=-3;a<=3;a++){let x=a*.25,y=1.43-a*a*.019;i.beginPath(),i.moveTo(s(x),s(y-.17)),i.lineTo(s(x),s(y+.17)),i.stroke()}
u(0,1.86,.09,T)}else{u(0,0,2.9,"#a33622"),u(0,0,1.55,"#ffc213");for(let d=0;d<12;d++)i.save(),i.rotate(d*Math.PI/6),i.fillStyle="#ffc213",i.beginPath(),i.moveTo(s(-.3),s(-1.75)),i.lineTo(s(.3),s(-1.75)),i.lineTo(0,s(-2.6)),i.closePath(),i.fill(),i.restore();u(-.52,-.25,.17,"#3b0f14"),u(.52,-.25,.17,"#3b0f14"),i.strokeStyle="#3b0f14",i.lineWidth=s(.15),i.lineCap="round",i.beginPath(),i.arc(0,s(.1),s(.72),.35,Math.PI-.35),i.stroke()}let g={panteon:["D\xCDA DE MUERTOS","CUIDADO CON LAS TUMBAS"],arena:["LUCHA LIBRE","TRES CA\xCDDAS"],xochimilco:["XOCHIMILCO","CUIDADO CON EL CANAL"],volcan:["NO ASOMARSE AL CR\xC1TER","VOLC\xC1N ACTIVO"],nevado:["PISO RESBALOSO","EL NEVADO"],luna:["EL CONEJO DE LA LUNA","SIN GRAVEDAD"],azotea:["NO TENDER ROPA","SE RENTA CUARTO"]}[e.id];if(i.fillStyle="#fff6e2",i.font=`400 ${s(.92)}px "League Gothic"`,i.textBaseline="middle",i.letterSpacing=s(.06)+"px",o)i.fillText(g[0],0,s(5.98)),i.save(),i.fillText(g[1],0,s(-5.95)),i.restore();else for(let d=0;d<6;d++){i.save(),i.rotate(d*Math.PI/3);let v=d>=2&&d<=4;v&&i.rotate(Math.PI),i.fillText(g[d%2?1:0],0,s(v?-7.42:7.42)),i.restore()}i.letterSpacing="0px"}

function Nv(n,e){let t=new __dependencies.vendor.qa([[0,0],[.985,0],[.996,-.025],[.975,-.4],[.86,-1.05],[0,-1.05]].map(A=>new __dependencies.vendor.he(...A)),6).toNonIndexed();t.computeVertexNormals();let i=t.attributes.normal,s=t.attributes.position,r=!1;for(let A=0;A<s.count;A++)if(s.getY(A)===0&&Math.abs(i.getY(A))>.9){r=i.getY(A)<0;break}if(r){for(let A=0;A<s.count;A+=3){let C=s.getX(A),L=s.getY(A),F=s.getZ(A);s.setXYZ(A,s.getX(A+1),s.getY(A+1),s.getZ(A+1)),s.setXYZ(A+1,C,L,F)}t.computeVertexNormals()}t.deleteAttribute("uv");let a=__dependencies.Nt.length,l=new Float32Array(a*2),o=new Float32Array(a*4);__dependencies.Nt.forEach((A,C)=>{l[C*2]=A.x,l[C*2+1]=A.z,o[C*4+2]=Math.random(),o[C*4+3]=A.ring}),t.setAttribute("aRest",new __dependencies.vendor.li(l,2));let c=new __dependencies.vendor.li(o,4);c.setUsage(__dependencies.vendor.hl),t.setAttribute("aSt",c);let u=()=>{let A=new __dependencies.vendor._i(document.createElement("canvas"));return A.colorSpace=__dependencies.vendor.ln,A.anisotropy=e,A},h=u(),f=u(),p=u();Cv(h.image,Ln[0],2048);let g={value:h},d={value:Yi(__dependencies.geometry.At)},v={value:Yi(__dependencies.geometry.Xe)},M=__dependencies.geometry.Gn({key:"tile",vertexColors:!1,shade:[.5,.33,.5]},A=>{A.uniforms.uMat=g,A.uniforms.uSa=d,A.uniforms.uSb=v,A.vertexShader=A.vertexShader.replace("#include <common>",`#include <common>
attribute vec2 aRest; attribute vec4 aSt; varying vec3 vLoc; varying vec2 vRest; varying vec4 vSt;`).replace("#include <begin_vertex>",`#include <begin_vertex>
vLoc = position; vRest = aRest; vSt = aSt;`),A.fragmentShader=A.fragmentShader.replace("#include <common>",`#include <common>
uniform sampler2D uMat; uniform vec3 uSa, uSb; varying vec3 vLoc; varying vec2 vRest; varying vec4 vSt;`).replace("#include <color_fragment>",`
        vec2 wp = vRest + vLoc.xz;
        if (vLoc.y > -0.03) {
          vec2 a = abs(vLoc.xz); float hx = max(a.x, a.x * 0.5 + a.y * 0.8660254) / 0.8660254;
          diffuseColor.rgb = texture2D(uMat, vec2(wp.x, -wp.y) / ${(2*Lv).toFixed(2)} + 0.5).rgb;
          diffuseColor.rgb = mix(diffuseColor.rgb, diffuseColor.rgb * vec3(0.42, 0.25, 0.3), 0.75 * smoothstep(0.952, 0.968, hx));
          float dmg = vSt.x;
          if (dmg > 0.0) {   // grietas de tinta
            float an = atan(vLoc.z, vLoc.x) + vSt.z * 6.28, rr = length(vLoc.xz);
            float zig = sin(rr * 19.0 + vSt.z * 40.0) * 0.16 + sin(rr * 41.0) * 0.07;
            float k = abs(fract((an + zig) * 0.9549 + 0.5) - 0.5) / 0.9549 * rr;
            float w = 0.06 * dmg * (1.0 - rr * 0.75);
            diffuseColor.rgb = mix(diffuseColor.rgb, vec3(0.012, 0.004, 0.014), step(k, w) + step(rr, 0.1 * dmg));
          }
          if (vSt.y > 0.0) {
            float stripe = step(0.5, fract((wp.x + wp.y) * 0.9 + uTime * 1.5)); float bl = step(0.5, fract(vSt.y * (3.0 + 7.0 * vSt.y)));
            diffuseColor.rgb = mix(vec3(0.68, 0.014, 0.028), vec3(1.0, 0.53, 0.006), stripe * (1.0 - bl * 0.75));
          }
        } else {
          vec3 side = mod(vSt.w, 2.0) > 0.5 ? uSa : uSb;
          diffuseColor.rgb = mix(vec3(0.05, 0.008, 0.05), side, smoothstep(-0.62, -0.58, vLoc.y));
        }`)}),S=new __dependencies.vendor.br(t,M,a);S.receiveShadow=!0,S.frustumCulled=!1,S.instanceMatrix.setUsage(__dependencies.vendor.hl),n.add(S);let y=new __dependencies.vendor.St,w=new __dependencies.vendor.kn,_=new __dependencies.vendor.U,m=new __dependencies.vendor.U,b=new __dependencies.vendor.U(1,1,1),P=new Int8Array(a).fill(-1),R=new Float32Array(a);return{mesh:S,rise:1,set(A,C){let L=A===Ln[0]&&!C?h:C?p:f;if(L!==h){let F=C?1536:2048;L.image.width!==F&&L.dispose(),Cv(L.image,A,F),L.needsUpdate=!0}g.value=L,d.value.set(A.side[0]),v.value.set(A.side[1]),this.dirty=!0,C||p.dispose()},update(A,C){let L=!1,F=!1,B=this.rise<1;B&&(this.rise=Math.min(1,this.rise+C/1.25));for(let X=0;X<a;X++){let k=__dependencies.Nt[X];if(k.state===P[X]&&k.state!==__dependencies.ls&&k.state!==__dependencies.oa&&k.state!==__dependencies.du&&R[X]===k.dmg&&!B&&!this.dirty)continue;P[X]=k.state,R[X]=k.dmg;let H=k.y,q=1;if(w.identity(),B){let J=Math.min(1,Math.max(0,this.rise*2.1-k.ring*.2-o[X*4+2]*.1));H=-16*(1-(1-Math.pow(1-J,3)))+Math.sin(J*Math.PI)*.7,q=J>0?1:0}k.state===__dependencies.ls?H+=Math.sin(A*55+X*9)*.045-.04:k.state===__dependencies.oa?w.setFromAxisAngle(_.set(k.tx,.2,k.tz).normalize(),k.tilt):(k.state===__dependencies.ml||k.state===__dependencies.pu)&&(q=0),y.compose(m.set(k.x,H,k.z),w,b.setScalar(q)),S.setMatrixAt(X,y),L=!0,o[X*4]=k.dmg,o[X*4+1]=k.state===__dependencies.ls?Math.max(.01,Math.min(1,1.15-k.t*.6)):(k.state===__dependencies.oa,0),F=!0}this.dirty=!1,L&&(S.instanceMatrix.needsUpdate=!0),F&&(c.needsUpdate=!0)}}}

function Dv(n){let e=new __dependencies.geometry.Ot,t=[],i=[],s=(y,w)=>{let _=y.index?y.index.count:y.attributes.position.count;for(let m=0;m<_;m++)t.push(w)},r=[__dependencies.geometry.At,__dependencies.geometry.Xe,__dependencies.geometry.Fe],a=[];for(let y=0;y<3;y++){let w=__dependencies.ca[y],_=-w.z,m=w.x,b=Math.atan2(-m,_),P=__dependencies.gl-.1;for(let R=0;R<3;R++){let A=new __dependencies.vendor.Xn(.075,.075,P*2,7,18,!0);A.rotateZ(Math.PI/2),s(A,y),e.add(A,r[R],{p:[w.x*__dependencies.Us,.42+R*.42,w.z*__dependencies.Us],r:[0,b,0]})}for(let R of[-1,1]){let A=w.x*__dependencies.Us+_*P*R,C=w.z*__dependencies.Us+m*P*R,L=__dependencies.geometry.Ge(.15,.19,1.95,10);s(L,-1),e.add(L,__dependencies.geometry.ro,{p:[A,.72,C]}),L=__dependencies.geometry.we(.24,12,8),s(L,-1),e.add(L,__dependencies.geometry.Fe,{p:[A,1.75,C]});for(let F=0;F<3;F++)L=__dependencies.geometry.Ve(.34,.24,.3),s(L,-1),e.add(L,r[F],{p:[A-w.x*.12,.42+F*.42,C-w.z*.12],r:[0,b,0]})}}let l=e.build(),o=l.attributes.position,c=new Float32Array(o.count*2);for(let y=0;y<o.count;y++){let w=t[y];if(c[y*2]=w,w>=0){let _=__dependencies.ca[w];c[y*2+1]=(-o.getX(y)*_.z+o.getZ(y)*_.x)/(__dependencies.gl-.1)}}l.setAttribute("aRope",new __dependencies.vendor.In(c,2));__dependencies.geometry.weldGeo(l);let u={value:[0,1,2].map(()=>new __dependencies.vendor.kt(0,0,0,0))};__dependencies.ca.forEach((y,w)=>{u.value[w].z=y.x,u.value[w].w=y.z});let h=y=>{y.uniforms.uPl=u,y.vertexShader=y.vertexShader.replace("#include <common>",`#include <common>
attribute vec2 aRope; uniform vec4 uPl[3];`).replace(/#include <begin_vertex>|vec3 transformed = [^;]+;/,w=>w+`
      if (aRope.x > -0.5) { vec4 q = uPl[int(aRope.x + 0.5)]; float u = aRope.y, c = clamp(q.y, -0.85, 0.85); float w = u < c ? (u + 1.0) / (c + 1.0) : (1.0 - u) / (1.0 - c); transformed.xz += q.zw * q.x * sin(w * 1.5708); }`)},f=__dependencies.geometry.Gn({key:"rope"},h),p=__dependencies.geometry.wi(.03),g=p.onBeforeCompile;p.onBeforeCompile=y=>{g(y),h(y)},p.customProgramCacheKey=()=>"inkrope";let d=new __dependencies.vendor.Mn,v=new __dependencies.vendor.Je(l,f);v.castShadow=!0,v.receiveShadow=!1,d.add(v,new __dependencies.vendor.Je(l,p)),n.add(d);let x=[0,0,0],M=[0,0,0],S=0;return{group:d,off:!1,have:!0,drop:0,pluck(y,w,_,m){let b=__dependencies.ca[y];x[y]=Math.min(1.5,.35+m*.06),M[y]=0,u.value[y].y=(-w*b.z+_*b.x)/__dependencies.gl},reset(y){this.off=!1,S=0,this.drop=y?1:0,d.position.y=y?18:0,d.rotation.set(0,0,0),d.visible=this.have},update(y,w,_){for(let m=0;m<3;m++)M[m]+=y,x[m]*=Math.exp(-3.6*y),u.value[m].x=x[m]*Math.cos(M[m]*24)+(w?Math.sin(_*60+m)*.05:0);this.drop>0&&(this.drop=Math.max(0,this.drop-y*1.7),d.position.y=18*this.drop*this.drop),this.off&&d.visible&&(S-=20*y,d.position.y+=S*y,d.rotation.x+=y*.14,d.position.y<-22&&(d.visible=!1))}}}

function Uv(n,e){vl[2]=e;let t=__dependencies.geometry.Gn({key:"prop",side:__dependencies.vendor.Un}),i=__dependencies.geometry.wi(.035),s=u=>{let h=new __dependencies.vendor.Je(u,t),f=new __dependencies.vendor.Je(u,i);return h.castShadow=!0,h.add(f),h.visible=!1,n.add(h),h.line=f,h},r=__dependencies.Cr.map(()=>s(vl[0])),a=__dependencies.ir.map(()=>s(QT)),l=__dependencies.Ir.map(()=>s(eE)),o=__dependencies.Fs.map(()=>s(tE)),c=s(nE);return c.scale.setScalar(1.3),{warm(u){for(let h of[...r,...a,...l,...o,c])h.visible=u},update(u,h){for(let f=0;f<r.length;f++){let p=__dependencies.Cr[f],g=r[f];if(g.visible=p.on&&!(p.t>10.5&&Math.sin(p.t*22)>.2),!g.visible)continue;g.geometry!==vl[p.type]&&(g.geometry=g.line.geometry=vl[p.type]);let d=Math.sin(u*4+f)*.08;g.position.set(p.x,p.y+.1+d,p.z),g.rotation.set(.15,u*2.2+f,.2),g.scale.setScalar(p.type===2?.95:1.12)}for(let f=0;f<a.length;f++){let p=__dependencies.ir[f],g=a[f];if(g.visible=p.on,!p.on)continue;let d=p.px+(p.x-p.px)*h,v=p.py+(p.y-p.py)*h,x=p.pz+(p.z-p.pz)*h,M=Math.max(0,1-p.fuse/4),S=1+Math.sin(u*(8+M*M*34))*.11*M;g.position.set(d,v+.12,x),g.rotation.set(-.35+p.vz*.04,Math.sin(u*1.5)*.4,-d*.9),g.scale.setScalar(1.12*S)}for(let f=0;f<l.length;f++){let p=__dependencies.Ir[f],g=l[f];g.visible=p.on,p.on&&(g.position.set(p.x,p.y,p.z),g.rotation.set(u*9,u*5,0))}for(let f=0;f<o.length;f++){let p=__dependencies.Fs[f],g=o[f];g.visible=p.on,p.on&&(g.position.set(p.x,p.y+.4,p.z),g.rotation.set(u*5+f,u*3,0))}c.visible=__dependencies.Zt.on,__dependencies.Zt.on&&(c.position.set(__dependencies.Zt.x,__dependencies.Zt.y+.3+Math.sin(u*4)*.1,__dependencies.Zt.z),c.rotation.set(-.62,Math.sin(u*2.2)*.45,Math.sin(u*3.1)*.08))}}}

function Fv(n){let e=new __dependencies.vendor.eu(16777215,3.5);e.position.set(5,19,11.5),e.castShadow=!0,e.shadow.mapSize.set(1024,1024);let t=e.shadow.camera;return t.left=t.bottom=-11.5,t.right=t.top=11.5,t.near=4,t.far=40,e.shadow.bias=-.0012,e.shadow.normalBias=.03,n.add(e,e.target),e}

export const __bindings = {
  get Dv() { return Dv; },
  set Dv(value) { Dv = value; },
  get Fv() { return Fv; },
  set Fv(value) { Fv = value; },
  get Iv() { return Iv; },
  set Iv(value) { Iv = value; },
  get Ln() { return Ln; },
  set Ln(value) { Ln = value; },
  get Nv() { return Nv; },
  set Nv(value) { Nv = value; },
  get Pv() { return Pv; },
  set Pv(value) { Pv = value; },
  get Rv() { return Rv; },
  set Rv(value) { Rv = value; },
  get Uv() { return Uv; },
  set Uv(value) { Uv = value; },
};

export function initializeScenarios(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  _u = (n,e)=>Math.max(Math.abs(n),Math.abs(e),Math.abs(n+e));
  YT = Math.sqrt(3);
  $T = n=>YT*(n.q+n.r/2);
  ZT = n=>[Math.PI/2,Math.PI*7/6,-Math.PI/6].some(e=>n.x*Math.cos(e)+n.z*Math.sin(e)>0&&Math.abs(-n.x*Math.sin(e)+n.z*Math.cos(e))<.95);
  JT = n=>_u(n.q,n.r)===2&&[[1,-2],[1,1],[-2,1]].some(([e,t])=>n.q===e&&n.r===t);
  Ln = [{id:"arena",card:"LA ARENA",at:"en la Arena",rule:"El ring de siempre: tres cuerdas que rebotan y tres orillas abiertas.",sim:{ropes:!0,mask:null},sky:["#ffc213","#ff7417","#e31266"],crowd:["#ff7417","#3a0b33","#8c1150","#c01a55","#5b0f45","#ff9a2a"],mat:["#f6ead0","#0c6f7c","#ffd253"],side:["#d8202f","#f6ead0"],bpm:0,key:0},{id:"xochimilco",card:"LA TRAJINERA",at:"en Xochimilco",rule:"Chinampas separadas por canales: crucen por los puentes o brinquen.",sim:{ropes:!0,mask:n=>_u(n.q,n.r)<=1||JT(n)||_u(n.q,n.r)>2&&!ZT(n)},sky:["#ff8fa8","#ffc58a","#17a08f"],crowd:["#ffb08a","#0b4a4a","#0f6b5c","#e0447c","#12555f","#ffd27a"],mat:["#eef2c2","#c81e6a","#a9d95e"],side:["#8a4b1f","#5e2f16"],ground:[1,"#0fa3a0","#0a7f8a","#b8fff0"],bpm:4,key:2},{id:"volcan",card:"EL VOLC\xC1N",at:"en el Volc\xE1n",rule:"Hay un cr\xE1ter en medio y llueven rocas: qu\xEDtense de las marcas rojas.",sim:{ropes:!0,rocks:1,mask:n=>_u(n.q,n.r)>1},sky:["#2a0a2c","#a3152f","#ff7a1c"],crowd:["#b3202c","#1d0716","#3d0c22","#5f1326","#2a0a1e","#ff7a2a"],mat:["#e7c3ae","#6d1026","#ff8648"],side:["#6d1026","#3a0d22"],ground:[2,"#2b0a1e","#ff5a14","#ffd23a"],bpm:8,key:-2},{id:"nevado",card:"EL NEVADO",at:"en el Nevado",rule:"La lona est\xE1 congelada: todos se resbalan y cuesta frenar.",sim:{ropes:!0,ice:.8,mask:null},sky:["#58b7e8","#c4ecfb","#ffffff"],crowd:["#d5f1fc","#1c3f7a","#2f62a8","#d8433f","#274d8f","#ffffff"],mat:["#f2fbff","#1f62ad","#a6dcf4"],side:["#8ed1ef","#3d8fc9"],ground:[3,"#ffffff","#d3ecf8","#a9d8ee"],bpm:0,key:3},{id:"luna",card:"LA LUNA",at:"en la Luna",rule:"Casi no hay gravedad: saltos alt\xEDsimos, ca\xEDdas lentas y nada de cuerdas.",sim:{ropes:!1,g:11.5,jump:7.9,push:.97,mask:n=>!(_u(n.q,n.r)===5&&[n.q,n.r,n.q+n.r].includes(0))&&![[-1,2],[2,-1],[-1,-1]].some(([e,t])=>n.q===e&&n.r===t)},sky:["#0e0828","#2b1a66","#6b49c4"],crowd:["#4a35a0","#8f8bc4","#c9c6ea","#f1efff","#a9a5d8","#ffffff"],ears:!0,stars:1,mat:["#e6e6f7","#3a2a86","#bcbfe9"],side:["#8a86c4","#4b3f94"],ground:[4,"#8d89c9","#5f58a8","#bab7e8"],bpm:-8,key:-5},{id:"azotea",card:"LA AZOTEA",at:"en la Azotea",rule:"Pega el viento: cuando sople, corran en contra o los saca volando.",sim:{ropes:!1,wind:3.1,mask:n=>Math.abs(n.r)<=4&&Math.abs($T(n))<6.2},sky:["#5a3aa6","#ff7a6b","#ffc86b"],crowd:["#ff8a70","#2a1050","#7a1f62","#e0486a","#46176a","#ffcf6b"],mat:["#f0a273","#a33622","#e27f4f"],side:["#a33622","#6d1f22"],ground:[5,"#3a1a5c","#2a1046","#ffcf6b"],bpm:2,key:5},{id:"panteon",card:"EL PANTE\xD3N",at:"en el Pante\xF3n",rule:"Tumbas abiertas y calacas que empujan: brinquen los huecos y embistan a los muertos.",sim:{ropes:!0,skel:1,mask:n=>![[3,0],[2,1],[-3,3],[-2,3],[0,-3],[-1,-2]].some(([e,t])=>n.q===e&&n.r===t)},sky:["#160a36","#5a2470","#ff8a3c"],crowd:["#3a1a5c","#ff7a2a","#ffd24a","#c23a7a","#2a1048","#f6ead0"],stars:1,mat:["#2c1454","#ff8a1c","#ffd253"],side:["#7a2c6a","#2a1046"],ground:[6,"#1f0f3d","#42246b","#ff8a1c"],bpm:6,key:1},];
  dn = -13;
  jT = n=>()=>(n=Math.imul(n^n>>>15,2246822507)+2654435769|0,((n^n>>>13)>>>0)/4294967296);
  ao = (n,e,t,i,s)=>{for(let r=0;r<n;r++){let a=(r+i()*.8)/n*6.2832,l=e+i()*(t-e),o=Math.cos(a)*l,c=Math.sin(a)*l;c<15&&s(o,c,a,l,r)}};
  Ev = {xochimilco(n,e){let t=[["#d8202f",__dependencies.geometry.Fe],["#2a4be0","#ff4b97"],["#ff7417","#17a34f"],["#8b35d9",__dependencies.geometry.Fe],["#17a34f","#ff4b97"],["#ff4b97","#2a4be0"]];[[-17,-9,.5],[16.5,-11,2.5],[-3,-21,.12],[-20,4,-.5],[20.5,3,3.6],[12,-26,2.9],[-15,-27,.3],[27,-14,2.2],[-29,-13,.8]].forEach(([s,r,a],l)=>{let o=new __dependencies.geometry.Ot,[c,u]=t[l%6];o.add(__dependencies.geometry.Ve(7,.8,2.7),c,{p:[0,.4,0]}).add(__dependencies.geometry.Ve(7.1,.22,2.9),u,{p:[0,.85,0]}).add(__dependencies.geometry.Ve(1.9,.6,2.2),c,{p:[4.1,.75,0],r:[0,0,.42]});for(let h of[-2.4,0,2.4])for(let f of[-1,1])o.add(__dependencies.geometry.Ge(.09,.09,2.1,6),__dependencies.geometry.Xe,{p:[h,1.9,f*1.2]});o.add(new __dependencies.vendor.Xn(1.55,1.55,5.6,12,1,!1,0,Math.PI),u,{p:[-.1,2.75,0],r:[Math.PI/2,0,Math.PI/2],s:[1,1,.75]}),o.add(__dependencies.geometry.Ge(1.5,1.5,.22,18),__dependencies.geometry.Xe,{p:[2.95,3.1,0],r:[0,0,Math.PI/2]}).add(__dependencies.geometry.Ge(.85,.85,.3,12),c,{p:[2.95,3.1,0],r:[0,0,Math.PI/2]});for(let h=0;h<14;h++){let f=h/14*6.283;o.add(__dependencies.geometry.we(.33,7,5),[__dependencies.geometry.Fe,"#ff4b97","#ff7417",__dependencies.geometry.Xe][h%4],{p:[3.05,3.1+Math.sin(f)*1.55,Math.cos(f)*1.55]})}n.put(o.build(),{p:[s,dn,r],r:[0,a,0],s:1.25})}),ao(26,30,43,e,(s,r)=>{let a=9+e()*6;n.add(__dependencies.geometry.Ge(.3,.45,3,6),"#6b3a22",{p:[s,dn+1.5,r]}).add(__dependencies.geometry.fn(1.6,a,7),e()<.5?"#1d8a4a":"#0f6f4e",{p:[s,dn+2+a/2,r]})}),ao(34,10,27,e,(s,r)=>{n.add(__dependencies.geometry.Ge(.9,.9,.12,9),"#2fae5a",{p:[s,dn+.08,r]}),e()<.6&&n.add(__dependencies.geometry.we(.38,7,5),e()<.5?"#ff4b97":__dependencies.geometry.Xe,{p:[s+.2,dn+.4,r]})})},volcan(n,e){let t=(f,p,g,d,v)=>n.add(__dependencies.geometry.so([[g,0],[g*.62,d*.34],[g*.36,d*.68],[g*.2,d],[g*.13,d*.94],[0,d*.9]],11),v,{p:[f,dn,p]});t(-34,-60,22,14,"#4a1130"),t(38,-62,26,15,"#4a1130");let i=30,s=23,r=-56;t(0,r,i,s,"#6b1b3f"),n.add(__dependencies.geometry.Ge(i*.19,i*.15,1.2,11),"#ffd23a",{p:[0,dn+s*.985,r]});let a=[[.2,1],[.27,.84],[.36,.68],[.48,.51],[.62,.34],[.8,.17],[1,0]],l=new __dependencies.vendor.St,o=new __dependencies.vendor.as,c=new __dependencies.vendor.U,u=new __dependencies.vendor.U,h=new __dependencies.vendor.U(0,1,0);[[.42,4],[.95,6],[1.5,5],[2.05,6],[2.65,4]].forEach(([f,p],g)=>{for(let d=0;d<p;d++){let v=(M,S)=>{let y=f+Math.sin(S*1.9+g*2)*.09;return M.set(Math.cos(y)*i*a[S][0]*1.02,dn+s*a[S][1]+.2,r+Math.sin(y)*i*a[S][0]*1.02)};v(c,d),v(u,d+1),o.setFromRotationMatrix(l.lookAt(c,u,h));let x=1.5+d*.32;n.add(__dependencies.geometry.Ve(x,.7,c.distanceTo(u)+.7),"#ff5a14",{p:c.clone().lerp(u,.5).toArray(),r:[o.x,o.y,o.z]}).add(__dependencies.geometry.Ve(x*.4,1,c.distanceTo(u)+.5),"#ffd23a",{p:c.clone().lerp(u,.5).toArray(),r:[o.x,o.y,o.z]})}});for(let[f,p,g]of[[-1,12.5,3.4],[3,15.5,4.6],[-2,19.5,5.8],[5,24,6.6]])n.add(__dependencies.geometry.we(1,9,7),"#8a2a4a",{p:[f,p,r-2],s:[g,g*.7,g*.6]});ao(30,13.5,25,e,(f,p)=>{let g=4+e()*6.5,d=1.2+e()*1.3;n.add(__dependencies.geometry.fn(d,g,5),e()<.5?"#5a1534":"#431026",{p:[f,dn+g/2,p],r:[(e()-.5)*.3,e()*3,(e()-.5)*.3]}).add(__dependencies.geometry.fn(d*.6,g*.45,5),"#ff5a14",{p:[f+d*.7,dn+g*.18,p+.6]})})},nevado(n,e){let t=(i,s,r,a)=>{n.add(__dependencies.geometry.fn(r,a,6),"#4f8fc7",{p:[i,dn+a/2,s],r:[0,i,0]}).add(__dependencies.geometry.fn(r*.56,a*.56,6),"#ffffff",{p:[i,dn+a*.735,s],r:[0,i,0]})};t(-7,-60,31,23.5),t(24,-58,24,17.5),t(-38,-54,23,17),t(50,-46,20,14),ao(52,14,40,e,(i,s)=>{let r=.9+e()*.9;n.add(__dependencies.geometry.Ge(.25*r,.3*r,1.2*r,5),"#6b3f2a",{p:[i,dn+.6*r,s]});for(let a=0;a<3;a++)n.add(__dependencies.geometry.fn((1.7-a*.42)*r,1.9*r,7),"#1f7a5c",{p:[i,dn+(1.8+a*1.15)*r,s]}).add(__dependencies.geometry.fn((1.15-a*.3)*r,1.05*r,7),"#ffffff",{p:[i,dn+(2.28+a*1.15)*r,s]})}),ao(12,12.5,16,e,(i,s)=>{for(let r=0;r<3;r++)n.add(__dependencies.geometry.fn(.5,2.6+e()*2,5),r%2?"#bfeaff":"#7fcdf0",{p:[i+r*.7-.7,dn+1.2,s],r:[0,0,(r-1)*-.35]})})},luna(n,e){let t=[13,3.5,-74];n.add(__dependencies.geometry.we(9,24,16),"#2f7fe0",{p:t});for(let[s,r,a]of[[.2,.3,4.6],[-.7,-.2,3.8],[.6,-.5,3.6],[-.3,.9,3]])n.add(__dependencies.geometry.we(1,10,7),"#2fae5a",{p:[t[0]+Math.sin(s)*Math.cos(r)*8.2,t[1]+Math.sin(r)*8.2,t[2]+Math.cos(s)*Math.cos(r)*8.2],s:[a*.8,a*.6,1.6]});ao(15,14,36,e,(s,r)=>{let a=1.6+e()*2.6;n.add(new __dependencies.vendor.Xa(a,a*.24,6,16),"#c3c0ec",{p:[s,dn+.1,r],r:[Math.PI/2,0,0]}).add(__dependencies.geometry.Ge(a*.95,a*.95,.12,14),"#4d4696",{p:[s,dn+.08,r]})}),ao(9,42,52,e,(s,r)=>{let a=5+e()*5;n.add(__dependencies.geometry.we(1,9,6),"#7a74bb",{p:[s,dn,r],s:[a*1.5,a,a]})});let i=new __dependencies.geometry.Ot;i.add(__dependencies.geometry.Ge(.12,.12,5,6),__dependencies.geometry.Xe,{p:[0,2.5,0]}).add(__dependencies.geometry.Ve(.95,1.7,.08),"#17a34f",{p:[.55,4,0]}).add(__dependencies.geometry.Ve(.95,1.7,.08),__dependencies.geometry.Xe,{p:[1.5,4,0]}).add(__dependencies.geometry.Ve(.95,1.7,.08),__dependencies.geometry.At,{p:[2.45,4,0]}).add(__dependencies.geometry.Ge(.24,.24,.12,8),"#a5642a",{p:[1.5,4,0],r:[Math.PI/2,0,0]}),n.put(i.build(),{p:[15,dn,-13],s:1.6})},panteon(n,e){
n.add(__dependencies.geometry.Ve(9,6,3),"#e27f4f",{p:[0,dn+3,-31]}).add(__dependencies.geometry.fn(6.6,3,4),"#a33622",{p:[0,dn+7.5,-31],r:[0,.785,0]}).add(__dependencies.geometry.Ve(1.8,3,.2),"#2a1046",{p:[0,dn+1.5,-29.4]}).add(__dependencies.geometry.we(.8,10,8),"#ffd253",{p:[0,dn+4.6,-29.5],s:[1,1,.2]});
for(let x of[-6,6]){n.add(__dependencies.geometry.Ve(3,9,3),"#f0a273",{p:[x,dn+4.5,-31]}).add(__dependencies.geometry.we(1.7,10,8),"#19a7a0",{p:[x,dn+9,-31]}).add(__dependencies.geometry.Ve(.15,1.4,.15),"#ffd253",{p:[x,dn+11.2,-31]}).add(__dependencies.geometry.Ve(.8,.15,.15),"#ffd253",{p:[x,dn+11.3,-31]}).add(__dependencies.geometry.Ve(1,1.8,.2),"#ffd253",{p:[x,dn+6,-29.4]})}
for(let i=0;i<16;i++){let x=(i<8?-1:1)*(19+(i%4)*2.6),z=-24+(i%8)*4.6,h=4+e()*3;n.add(__dependencies.geometry.Ge(.2,.3,1.2,6),"#3b2416",{p:[x,dn+.6,z]}).add(__dependencies.geometry.fn(1,h,8),"#14543f",{p:[x,dn+1+h/2,z]})}
[[12,1.3,"#ff4b97"],[9,2.6,"#19a7a0"],[6,3.9,"#7b3fc4"]].forEach(([w,y,col],j)=>{n.add(__dependencies.geometry.Ve(w,1.3,1.6),col,{p:[0,dn+y-.65,-21-j*1.5]});for(let x=-w/2+.6;x<w/2;x+=1.2)n.add(__dependencies.geometry.Ge(.12,.14,.7,5),"#fff3c4",{p:[x,dn+y+.35,-20.4-j*1.5]}).add(__dependencies.geometry.we(.2,5,4),"#ffb02a",{p:[x,dn+y+.85,-20.4-j*1.5]}).add(__dependencies.geometry.we(.34,6,5),"#ff8a1c",{p:[x+.6,dn+y+.2,-20.4-j*1.5]})});
n.add(new __dependencies.vendor.Xa(5,.55,6,22,Math.PI),"#ff8a1c",{p:[0,dn+3.6,-24]}).add(__dependencies.geometry.Ve(2,2.4,.2),"#ffd253",{p:[0,dn+5.2,-24.3]}).add(__dependencies.geometry.we(.7,10,8),"#fff6e2",{p:[0,dn+5.3,-24]});
for(let x of[-1,1])for(let j=0;j<4;j++)for(let k=0;k<3;k++){let X=x*(20+k*4.2),Z=-12+j*6.8;n.add(__dependencies.geometry.Ve(1.5,1.7,.4),k%2?"#9a86bd":"#7d68a6",{p:[X,dn+.85,Z]}).add(__dependencies.geometry.Ge(.75,.75,.4,12),"#b6a6d0",{p:[X,dn+1.7,Z],r:[1.571,0,0]}).add(__dependencies.geometry.Ve(1.5,.25,2.4),"#ff8a1c",{p:[X,dn+.13,Z+1.4]}).add(__dependencies.geometry.we(.2,5,4),"#ffb02a",{p:[X+1,dn+.5,Z+1]})}
n.add(__dependencies.geometry.we(4,18,12),"#fff0b8",{p:[-24,dn+12,-44],s:[1,1,.2]});
n.add(new __dependencies.vendor.Xa(11,.85,6,18,Math.PI),"#ff8a1c",{p:[0,dn-1,-48]}).add(new __dependencies.vendor.Xa(9.2,.4,6,18,Math.PI),"#ffd253",{p:[0,dn-1,-48]});
for(let[f,p,g] of[[-15,-15,15],[-19,-19,19]]){
for(let d of[-1,1])n.add(__dependencies.geometry.Ge(.1,.13,4.8,5),__dependencies.geometry.gt,{p:[f+d*g/2,dn+2.4,p]});
n.add(__dependencies.geometry.Ve(g,.07,.07),__dependencies.geometry.Xe,{p:[f,dn+4.7,p]});
for(let d=0;d<Math.round(g/.95);d++)n.add(__dependencies.geometry.Ve(.72,1+e()*.22,.05),["#ff4b97",__dependencies.geometry.Fe,"#17a34f","#4fc3f0",__dependencies.geometry.At,__dependencies.geometry.Xe][d%6],{p:[f-g/2+.6+d*.95,dn+4.1,p]});
}
for(let[s,r] of[[-13.5,-2],[13.5,-4]]){
n.add(__dependencies.geometry.Ge(.34,.46,5.6,6),"#1f7a4c",{p:[s,dn+2.8,r]});
for(let a=0;a<10;a++){let l=a*.6283;n.add(__dependencies.geometry.we(.62,6,5),a%2?"#ff8a1c":"#ffd23a",{p:[s+Math.cos(l)*.95,dn+5.7,r+Math.sin(l)*.95]})}
n.add(__dependencies.geometry.we(.5,8,6),"#ff5a14",{p:[s,dn+5.8,r]});
}
ao(34,14,19.5,e,(s,r)=>{
let a=.85+e()*.45;
if(e()<.45){n.add(__dependencies.geometry.Ve(1.7*a,1.9*a,.36*a),"#6b5a8a",{p:[s,dn+.95*a,r],r:[0,(e()-.5)*.5,0]}).add(__dependencies.geometry.Ge(.85*a,.85*a,.38*a,12),"#b6a6d0",{p:[s,dn+1.9*a,r]}).add(__dependencies.geometry.Ve(1.5*a,.3*a,1.1*a),"#3a1a5c",{p:[s,dn+.15*a,r]})}
else{n.add(__dependencies.geometry.Ve(.32*a,2.3*a,.32*a),"#e8d9c0",{p:[s,dn+1.15*a,r]}).add(__dependencies.geometry.Ve(1.35*a,.32*a,.32*a),"#e8d9c0",{p:[s,dn+1.7*a,r]}).add(__dependencies.geometry.Ve(.95*a,.34*a,.95*a),"#5a3a78",{p:[s,dn+.17*a,r]})}
for(let l=0;l<3;l++)n.add(__dependencies.geometry.we(.22*a,6,5),["#ff8a1c","#ffd23a","#ff5a14"][l],{p:[s+(e()-.5)*2.4*a,dn+.3*a,r+(e()-.5)*1.4]});
if(e()<.35){let l=s+(e()-.5)*1.6;n.add(__dependencies.geometry.Ge(.14,.17,.6,6),"#fff3c4",{p:[l,dn+.3,r+.7]}).add(__dependencies.geometry.we(.2,6,5),"#ffb02a",{p:[l,dn+.75,r+.7]})}
});
ao(46,11.5,20,e,(s,r)=>{
n.add(__dependencies.geometry.Ge(.3,.38,.5,6),"#1f7a4c",{p:[s,dn+.25,r]});
for(let a=0;a<6;a++){let l=a*1.047;n.add(__dependencies.geometry.we(.28,6,5),a%2?"#ff8a1c":"#ffd23a",{p:[s+Math.cos(l)*.42,dn+.62,r+Math.sin(l)*.42]})}
n.add(__dependencies.geometry.we(.22,6,5),"#ff5a14",{p:[s,dn+.68,r]});
});
ao(18,12,18,e,(s,r)=>{for(let a=0;a<3;a++){let l=(e()-.5)*1.8,c=dn+.36+e()*.2;n.add(__dependencies.geometry.Ge(.15,.19,.7,6),"#fff3c4",{p:[s+l,c,r+l*.6]}).add(__dependencies.geometry.we(.2,6,5),"#ffb02a",{p:[s+l,c+.5,r+l*.6]})}})
},azotea(n,e){let t=["#e2557a","#f0a03c","#2aa7a0","#7b5bd6","#e8734a","#f6d9a8","#4d7fe0"],i=["#b5402c","#c9584a","#8f3a5e","#a34a2a"],s=(r,a,l,o)=>n.add(__dependencies.geometry.Ge(.95*o,.95*o,1.9*o,12),"#2b2036",{p:[r,a+1.5*o,l]}).add(__dependencies.geometry.fn(.98*o,.6*o,12),"#463652",{p:[r,a+2.75*o,l]}).add(__dependencies.geometry.Ve(1.9*o,.55*o,1.9*o),"#d9c7a8",{p:[r,a+.28*o,l]});for(let r=-5;r<=5;r++)for(let a=-6;a<=1;a++){let l=r*8.6+(a&1)*1.6,o=a*8.2+1;if(Math.abs(l)<9.5&&o>-10)continue;let c=Math.max(0,-o-12),u=2.5+e()*5+c*.13,h=6.1+e()*1.1,f=5.7+e(),p=dn+u,g=t[e()*7|0];n.add(__dependencies.geometry.Ve(h,u,f),g,{p:[l,dn+u/2,o]}).add(__dependencies.geometry.Ve(h+.35,.4,f+.35),i[e()*4|0],{p:[l,p+.1,o]});for(let v=0;v<3;v++)for(let x=0;x<Math.min(3,u/2.1-.4);x++)n.add(__dependencies.geometry.Ve(1.05,1.15,.1),e()<.62?"#ffd76a":"#3a1f55",{p:[l+(v-1)*1.9,p-1.4-x*2,o+f/2+.03]});let d=e();if(d<.5)s(l+(e()-.5)*3,p+.3,o-.8,.8+e()*.35);else if(d<.78){for(let v of[-1,1])n.add(__dependencies.geometry.Ge(.07,.07,2.4,5),__dependencies.geometry.gt,{p:[l+v*2.4,p+1.4,o]});n.add(__dependencies.geometry.Ve(4.8,.05,.05),__dependencies.geometry.Xe,{p:[l,p+2.4,o]});for(let v=0;v<5;v++)n.add(__dependencies.geometry.Ve(.72,1+e()*.5,.06),[__dependencies.geometry.Xe,"#ff4b97",__dependencies.geometry.Fe,"#4fc3f0","#17a34f"][(v+r+9)%5],{p:[l-1.8+v*.9,p+1.75,o]})}else{n.add(__dependencies.geometry.Ge(.06,.06,3.4,5),__dependencies.geometry.gt,{p:[l,p+1.9,o]});for(let v=0;v<3;v++)n.add(__dependencies.geometry.Ve(1.7-v*.4,.07,.07),__dependencies.geometry.gt,{p:[l,p+2.3+v*.5,o]})}}for(let[r,a,l]of[[-15,.5,30],[-24,3.5,40]]){let o=l*1.05;for(let c=0;c<l;c++){let u=c/(l-1)*2-1,h=Math.cos(u*9.42)*.55;n.add(__dependencies.geometry.Ve(.82,1.05,.05),["#ff4b97",__dependencies.geometry.Fe,"#17a34f","#4fc3f0",__dependencies.geometry.At,__dependencies.geometry.Xe][c%6],{p:[u*o/2,a+h,r],r:[0,0,Math.sin(u*9.42)*.25]})}}}};
  Yi = n=>new __dependencies.vendor.rt(n);
  KT = new __dependencies.vendor.jn(2,2);
  Lv = 10.2;
  hC = Math.sqrt(3);
  vl = [];
  {let n=new __dependencies.geometry.Ot;n.add(__dependencies.geometry.Hi([[0,.42,0],[.12,.16,0],[.1,-.2,0],[-.22,-.55,0]],.24,.02,12,10),__dependencies.geometry.At).add(__dependencies.geometry.we(.235,12,8),__dependencies.geometry.At,{p:[0,.42,0],s:[1,.7,1]}).add(__dependencies.geometry.fn(.22,.14,7),"#1c8a3a",{p:[0,.57,0]}).add(__dependencies.geometry.Hi([[0,.55,0],[0,.75,0],[.14,.86,0]],.05,.035),"#1c8a3a"),vl.push(n.build()),n=new __dependencies.geometry.Ot,n.add(__dependencies.geometry.ua(.32,.42,12),"#f2dfa4",{s:[1,1,.8]}).add(__dependencies.geometry.fn(.24,.42,9),"#e2c574",{p:[0,.66,0],r:[Math.PI,0,0]}).add(__dependencies.geometry.fn(.24,.42,9),"#e2c574",{p:[0,-.66,0]}).add(__dependencies.geometry.Ge(.16,.16,.09,10),"#17a34f",{p:[0,.47,0]}).add(__dependencies.geometry.Ge(.16,.16,.09,10),"#17a34f",{p:[0,-.47,0]});for(let e=0;e<5;e++)n.add(__dependencies.geometry.ua(.022,.5,5),"#c79f45",{p:[Math.sin(e*1.25)*.33,0,Math.cos(e*1.25)*.265]});vl.push(n.build())}
  QT = (()=>{let n=new __dependencies.geometry.Ot,e=["#ff4b97",__dependencies.geometry.Fe,"#17a34f","#2a4be0",__dependencies.geometry.Ti,"#8a2be2",__dependencies.geometry.At];n.add(__dependencies.geometry.we(.44,16,12),__dependencies.geometry.At).add(__dependencies.geometry.Ge(.45,.45,.09,16),__dependencies.geometry.Fe,{p:[0,.05,0]}).add(__dependencies.geometry.Ge(.42,.42,.08,16),"#17a34f",{p:[0,.18,0]}).add(__dependencies.geometry.Ge(.42,.42,.08,16),"#2a4be0",{p:[0,-.12,0]});let t=new __dependencies.vendor.kn,i=new __dependencies.vendor.U(0,1,0);for(let s=0;s<7;s++){let r=s/7*6.283,a=new __dependencies.vendor.U(Math.cos(r),Math.sin(r),0);t.setFromUnitVectors(i,a);for(let l=0;l<3;l++)n.add(__dependencies.geometry.fn(.2-l*.055,.24,9),l===1?__dependencies.geometry.Xe:e[s],{p:[a.x*(.46+l*.15),a.y*(.46+l*.15),0],quat:t});n.add(__dependencies.geometry.we(.05,6,5),__dependencies.geometry.Fe,{p:[a.x*.94,a.y*.94,0]})}return n.build()})();
  eE = new __dependencies.geometry.Ot().add(__dependencies.geometry.we(.32,14,10),__dependencies.geometry.At,{s:[1,.86,1]}).add(__dependencies.geometry.fn(.2,.08,5),"#1c8a3a",{p:[0,.28,0]}).build();
  tE = new __dependencies.geometry.Ot().add(new __dependencies.vendor.Va(.75,0),"#3a1022").add(new __dependencies.vendor.Va(.6,0),"#ff5a14",{p:[.16,-.24,.12]}).add(new __dependencies.vendor.Va(.4,0),"#ffc213",{p:[-.18,-.42,-.1]}).build();
  nm = new __dependencies.geometry.Ot;
  for(let n=-3;n<=3;n++)n&&nm.add(__dependencies.geometry.Ve(.5,.46,.13),"#a3152f",{p:[n*.44,0,-Math.abs(n)*Math.abs(n)*.05],r:[0,n*.2,0]});
  for(let n of[-1,1])nm.add(__dependencies.geometry.Ge(.3,.3,.14,14),__dependencies.geometry.Fe,{p:[n*.84,0,.02],r:[Math.PI/2,0,-n*.36]}).add(__dependencies.geometry.Ge(.13,.13,.2,10),__dependencies.geometry.Xe,{p:[n*.86,0,.05],r:[Math.PI/2,0,-n*.36]});
  nE = nm.add(__dependencies.geometry.Ge(.6,.6,.2,8),__dependencies.geometry.Fe,{p:[0,0,.08],r:[Math.PI/2,0,0]}).add(__dependencies.geometry.Ge(.42,.42,.26,18),__dependencies.geometry.Xe,{p:[0,0,.09],r:[Math.PI/2,0,0]}).add(__dependencies.geometry.Ge(.27,.27,.34,14),__dependencies.geometry.At,{p:[0,0,.09],r:[Math.PI/2,0,0]}).build();
}
