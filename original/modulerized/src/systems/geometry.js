/**
 * Extracted geometry system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let tt;
let qT;
let XT;
let q5;
let wd;
let Mv;
let vu;
let Sv;
let wv;
let Tv;
let weldGeo;
let Ot;
let we;
let Ge;
let fn;
let Ve;
let ua;
let so;
let gt;
let Xe;
let Fe;
let Ti;
let yu;
let ro;
let At;
let _t;

function Gn(n={},e){let{shade:t=[.42,.25,.44],key:i="",...s}=n,r=new __dependencies.vendor.Jc({vertexColors:!0,...s});return r.onBeforeCompile=a=>{a.uniforms.uDot=tt.uDot,a.uniforms.uTime=tt.uTime,a.uniforms.uShade={value:new __dependencies.vendor.U(...t)},a.fragmentShader=a.fragmentShader.replace("#include <common>",`#include <common>
uniform float uDot; uniform float uTime; uniform vec3 uShade;`).replace(/vec3 outgoingLight = [^;]+;/,qT),e?.(a)},r.customProgramCacheKey=()=>"cartel-"+i,r}

function wi(n,e=1903391){let t=new __dependencies.vendor.zi({color:e,side:__dependencies.vendor.Hn});return t.onBeforeCompile=i=>{i.uniforms.uW={value:n},i.vertexShader=i.vertexShader.replace("#include <common>",`#include <common>
uniform float uW;`).replace("#include <begin_vertex>","vec3 transformed = position + normalize(normal) * uW;")},t.customProgramCacheKey=()=>"ink",t}

function xu(n,e=!1){let t=n[0].index!==null,i=new Set(Object.keys(n[0].attributes)),s=new Set(Object.keys(n[0].morphAttributes)),r={},a={},l=n[0].morphTargetsRelative,o=new __dependencies.vendor.Sn;o.morphTargetsRelative=l;let c=0;for(let u=0;u<n.length;++u){let h=n[u],f=0,p=0;if(t!==(h.index!==null))return console.error("THREE.BufferGeometryUtils: .mergeGeometries() failed with geometry at index "+u+". All geometries must have compatible attributes; make sure index attribute exists among all geometries, or in none of them."),null;for(let g in h.attributes){if(!i.has(g))return console.error("THREE.BufferGeometryUtils: .mergeGeometries() failed with geometry at index "+u+'. All geometries must have compatible attributes; make sure "'+g+'" attribute exists among all geometries, or in none of them.'),null;r[g]===void 0&&(r[g]=[]),r[g].push(h.attributes[g]),f++}if(f!==i.size)return console.error("THREE.BufferGeometryUtils: .mergeGeometries() failed with geometry at index "+u+". Make sure all geometries have the same number of attributes."),null;if(l!==h.morphTargetsRelative)return console.error("THREE.BufferGeometryUtils: .mergeGeometries() failed with geometry at index "+u+". .morphTargetsRelative must be consistent throughout all geometries."),null;for(let g in h.morphAttributes){if(!s.has(g))return console.error("THREE.BufferGeometryUtils: .mergeGeometries() failed with geometry at index "+u+".  .morphAttributes must be consistent throughout all geometries."),null;if(h.morphAttributes[g].length!==n[0].morphAttributes[g].length)return console.error("THREE.BufferGeometryUtils: .mergeGeometries() failed with geometry at index "+u+'. All geometries must have the same number of morph targets for the "'+g+'" morph attribute.'),null;a[g]===void 0&&(a[g]=[]),a[g].push(h.morphAttributes[g]),p++}if(p!==s.size)return console.error("THREE.BufferGeometryUtils: .mergeGeometries() failed with geometry at index "+u+". Make sure all geometries have the same number of morph attributes."),null;if(e){let g;if(t)g=h.index.count;else if(h.attributes.position!==void 0)g=h.attributes.position.count;else return console.error("THREE.BufferGeometryUtils: .mergeGeometries() failed with geometry at index "+u+". The geometry must have either an index or a position attribute"),null;o.addGroup(c,g,u),c+=g}}if(t){let u=0,h=[];for(let f=0;f<n.length;++f){let p=n[f].index;for(let g=0;g<p.count;++g)h.push(p.getX(g)+u);u+=n[f].attributes.position.count}o.setIndex(h)}for(let u in r){let h=bv(r[u]);if(!h)return console.error("THREE.BufferGeometryUtils: .mergeGeometries() failed while trying to merge the "+u+" attribute."),null;o.setAttribute(u,h)}for(let u in a){let h=a[u][0].length;if(h!==0){o.morphAttributes=o.morphAttributes||{},o.morphAttributes[u]=[];for(let f=0;f<h;++f){let p=[];for(let d=0;d<a[u].length;++d)p.push(a[u][d][f]);let g=bv(p);if(!g)return console.error("THREE.BufferGeometryUtils: .mergeGeometries() failed while trying to merge the "+u+" morphAttribute."),null;o.morphAttributes[u].push(g)}}}return o}

function bv(n){let e,t,i,s=-1,r=0;for(let c=0;c<n.length;++c){let u=n[c];if(e===void 0&&(e=u.array.constructor),e!==u.array.constructor)return console.error("THREE.BufferGeometryUtils: .mergeAttributes() failed. BufferAttribute.array must be of consistent array types across matching attributes."),null;if(t===void 0&&(t=u.itemSize),t!==u.itemSize)return console.error("THREE.BufferGeometryUtils: .mergeAttributes() failed. BufferAttribute.itemSize must be consistent across matching attributes."),null;if(i===void 0&&(i=u.normalized),i!==u.normalized)return console.error("THREE.BufferGeometryUtils: .mergeAttributes() failed. BufferAttribute.normalized must be consistent across matching attributes."),null;let h=u.isInterleavedBufferAttribute?__dependencies.vendor.bi:u.gpuType;if(s===-1&&(s=h),s!==h)return console.error("THREE.BufferGeometryUtils: .mergeAttributes() failed. BufferAttribute.gpuType must be consistent across matching attributes."),null;r+=u.count*t}let a=new e(r),l=new __dependencies.vendor.In(a,t,i),o=0;for(let c=0;c<n.length;++c){let u=n[c];if(u.isInterleavedBufferAttribute){let h=o/t;for(let f=0,p=u.count;f<p;f++)for(let g=0;g<t;g++){let d=u.getComponent(f,g);l.setComponent(f+h,g,d)}}else a.set(u.array,o);o+=u.count*t}return s!==void 0&&(l.gpuType=s),l}

function Hi(n,e,t,i=8,s=7){let r=new __dependencies.vendor.rl(n.map(u=>new __dependencies.vendor.U(...u))),a=new __dependencies.vendor.Ya(r,i,1,s,!1),l=a.attributes.position,o=new __dependencies.vendor.U,c=new __dependencies.vendor.U;for(let u=0;u<=i;u++){r.getPointAt(u/i,c);let h=e+(t-e)*(u/i);for(let f=0;f<=s;f++){let p=u*(s+1)+f;o.fromBufferAttribute(l,p).sub(c).multiplyScalar(h).add(c),l.setXYZ(p,o.x,o.y,o.z)}}return a.computeVertexNormals(),a}

export const __bindings = {
  get At() { return At; },
  set At(value) { At = value; },
  get Fe() { return Fe; },
  set Fe(value) { Fe = value; },
  get Ge() { return Ge; },
  set Ge(value) { Ge = value; },
  get Gn() { return Gn; },
  set Gn(value) { Gn = value; },
  get Hi() { return Hi; },
  set Hi(value) { Hi = value; },
  get Ot() { return Ot; },
  set Ot(value) { Ot = value; },
  get Ti() { return Ti; },
  set Ti(value) { Ti = value; },
  get Ve() { return Ve; },
  set Ve(value) { Ve = value; },
  get Xe() { return Xe; },
  set Xe(value) { Xe = value; },
  get _t() { return _t; },
  set _t(value) { _t = value; },
  get fn() { return fn; },
  set fn(value) { fn = value; },
  get gt() { return gt; },
  set gt(value) { gt = value; },
  get ro() { return ro; },
  set ro(value) { ro = value; },
  get so() { return so; },
  set so(value) { so = value; },
  get tt() { return tt; },
  set tt(value) { tt = value; },
  get ua() { return ua; },
  set ua(value) { ua = value; },
  get we() { return we; },
  set we(value) { we = value; },
  get weldGeo() { return weldGeo; },
  set weldGeo(value) { weldGeo = value; },
  get wi() { return wi; },
  set wi(value) { wi = value; },
  get xu() { return xu; },
  set xu(value) { xu = value; },
  get yu() { return yu; },
  set yu(value) { yu = value; },
};

export function initializeGeometry(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  tt = {uDot:{value:5},uTime:{value:0},uShow:{value:0}};
  qT = `
  float lit = max(max(reflectedLight.directDiffuse.r, reflectedLight.directDiffuse.g), reflectedLight.directDiffuse.b)
            / max(max(max(diffuseColor.r, diffuseColor.g), diffuseColor.b) * 1.0, 0.001);
  lit = smoothstep(0.02, 0.62, lit);
  vec3 shade = diffuseColor.rgb * uShade;
  vec3 _litCol = diffuseColor.rgb;
  if (lit <= 0.985) {
    vec2 hp = mat2(0.7071, -0.7071, 0.7071, 0.7071) * gl_FragCoord.xy / uDot;
    float hd = length(fract(hp) - 0.5);
    float hr = sqrt(1.0 - lit) * 0.74;
    _litCol = mix(shade, diffuseColor.rgb, smoothstep(hr - 0.09, hr + 0.09, hd));
  }
  vec3 outgoingLight = _litCol + totalEmissiveRadiance;
`;
  XT = new Float64Array(1);
  q5 = new Int32Array(XT.buffer);
  wd = new __dependencies.vendor.rt;
  Mv = new __dependencies.vendor.St;
  vu = new __dependencies.vendor.kn;
  Sv = new __dependencies.vendor.as;
  wv = new __dependencies.vendor.U;
  Tv = new __dependencies.vendor.U;
  weldGeo = function(g){if(!g||g.index)return g;let pos=g.attributes.position;if(!pos||pos.count<3)return g;let n=pos.count,keys=Object.keys(g.attributes),attrs=keys.map(k=>g.attributes[k]),na=attrs.length;let views=attrs.map(a=>a.array instanceof Float32Array?new Int32Array(a.array.buffer,a.array.byteOffset,a.array.length):a.array);let szs=attrs.map(a=>a.itemSize),pa=pos.array;let cap=1;while(cap<n*2)cap<<=1;let mask=cap-1,tbl=new Int32Array(cap).fill(-1);let keep=new Int32Array(n),idx=new Int32Array(n),u=0,oi=0;for(let t=0;t<n;t+=3){let a=t*3,b=a+3,c=a+6;let ux=pa[b]-pa[a],uy=pa[b+1]-pa[a+1],uz=pa[b+2]-pa[a+2];let vx=pa[c]-pa[a],vy=pa[c+1]-pa[a+1],vz=pa[c+2]-pa[a+2];let cx=uy*vz-uz*vy,cy=uz*vx-ux*vz,cz=ux*vy-uy*vx;if(cx*cx+cy*cy+cz*cz<1e-12)continue;for(let j=0;j<3;j++){let i=t+j,h=2166136261|0;for(let k=0;k<na;k++){let vw=views[k],sz=szs[k],off=i*sz;for(let m=0;m<sz;m++){let v=vw[off+m];v=== -2147483648&&(v=0);h=Math.imul(h^v,16777619)}}let sl=h&mask,found=-1;for(;;sl=(sl+1)&mask){let e=tbl[sl];if(e<0)break;let ri=keep[e],eq=1;for(let k=0;k<na&&eq;k++){let vw=views[k],sz=szs[k],o1=i*sz,o2=ri*sz;for(let m=0;m<sz;m++){let v1=vw[o1+m],v2=vw[o2+m];v1===-2147483648&&(v1=0);v2===-2147483648&&(v2=0);if(v1!==v2){eq=0;break}}}if(eq){found=e;break}}if(found<0){found=u;tbl[sl]=u;keep[u++]=i}idx[oi++]=found}}if(!u||u>n*.95)return g;for(let k=0;k<na;k++){let a=attrs[k],sz=szs[k],src=a.array,dst=new src.constructor(u*sz);for(let i=0;i<u;i++){let si=keep[i]*sz,di=i*sz;for(let m=0;m<sz;m++)dst[di+m]=src[si+m]}a.array=dst;a.count=u;a.needsUpdate=!0}let outIdx=oi===idx.length?idx:idx.subarray(0,oi);g.setIndex(u<=65535?new __dependencies.vendor.Kr(new Uint16Array(outIdx),1):new __dependencies.vendor.Qo(new Uint32Array(outIdx),1));g.computeBoundingSphere();return g};
  Ot = class{constructor(e=!1){this.p=[],this.skinned=e}add(e,t,{p:i=[0,0,0],r:s=[0,0,0],s:r=[1,1,1],quat:a,bone:l=0}={}){e=e.index?e.toNonIndexed():e.clone(),e.deleteAttribute("uv");let o=typeof r=="number"?[r,r,r]:r;a?vu.copy(a):vu.setFromEuler(Sv.set(...s)),e.applyMatrix4(Mv.compose(wv.set(...i),vu,Tv.set(...o)));let c=e.attributes.position.count,u=new Float32Array(c*3);wd.set(t);for(let h=0;h<c;h++)u[h*3]=wd.r,u[h*3+1]=wd.g,u[h*3+2]=wd.b;if(e.setAttribute("color",new __dependencies.vendor.In(u,3)),this.skinned){let h=new Uint16Array(c*4),f=new Float32Array(c*4);for(let p=0;p<c;p++)h[p*4]=l,f[p*4]=1;e.setAttribute("skinIndex",new __dependencies.vendor.Kr(h,4)),e.setAttribute("skinWeight",new __dependencies.vendor.In(f,4))}return this.p.push(e),this}put(e,{p:t=[0,0,0],r:i=[0,0,0],s=1}={}){return vu.setFromEuler(Sv.set(...i)),e.applyMatrix4(Mv.compose(wv.set(...t),vu,Tv.set(s,s,s))),this.p.push(e),this}build(){let e=xu(this.p);return this.p=[],e.computeBoundingSphere(),e}};
  we = (n=1,e=18,t=12)=>new __dependencies.vendor.Zc(n,e,t);
  Ge = (n,e,t,i=14)=>new __dependencies.vendor.Xn(n,e,t,i);
  fn = (n,e,t=10)=>new __dependencies.vendor.zc(n,e,t);
  Ve = (n,e,t)=>new __dependencies.vendor.ea(n,e,t);
  ua = (n,e,t=12)=>new __dependencies.vendor.Oc(n,e,5,t);
  so = (n,e=20)=>new __dependencies.vendor.qa(n.map(t=>new __dependencies.vendor.he(t[0],t[1])),e);
  gt = "#1d0b1f";
  Xe = "#f6ead0";
  Fe = "#ffc213";
  Ti = "#ff7417";
  yu = "#e31266";
  ro = "#0c6f7c";
  At = "#d8202f";
  _t = globalThis.__TRES_CAIDAS_DATA__.catalog.fighters;
}
