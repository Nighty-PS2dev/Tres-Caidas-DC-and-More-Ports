/**
 * Extracted photos system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let Ki;
let $u;
let $uB;
let Ia;
let Yu;
let YuB;
let IS_MOB;
let U_MAX;
let U_BYTES;
let YU_MAX;
let YU_BYTES;
let KY_MAX;
let UNPM;
let Yl;
let Ky;
let h0;
let _pxBusy;
let _pxNext;
let _pxPollAt;
let _pxUseAsync;
let _pxJob;
let _pxBuf;
let _pxCap;
let _bpShieldBound;
let g_;

function $uPut(k,cv){let b=cv.width*cv.height*4,old=$u.get(k);if(old){$uB-=old.width*old.height*4;$u.delete(k)}while($u.size&&(($u.size>=U_MAX)||($uB+b>U_BYTES))){let ok=$u.keys().next().value,ov=$u.get(ok);$uB-=ov.width*ov.height*4;ov.width=ov.height=0;$u.delete(ok)}$u.set(k,cv);$uB+=b}

function flushYu(){for(let v of Yu.values()){v.t.dispose();v.c.width=v.c.height=0}Yu.clear();YuB=0;if(typeof h0!=="undefined"&&h0){h0.t.dispose();h0=null}}

function B3(n,e){let[t,i,s]=e.p,r=(a,l)=>{for(let o=25;o>=0;o--)n.idle(l-o*.02,.06,a)};t==="fest"?(n.fest=i,r("win",s+(i==="forzudo"||i==="brazos"?0:6.8))):t==="lucha"?(n.group.scale.setScalar(1),__dependencies.ui.dg(n,[0,0,0,0,0,i,s])):t==="quieto"?(r("menu",.4),n.neutral()):t==="espalda"?__dependencies.animation.Ml(n,"base",0,0,a=>{a.set(0,0,0,0),a.set(1,0,-.42,0),a.set(2,-.06,-1.05,.05),a.set(3,.15,.2,-.95),a.set(17,-.15,0,1.55),a.set(4,.2,0,.55),a.set(18,0,0,.2),a.fc.px=-.6,a.fc.jaw=0,a.fc.brow=.4}):t==="abre"?__dependencies.animation.Ml(n,"base",0,0,a=>{a.set(0,0,0,0),a.set(1,-.12,0,.06),a.set(2,-.02,0,-.1),a.set(3,-.1,0,-1.62),a.set(17,-.2,0,.35),a.set(4,-.1,0,1.62),a.set(18,-.2,0,.35),a.set(5,0,0,-.32),a.set(6,0,0,.32),a.set(7,.9,0,0),a.fc.px=0,a.fc.jaw=1,a.fc.brow=.9,a.fc.eL=a.fc.eR=1.1}):t==="saluda"?__dependencies.animation.Ml(n,"base",0,0,a=>{a.set(0,0,0,0),a.set(1,.05,0,-.1),a.set(2,.02,.12,.2),a.set(3,-.15,0,-.75),a.set(17,-.5,0,.5),a.set(4,-.1,0,1.95),a.set(18,-.2,0,.55),a.fc.px=0,a.fc.jaw=.9,a.fc.brow=.8,a.fc.eL=1,a.fc.eR=.08}):t==="campeon"?(__dependencies.animation.Ml(n,"base",0,0,a=>{a.set(0,0,0,0),a.set(1,-.16,0,0),a.set(2,.02,0,0),a.set(3,.1,.25,-1),a.set(17,-.15,0,1.62),a.set(4,0,0,2.5),a.set(18,0,0,.1),a.set(7,.75,0,0),a.fc.brow=-.6,a.fc.jaw=.5}),n.belt.visible=!0):__dependencies.animation.Ml(n,t,i||0,s||0)}

function k3(n,e,t){let i=n[0],s=JSON.stringify(n.map(h=>({...h,t:0,k:0}))),r=Ky.get(s);if(!r){if(!h0||h0.sz!==Yl){h0&&h0.t&&h0.t.dispose();h0={t:new __dependencies.vendor.yi(Yl,Yl),px:new Uint8Array(Yl*Yl*4),sz:Yl}}let h=Yl,f=h0.px,lv=n.map(m=>{let b=__dependencies.En[m.c],v=b.line?b.line.visible:!0;b.line&&(b.line.visible=!1);return[b,v]});try{__dependencies.Jt.setRenderTarget(h0.t),__dependencies.Jt.clear(),__dependencies.Jt.render(__dependencies.$n,Ki),__dependencies.Jt.readRenderTargetPixels(h0.t,0,0,h,h,f)}finally{for(let[b,v]of lv)b.line&&(b.line.visible=v)}let p=Array.from({length:h},()=>[h,-1,0,0]),g=-1,d=-1;for(let v=0;v<h;v++)for(let x=0;x<h;x++)if(f[((h-1-v)*h+x)*4+3]>100){let M=p[v];M[0]=Math.min(M[0],x),M[1]=Math.max(M[1],x+1),M[2]+=x+.5,M[3]++,g<0&&(g=v),d=v+1}Ky.size>=KY_MAX&&Ky.delete(Ky.keys().next().value),Ky.set(s,r={f:p,top:g,bot:d,sz:h})}else{Ky.delete(s),Ky.set(s,r)}if(r.top<0)return;let a=r.sz||Yl,l=r.bot-r.top,o=i.aire??.07,c=i.k??1,u;for(;;c-=.03){let h=r.top+l*c,f=c>=1,p=a,g=0,d=0,v=0;for(let w=r.top;w<h;w++){let _=r.f[w];_[3]&&(p=Math.min(p,_[0]),g=Math.max(g,_[1]),d+=_[2],v+=_[3])}if(!v)return u;let x=Math.max((h-r.top)/(f?1-o*2:1-o),(g-p)/.95*t/e),M=x*e/t,S=f||r.top-o*x+x>r.bot+x*o?(r.top+r.bot)/2-x/2:r.top-o*x,y=(p+g)/2;if(u=[Math.min(p-M*.025,Math.max(g+M*.025-M,y*.45+d/v*.55-M/2))/a,S/a,M/a,x/a],(g-p)/M>.7||c-.03<(i.min??1)||c<=.05)return u}}

function Fg(n,e,t,i){let s=n.width,r=n.height,a=s+"x"+r,l=Yu.get(a);if(l){Yu.delete(a),Yu.set(a,l)}else{let est=s*r*48;while(Yu.size&&(Yu.size>=YU_MAX||YuB+est>YU_BYTES)){let ok=Yu.keys().next().value,ov=Yu.get(ok);YuB-=ov.est;ov.t.dispose();ov.c.width=ov.c.height=0;Yu.delete(ok)}let m=new __dependencies.vendor.yi(s,r,{samples:4,colorSpace:__dependencies.vendor.ln}),b=document.createElement("canvas");b.width=s,b.height=r,YuB+=est,Yu.set(a,l={t:m,c:b,ctx:b.getContext("2d"),px:new Uint8Array(s*r*4),im:new ImageData(s,r),est})}let o=__dependencies.geometry.tt.uDot.value,c=__dependencies.geometry.tt.uTime.value,u=__dependencies.geometry.tt.uShow.value,h=__dependencies.$n.children.map(m=>m.visible),f=__dependencies.Jt.getClearAlpha(),sa=__dependencies.Jt.shadowMap.autoUpdate,sn=__dependencies.Jt.shadowMap.needsUpdate,p=e.map(m=>{let b=__dependencies.En[m.c];return{f:b,cur:b.cur.slice(),tgt:b.tgt.slice(),p:b.group.position.clone(),rx:b.group.rotation.x,ry:b.group.rotation.y,rz:b.group.rotation.z,sc:b.group.scale.x,gh:b.u.uGh.value,t:b.traje,fe:b.fest,b0:b.b[0].position.clone(),s5:b.b[5].scale.y,s7:b.b[7].scale.x,hy:b.hy,yw:b.yaw,ph:b.phase,fc:{...b.fc},belt:b.belt.visible,chair:b.chair.visible,sq:b.sq,sqv:b.sqv,rim:b.u.uRim.value.getHex(),bc:b.u.uBC.value.getHex()}});__dependencies.$n.children.forEach(m=>{!m.isLight&&m!==__dependencies.e_.target&&(m.visible=!1)}),__dependencies.Jt.shadowMap.autoUpdate=!1,__dependencies.Jt.shadowMap.needsUpdate=!1,__dependencies.geometry.tt.uShow.value=1,__dependencies.geometry.tt.uTime.value=0,__dependencies.geometry.tt.uDot.value=Math.max(2.4,s/92);for(let m of e){let b=__dependencies.En[m.c];if(b.ghost(!1),b.plain(),b.traje!==m.t&&b.dress(m.t),b.belt.visible=b.chair.visible=!1,b.sq=1,b.sqv=0,b.fc.bl=0,b.fc.tb=99,b.group.visible=!0,b.group.scale.setScalar(1),b.group.position.set(0,0,0),b.u.uRim.value.set("#fff6d8"),b.u.uBC.value.set(__dependencies.geometry._t[m.c].main).multiplyScalar(.4),m.p)B3(b,m);else{for(let P=25;P>=0;P--)b.idle(.4,.06,"menu");b.neutral()}b.fc.tb=1+Math.random()*3,b.group.scale.setScalar(1),b.group.position.set(m.x||0,0,m.z||0),b.group.rotation.set(0,m.yaw??.2,0),m.cab&&(b.b[2].rotation.x=m.cab)}let g=e[0],d=g.d||7.6,v=g.e||0,x=g.y??1.2,M=g.sx||0;Ki.aspect=s/r,Ki.up.set(Math.sin(g.g||0),Math.cos(g.g||0),0),Ki.position.set(M,x+Math.sin(v)*d,Math.cos(v)*d),Ki.lookAt(M,x,0);let S=null;Ki.clearViewOffset(),__dependencies.Jt.setClearAlpha(0),i&&(Ki.aspect=1,Ki.fov=60,Ki.updateProjectionMatrix(),S=k3(e,s,r)),S?Ki.setViewOffset(1,1,...S):(Ki.aspect=s/r,Ki.fov=20),Ki.updateProjectionMatrix(),__dependencies.Jt.setRenderTarget(l.t),__dependencies.Jt.setClearAlpha(0),__dependencies.Jt.clear(),__dependencies.Jt.render(__dependencies.$n,Ki),__dependencies.Jt.readRenderTargetPixels(l.t,0,0,s,r,l.px),__dependencies.Jt.setRenderTarget(null),__dependencies.Jt.setClearAlpha(f),__dependencies.Jt.shadowMap.autoUpdate=sa,__dependencies.Jt.shadowMap.needsUpdate=sn;let y=l.im.data,w=l.px,st4=s*4;for(let m=0;m<r;m++){let b=m*st4,P=(r-1-m)*st4;for(let R=0;R<s;R++,b+=4,P+=4){let A=w[P+3];if(A===255){y[b]=w[P],y[b+1]=w[P+1],y[b+2]=w[P+2],y[b+3]=255}else if(A===0){y[b]=y[b+1]=y[b+2]=y[b+3]=0}else{let C=UNPM[A];y[b]=w[P]*C,y[b+1]=w[P+1]*C,y[b+2]=w[P+2]*C,y[b+3]=A}}}l.ctx.putImageData(l.im,0,0);let _=n.getContext("2d");_.clearRect(0,0,s,r),t&&(_.fillStyle=t,_.fillRect(0,0,s,r)),_.drawImage(l.c,0,0),__dependencies.$n.children.forEach((m,b)=>m.visible=h[b]),__dependencies.geometry.tt.uShow.value=u,__dependencies.geometry.tt.uDot.value=o,__dependencies.geometry.tt.uTime.value=c;for(let m of p){let b=m.f;b.cur.set(m.cur),b.tgt.set(m.tgt),b.group.position.copy(m.p),b.group.rotation.set(m.rx,m.ry,m.rz),b.group.scale.setScalar(m.sc),b.traje!==m.t&&b.dress(m.t),b.fest=m.fe,b.ghost(m.gh),b.b[0].position.copy(m.b0),b.b[5].scale.y=b.b[6].scale.y=m.s5,b.b[7].scale.x=m.s7,b.hy=m.hy,b.yaw=m.yw,b.phase=m.ph,Object.assign(b.fc,m.fc),b.belt.visible=m.belt,b.chair.visible=m.chair,b.sq=m.sq,b.sqv=m.sqv,b.u.uRim.value.setHex(m.rim),b.u.uBC.value.setHex(m.bc)}}

function _bpBumpYield(ms){let t=performance.now()+ms;if(t>_pxNext)_pxNext=t}

function _bpEnsureInputShield(){
  if(_bpShieldBound)return;
  let root=document.getElementById("pase");if(!root)return;
  _bpShieldBound=!0;
  let bump=()=>_bpBumpYield(220);
  ["pointerdown","touchstart","wheel","keydown"].forEach(ev=>root.addEventListener(ev,bump,{passive:!0,capture:!0}));
  let sc=document.getElementById("bp-scroll");
  if(sc)sc.addEventListener("scroll",()=>_bpBumpYield(180),{passive:!0});
}

function _snapScene(e){let o=__dependencies.geometry.tt.uDot.value,c=__dependencies.geometry.tt.uTime.value,u=__dependencies.geometry.tt.uShow.value,h=__dependencies.$n.children.map(m=>m.visible),f=__dependencies.Jt.getClearAlpha(),sa=__dependencies.Jt.shadowMap.autoUpdate,sn=__dependencies.Jt.shadowMap.needsUpdate,p=e.map(m=>{let b=__dependencies.En[m.c];return{f:b,cur:b.cur.slice(),tgt:b.tgt.slice(),p:b.group.position.clone(),rx:b.group.rotation.x,ry:b.group.rotation.y,rz:b.group.rotation.z,sc:b.group.scale.x,gh:b.u.uGh.value,t:b.traje,fe:b.fest,b0:b.b[0].position.clone(),s5:b.b[5].scale.y,s7:b.b[7].scale.x,hy:b.hy,yw:b.yaw,ph:b.phase,fc:{...b.fc},belt:b.belt.visible,chair:b.chair.visible,lv:b.line?b.line.visible:!0,sq:b.sq,sqv:b.sqv,rim:b.u.uRim.value.getHex(),bc:b.u.uBC.value.getHex()}});return{o,c,u,h,f,sa,sn,p}}

function _restoreScene(S){__dependencies.$n.children.forEach((m,b)=>m.visible=S.h[b]),__dependencies.geometry.tt.uShow.value=S.u,__dependencies.geometry.tt.uDot.value=S.o,__dependencies.geometry.tt.uTime.value=S.c,__dependencies.Jt.setRenderTarget(null),__dependencies.Jt.setClearAlpha(S.f),__dependencies.Jt.shadowMap.autoUpdate=S.sa,__dependencies.Jt.shadowMap.needsUpdate=S.sn;for(let m of S.p){let b=m.f;b.cur.set(m.cur),b.tgt.set(m.tgt),b.group.position.copy(m.p),b.group.rotation.set(m.rx,m.ry,m.rz),b.group.scale.setScalar(m.sc),b.traje!==m.t&&b.dress(m.t),b.fest=m.fe,b.ghost(m.gh),b.b[0].position.copy(m.b0),b.b[5].scale.y=b.b[6].scale.y=m.s5,b.b[7].scale.x=m.s7,b.hy=m.hy,b.yaw=m.yw,b.phase=m.ph,Object.assign(b.fc,m.fc),b.belt.visible=m.belt,b.chair.visible=m.chair,b.line&&(b.line.visible=m.lv),b.sq=m.sq,b.sqv=m.sqv,b.u.uRim.value.setHex(m.rim),b.u.uBC.value.setHex(m.bc)}}

function _poseForPhoto(e,s,hideLine){__dependencies.$n.children.forEach(m=>{!m.isLight&&m!==__dependencies.e_.target&&(m.visible=!1)}),__dependencies.Jt.shadowMap.autoUpdate=!1,__dependencies.Jt.shadowMap.needsUpdate=!1,__dependencies.geometry.tt.uShow.value=1,__dependencies.geometry.tt.uTime.value=0,__dependencies.geometry.tt.uDot.value=Math.max(2.4,s/92);for(let m of e){let b=__dependencies.En[m.c];if(b.ghost(!1),b.plain(),b.traje!==m.t&&b.dress(m.t),b.belt.visible=b.chair.visible=!1,b.line&&(b.line.visible=!hideLine),b.sq=1,b.sqv=0,b.fc.bl=0,b.fc.tb=99,b.group.visible=!0,b.group.scale.setScalar(1),b.group.position.set(0,0,0),b.u.uRim.value.set("#fff6d8"),b.u.uBC.value.set(__dependencies.geometry._t[m.c].main).multiplyScalar(.4),m.p)B3(b,m);else{for(let P=25;P>=0;P--)b.idle(.4,.06,"menu");b.neutral()}b.fc.tb=1+Math.random()*3,b.group.scale.setScalar(1),b.group.position.set(m.x||0,0,m.z||0),b.group.rotation.set(0,m.yaw??.2,0),m.cab&&(b.b[2].rotation.x=m.cab)}}

function _calcViewFromKy(e,r,s,rr,K){let i=e[0];if(!r||r.top<0)return null;let a=K,l=r.bot-r.top,o=i.aire??.07,c=i.k??1,u;for(;;c-=.03){let h=r.top+l*c,f=c>=1,p=a,g=0,d=0,v=0;for(let w=r.top;w<h;w++){let _=r.f[w];_[3]&&(p=Math.min(p,_[0]),g=Math.max(g,_[1]),d+=_[2],v+=_[3])}if(!v)return u||null;let x=Math.max((h-r.top)/(f?1-o*2:1-o),(g-p)/.95*rr/s),M=x*s/rr,S=f||r.top-o*x+x>r.bot+x*o?(r.top+r.bot)/2-x/2:r.top-o*x,y=(p+g)/2;if(u=[Math.min(p-M*.025,Math.max(g+M*.025-M,y*.45+d/v*.55-M/2))/a,S/a,M/a,x/a],(g-p)/M>.7||c-.03<(i.min??1)||c<=.05)return u}}

function _buildKy(f,h){let p=Array.from({length:h},()=>[h,-1,0,0]),g=-1,d=-1;for(let v=0;v<h;v++)for(let x=0;x<h;x++)if(f[((h-1-v)*h+x)*4+3]>100){let M=p[v];M[0]=Math.min(M[0],x),M[1]=Math.max(M[1],x+1),M[2]+=x+.5,M[3]++,g<0&&(g=v),d=v+1}return{f:p,top:g,bot:d,sz:h}}

function _getYu(s,r){let a=s+"x"+r,l=Yu.get(a);if(l){Yu.delete(a),Yu.set(a,l);return l}let est=s*r*48;while(Yu.size&&(Yu.size>=YU_MAX||YuB+est>YU_BYTES)){let ok=Yu.keys().next().value,ov=Yu.get(ok);YuB-=ov.est;ov.t.dispose();ov.c.width=ov.c.height=0;Yu.delete(ok)}let m=new __dependencies.vendor.yi(s,r,{samples:4,colorSpace:__dependencies.vendor.ln}),b=document.createElement("canvas");b.width=s,b.height=r,YuB+=est,Yu.set(a,l={t:m,c:b,ctx:b.getContext("2d"),px:new Uint8Array(s*r*4),im:new ImageData(s,r),est});return l}

function _commitFgPixels(item,l,s,r){let y=l.im.data,w=l.px,st4=s*4;for(let m=0;m<r;m++){let b=m*st4,P=(r-1-m)*st4;for(let R=0;R<s;R++,b+=4,P+=4){let A=w[P+3];if(A===255){y[b]=w[P],y[b+1]=w[P+1],y[b+2]=w[P+2],y[b+3]=255}else if(A===0){y[b]=y[b+1]=y[b+2]=y[b+3]=0}else{let C=UNPM[A];y[b]=w[P]*C,y[b+1]=w[P+1]*C,y[b+2]=w[P+2]*C,y[b+3]=A}}}l.ctx.putImageData(l.im,0,0);if(item.isV0){if(__dependencies.progress.nt.wear.t[item.v0e]===item.v0t&&__dependencies.Qy[item.v0e]!==item.v0t){let _c=item.cv,_=item.cv.getContext("2d");if(_c.width!==s)_c.width=s;if(_c.height!==r)_c.height=r;_.clearRect(0,0,s,r),_.drawImage(l.c,0,0),__dependencies.oi.retrato(item.v0e,_c),_.globalCompositeOperation="destination-over",_.fillStyle=__dependencies.geometry._t[item.v0e].bg,_.fillRect(0,0,s,r),_.globalCompositeOperation="source-over";let _u=_c.toDataURL();__dependencies.Qy[item.v0e]=item.v0t,__dependencies.ui.Om(item.v0e,_u),__dependencies.ui.sg(item.v0e,_u)}return}let snap=document.createElement("canvas");snap.width=s,snap.height=r,snap.getContext("2d").drawImage(l.c,0,0),$uPut(item.key,snap);if(item.cv.isConnected && (item.seq===undefined || item.seq===item.cv.__bpSeq)){if(item.cv.width!==s)item.cv.width=s;if(item.cv.height!==r)item.cv.height=r;let _=item.cv.getContext("2d");_.clearRect(0,0,s,r),item.bg&&(_.fillStyle=item.bg,_.fillRect(0,0,s,r)),_.drawImage(l.c,0,0)}}

function _kickPbo(rt,w,h,px,meta){
  let gl=__dependencies.Jt.getContext(),props=__dependencies.Jt.properties.get(rt),fb=props&&props.__webglFramebuffer;
  if(!gl||!fb)return !1;
  let need=px.byteLength;
  if(!_pxBuf)_pxBuf=gl.createBuffer();
  gl.bindFramebuffer(gl.READ_FRAMEBUFFER,fb);
  gl.bindBuffer(gl.PIXEL_PACK_BUFFER,_pxBuf);
  if(need>_pxCap){gl.bufferData(gl.PIXEL_PACK_BUFFER,need,gl.STREAM_READ);_pxCap=need}
  gl.readPixels(0,0,w,h,gl.RGBA,gl.UNSIGNED_BYTE,0);
  gl.bindBuffer(gl.PIXEL_PACK_BUFFER,null);
  gl.bindFramebuffer(gl.READ_FRAMEBUFFER,null);
  let sync=gl.fenceSync(gl.SYNC_GPU_COMMANDS_COMPLETE,0);
  if(!sync)return !1;
  gl.flush();
  let now=performance.now();
  _pxJob={gl,sync,px,meta,t0:now};
  _pxPollAt=now+50;
  _pxBusy=!0;
  return !0;
}

function _pollPbo(){
  if(!_pxJob)return !1;
  let now=performance.now();
  if(now<_pxPollAt)return !0;
  _pxPollAt=now+50;
  let {gl,sync,px,meta,t0}=_pxJob;
  let _it=meta.item,_alive=_it&&(_it.isV0?(__dependencies.runtime.He==="menu"&&__dependencies.ui.ct.tab==="lobby"):(_it.cv.isConnected&&!!_it.cv.offsetParent&&(_it.seq===undefined||_it.seq===_it.cv.__bpSeq)));
  if(!_alive){
    gl.deleteSync(sync);_pxJob=null;_pxBusy=!1;
    return !1;
  }
  let st=gl.getSyncParameter(sync,gl.SYNC_STATUS);
  if(st!==gl.SIGNALED){
    if(now-t0>15000){
      gl.deleteSync(sync);_pxJob=null;_pxBusy=!1;
      if(_it.isV0||_it.cv.isConnected)Ia.unshift(_it);
      return !1;
    }
    return !0;
  }
  gl.bindBuffer(gl.PIXEL_PACK_BUFFER,_pxBuf);
  gl.getBufferSubData(gl.PIXEL_PACK_BUFFER,0,px);
  gl.bindBuffer(gl.PIXEL_PACK_BUFFER,null);
  gl.deleteSync(sync);
  _pxJob=null;_pxBusy=!1;
  if(meta.phase==="k3"){
    let ky=_buildKy(px,meta.sz);
    Ky.size>=KY_MAX&&Ky.delete(Ky.keys().next().value);
    Ky.set(meta.kKey,ky);
    if(meta.item.cv.isConnected && (meta.item.seq===undefined||meta.item.seq===meta.item.cv.__bpSeq))Ia.unshift(meta.item);
    _bpBumpYield(__dependencies.ui.ct.tab==="pase"?45:12);
  }else{
    if(!meta.l.c.width||!meta.l.c.height||meta.l.c.width!==meta.s||meta.l.c.height!==meta.r){
      if((_it.isV0||_it.cv.isConnected)&&!Ia.some(q=>q.cv===_it.cv))Ia.unshift(_it);
      return !1;
    }
    _commitFgPixels(meta.item,meta.l,meta.s,meta.r);
    _bpBumpYield(__dependencies.ui.ct.tab==="pase"?65:16);
  }
  return !1;
}

function _startAsyncPhoto(item){
  let e=item.cast,s=item.cv.width,r=item.cv.height,useK=!!item.pre,K=64;
  let kKey=useK?JSON.stringify(e.map(h=>({...h,t:0,k:0}))):null;
  let needK=useK && !Ky.has(kKey);
  let S=_snapScene(e);
  try{
    _poseForPhoto(e,s,needK);
    let g=e[0],d=g.d||7.6,v=g.e||0,x=g.y??1.2,M=g.sx||0;
    Ki.aspect=s/r,Ki.up.set(Math.sin(g.g||0),Math.cos(g.g||0),0),Ki.position.set(M,x+Math.sin(v)*d,Math.cos(v)*d),Ki.lookAt(M,x,0),Ki.clearViewOffset();
    if(needK){
      if(!h0||h0.sz!==K){h0&&h0.t&&h0.t.dispose();h0={t:new __dependencies.vendor.yi(K,K),px:new Uint8Array(K*K*4),sz:K}}
      Ki.aspect=1,Ki.fov=60,Ki.updateProjectionMatrix();
      __dependencies.Jt.setRenderTarget(h0.t),__dependencies.Jt.setClearAlpha(0),__dependencies.Jt.clear(),__dependencies.Jt.render(__dependencies.$n,Ki);
      _restoreScene(S);
      return _kickPbo(h0.t,K,K,h0.px,{phase:"k3",kKey,sz:K,item});
    }
    let ky=useK?Ky.get(kKey):null;
    let V=ky?_calcViewFromKy(e,ky,s,r,ky.sz||Yl):null;
    V?(Ki.aspect=1,Ki.fov=60,Ki.setViewOffset(1,1,...V)):(Ki.aspect=s/r,Ki.fov=20);
    Ki.updateProjectionMatrix();
    let l=_getYu(s,r);
    __dependencies.Jt.setRenderTarget(l.t),__dependencies.Jt.setClearAlpha(0),__dependencies.Jt.clear(),__dependencies.Jt.render(__dependencies.$n,Ki);
    _restoreScene(S);
    return _kickPbo(l.t,s,r,l.px,{phase:"fg",l,s,r,item});
  }catch(err){
    _restoreScene(S);_pxBusy=!1;_pxJob=null;_pxUseAsync=!1;
    return !1;
  }
}

function x_(n){
  let now0=performance.now();
  if(now0>=_pxNext){
    let hits0=0;
    for(let q=Ia.length-1;q>=0;q--){
      let i=Ia[q];
      if(!i.atlasKey)continue;
      if(i.isV0)continue;
      if(!i.cv.isConnected){Ia.splice(q,1);continue}
      if(i.seq!==undefined&&i.seq!==i.cv.__bpSeq){Ia.splice(q,1);continue}
      if(__dependencies.ui.ct.tab==="pase"&&i.cv.id!=="bp-spot-mu"&&!i.cv.closest("#bp-modal"))continue;
      if(!i.cv.offsetParent)continue;
      let z=__dependencies.battlePass._atlasDraw(i);
      if(z<=0)continue;
      Ia.splice(q,1);
      _bpBumpYield(__dependencies.ui.ct.tab==="pase"?65:24);
      if(++hits0>=12)break;
    }
  }
  if(_pxJob && _pollPbo())return;
  if(_pxBusy||!Ia.length)return;
  if(_pxUseAsync===null)_pxUseAsync=!!(__dependencies.Jt?.capabilities?.isWebGL2 && __dependencies.Jt.getContext()?.fenceSync);
  let now=performance.now();
  if(now<_pxNext)return;
  let deferred=[],hits=0;
  while(Ia.length){
    let i=Ia.shift();
    if(i.isV0){
      if(__dependencies.progress.nt.wear.t[i.v0e]!==i.v0t||__dependencies.Qy[i.v0e]===i.v0t)continue;
      if(now<__dependencies._v0ReadyAt||__dependencies.runtime.He!=="menu"||__dependencies.ui.ct.tab!=="lobby"||Ia.some(q=>!q.isV0&&q.cv.isConnected&&q.cv.offsetParent)){deferred.push(i);continue}
    }else{
      if(!i.cv.isConnected)continue;
      if(i.seq!==undefined && i.seq!==i.cv.__bpSeq)continue;
      if(__dependencies.ui.ct.tab==="pase" && i.cv.id!=="bp-spot-mu" && !i.cv.closest("#bp-modal"))continue;
      if(!i.cv.offsetParent){deferred.push(i);continue}
    }
    if(i.atlasKey){
      let z=__dependencies.battlePass._atlasDraw(i);
      if(z>0){_bpBumpYield(__dependencies.ui.ct.tab==="pase"?65:24);hits++;if(hits<12)continue;break}
      if(z===0){deferred.push(i);continue}
    }
    if(i.pre && !i.key){
      let r=i.cv.clientWidth,a=i.cv.clientHeight;
      if(!r||!a){deferred.push(i);continue}
      let l=Math.min(Math.max(1.3,Math.min(2,devicePixelRatio)),720/Math.max(r,a));
      let nw=Math.max(8,Math.round(r*l/8)*8),nh=Math.max(8,Math.round(a*l/8)*8);
      if(i.cv.width!==nw)i.cv.width=nw;if(i.cv.height!==nh)i.cv.height=nh;
      i.pre();
      i.key=i.cv.width+"x"+i.cv.height+JSON.stringify([i.cast,i.bg]);
    }
    let hit=$u.get(i.key);
    if(hit){
      $u.delete(i.key);$u.set(i.key,hit);
      let cx=i.cv.getContext("2d");cx.clearRect(0,0,i.cv.width,i.cv.height);
      if(i.bg){cx.fillStyle=i.bg;cx.fillRect(0,0,i.cv.width,i.cv.height)}
      cx.drawImage(hit,0,0);
      if(++hits<12)continue;
      break;
    }
    if(i.atlasKey){deferred.push(i);continue}
    if(_pxUseAsync && _startAsyncPhoto(i))break;
    Fg(i.cv,i.cast,i.bg,!!i.pre);
    if(i.isV0){if(__dependencies.progress.nt.wear.t[i.v0e]===i.v0t&&__dependencies.Qy[i.v0e]!==i.v0t){let _=i.cv.getContext("2d");__dependencies.oi.retrato(i.v0e,i.cv),_.globalCompositeOperation="destination-over",_.fillStyle=__dependencies.geometry._t[i.v0e].bg,_.fillRect(0,0,i.cv.width,i.cv.height),_.globalCompositeOperation="source-over";let _u=i.cv.toDataURL();__dependencies.Qy[i.v0e]=i.v0t,__dependencies.ui.Om(i.v0e,_u),__dependencies.ui.sg(i.v0e,_u)}_bpBumpYield(24);break}
    let sn=document.createElement("canvas");
    sn.width=i.cv.width;sn.height=i.cv.height;sn.getContext("2d").drawImage(i.cv,0,0);
    $uPut(i.key,sn);
    _bpBumpYield(__dependencies.ui.ct.tab==="pase"?65:24);
    break;
  }
  if(deferred.length)Ia.push(...deferred);
}

export const __bindings = {
  get Fg() { return Fg; },
  set Fg(value) { Fg = value; },
  get Ia() { return Ia; },
  set Ia(value) { Ia = value; },
  get Yu() { return Yu; },
  set Yu(value) { Yu = value; },
  get _bpEnsureInputShield() { return _bpEnsureInputShield; },
  set _bpEnsureInputShield(value) { _bpEnsureInputShield = value; },
  get _pxBusy() { return _pxBusy; },
  set _pxBusy(value) { _pxBusy = value; },
  get _pxJob() { return _pxJob; },
  set _pxJob(value) { _pxJob = value; },
  get flushYu() { return flushYu; },
  set flushYu(value) { flushYu = value; },
  get g_() { return g_; },
  set g_(value) { g_ = value; },
  get x_() { return x_; },
  set x_(value) { x_ = value; },
};

export function initializePhotos(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  Ki = new __dependencies.vendor.Jn(20,1,.1,40);
  $u = new Map;
  $uB = 0;
  Ia = [];
  Yu = new Map;
  YuB = 0;
  IS_MOB = matchMedia("(pointer:coarse)").matches||Math.min(innerWidth,innerHeight)<=760;
  U_MAX = IS_MOB?96:160;
  U_BYTES = (IS_MOB?16:32)*1048576;
  YU_MAX = IS_MOB?6:8;
  YU_BYTES = (IS_MOB?16:24)*1048576;
  KY_MAX = 96;
  UNPM = Float32Array.from({length:256},(_,a)=>a&&a<255?255/a:1);
  Yl = 64;
  Ky = new Map;
  h0 = null;
  _pxBusy = !1;
  _pxNext = 0;
  _pxPollAt = 0;
  _pxUseAsync = null;
  _pxJob = null;
  _pxBuf = null;
  _pxCap = 0;
  _bpShieldBound = !1;
  g_ = (n,e,t,i,_ak)=>{for(let q=Ia.length-1;q>=0;q--)if(Ia[q].cv===n)Ia.splice(q,1);let j=n.id==="bp-spot-mu",seq=j?(n.__bpSeq||0):undefined;if(i){let o={cv:n,cast:e,bg:t,pre:i,seq,atlasKey:_ak||""};j?Ia.unshift(o):Ia.push(o);return}let s=n.width+"x"+n.height+JSON.stringify([e,t]),r=$u.get(s);if(r){$u.delete(s),$u.set(s,r);let x=n.getContext("2d");x.clearRect(0,0,n.width,n.height),x.drawImage(r,0,0)}else{let o={cv:n,cast:e,bg:t,key:s,seq,atlasKey:_ak||""};j?Ia.unshift(o):Ia.push(o)}};
}
