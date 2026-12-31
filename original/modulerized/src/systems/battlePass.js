/**
 * Extracted battlePass system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let BP_DATA;
let BP_MAX;
let BP_XP_PER;
let BP_GOLD_COST;
let BP_TIER_COST;
let BP_TIERS;
let BP_QUEST_DEFS;
let bpSel;
let bpBuilt;
let bpTitleName;
let bpRewardAt;
let bpIsClaimed;
let bpCanClaim;
let _bpArt;
let _atlasCache;
let bpBgCache;
let BP_BG_MAX;

function bpDefaultState(){
  let q={};
  for(let d of BP_QUEST_DEFS) q[d.id]={p:d.id==="d_visit"?1:0,c:0};
  return {
    lvl:3, xp:180, gold:false,
    claimedFree:[1], claimedGold:[],
    titles:[], frames:[],
    activeTitle:"", activeFrame:"",
    quests:q
  };
}

function bpClaimableCount(){
  let n=0;
  for(let t of BP_TIERS){
    if(bpCanClaim(t.lvl,"free"))n++;
    if(bpCanClaim(t.lvl,"gold"))n++;
  }
  return n;
}

function bpQuestClaimableCount(){
  let n=0;
  for(let d of BP_QUEST_DEFS){let q=__dependencies.progress.nt.bp.quests[d.id];if(q&&!q.c&&q.p>=d.goal)n++;}
  return n;
}

function bpTotalBadge(){return bpClaimableCount()+bpQuestClaimableCount()}

function bpSyncBadges(){
  let tot=bpTotalBadge();
  let pip=__dependencies.Ye("#tabs button[data-t=pase] .bp-pip");
  if(pip){pip.textContent=tot?String(tot):"";pip.hidden=!tot;}
  let mini=__dependencies.Ye("#bp-mini");
  if(mini){
    let pct=__dependencies.progress.nt.bp.lvl>=BP_MAX?1:Math.min(1,__dependencies.progress.nt.bp.xp/BP_XP_PER);
    mini.querySelector("b").lastChild.textContent="T1";
    mini.querySelector("em").textContent=__dependencies.progress.nt.bp.lvl>=BP_MAX?`Nv. ${BP_MAX} MÁX`:`Nv. ${__dependencies.progress.nt.bp.lvl} · ${__dependencies.progress.nt.bp.xp}/${BP_XP_PER}`;
    mini.querySelector(".bp-mb i").style.transform=`scaleX(${pct})`;
    mini.querySelector(".bp-mc").textContent=tot?String(tot):"";
  }
  let lt=__dependencies.Ye("#lobby-title-tag");
  if(lt){lt.textContent=__dependencies.progress.nt.bp.activeTitle?`«${bpTitleName(__dependencies.progress.nt.bp.activeTitle)}»`:""}
  let qt=__dependencies.Ye("#bp-qt-cnt");
  if(qt){let qc=bpQuestClaimableCount();qt.textContent=qc?String(qc):"";}
}

function bpConfetti(xPct=50,yPct=45,count=28){
  let fx=__dependencies.Ye("#bp-fx");if(!fx)return;
  let cols=["#ffd21f","#f5248c","#1490d8","#17a34f","#ff7417","#ffffff","#bb58ff"];
  for(let i=0;i<count;i++){
    let p=document.createElement("i");
    p.className="bp-conf";
    let ang=Math.random()*Math.PI*2, spd=70+Math.random()*210;
    p.style.left=xPct+"%";p.style.top=yPct+"%";
    p.style.background=cols[i%cols.length];
    p.style.width=(7+Math.random()*7)+"px";
    p.style.height=(7+Math.random()*9)+"px";
    p.style.setProperty("--dx",(Math.cos(ang)*spd).toFixed(0)+"px");
    p.style.setProperty("--dy",(Math.sin(ang)*spd-60).toFixed(0)+"px");
    p.style.setProperty("--rot",(Math.random()*720-360).toFixed(0)+"deg");
    fx.append(p);
    setTimeout(()=>p.remove(),1100);
  }
}

function bpToast(msg){
  let el=__dependencies.Ye("#bp-toast");if(!el)return;
  el.textContent=msg;el.classList.remove("in");void el.offsetWidth;el.classList.add("in");
}

function bpEmblemSVG(rw,large=false){
  if(rw.k==="coins"){
    let s=large?128:38;
    let fs=large?40:14;
    return `<div class="bp-coin-emb${large?" lg":""}" style="display:flex;flex-direction:column;align-items:center;justify-content:center;gap:${large?4:1}px;width:100%;height:100%;min-height:0;overflow:hidden">
      <svg viewBox="0 0 80 80" width="${s}" height="${s}" aria-hidden="true" style="filter:drop-shadow(0 ${large?6:2}px 0 rgba(29,11,31,.55));flex:0 1 auto;width:auto;height:auto;max-width:${large?"56%":"62%"};max-height:${large?"68%":"64%"}">
        ${large?'<ellipse cx="40" cy="52" rx="30" ry="12" fill="#9a4e00" opacity=".45"/>':''}
        <circle cx="40" cy="40" r="35" fill="#1d0b1f"/>
        <circle cx="40" cy="40" r="31" fill="#ffd21f"/>
        <circle cx="33" cy="31" r="19" fill="#ffe985" opacity=".55"/>
        <circle cx="40" cy="40" r="24" fill="#ffae00" stroke="#fff7cf" stroke-width="2.5"/>
        <path fill="#fff7cf" d="M40 21c10 0 15 6.4 15 15 0 10.6-6.2 19.2-15 19.2S25 46.6 25 36c0-8.6 5-15 15-15zm-8.5 13c1 4.4 4.5 6 7.2 4-.4-3.6-3.2-5.2-7.2-4zm17 0c-4-1.2-6.8.4-7.2 4 2.7 2 6.2.4 7.2-4zM35.8 45h8.4v3.4h-8.4z"/>
      </svg>
      <b style="flex:none;font:400 ${large?"clamp(18px,4.8vh,38px)":"clamp(10px,1.45vh,13px)"}/.95 var(--slab);color:#fff;-webkit-text-stroke:${large?'.1em':'.12em'} #1d0b1f;paint-order:stroke fill;text-shadow:0 ${large?4:1.5}px 0 #1d0b1f;line-height:1">+${rw.amt}</b>
    </div>`;
  }
  if(rw.k==="title"){
    if(large){
      return `<div style="display:flex;flex-direction:column;align-items:center;gap:12px;max-width:92%;text-align:center">
        <span style="display:inline-flex;align-items:center;gap:6px;padding:4px 12px 5px;border-radius:99px;background:#f5248c;color:#fff;border:2px solid #fff;font:700 11.5px/1 var(--txt);letter-spacing:.1em;text-transform:uppercase;box-shadow:0 3px 0 #1d0b1f">★ Título de Lobby</span>
        <div style="position:relative;padding:15px 24px 16px;background:linear-gradient(155deg,#2a0d36,#16061b);color:#ffd21f;border:4px solid #fff;border-radius:14px;transform:skewX(-9deg);box-shadow:6px 8px 0 rgba(29,11,31,.72)">
          <span style="display:block;transform:skewX(9deg);font:400 clamp(22px,2.5vw,32px)/1.02 var(--slab);text-transform:uppercase;text-shadow:0 3px 0 #000">«${rw.name}»</span>
        </div>
        <span style="font:700 12px/1 var(--txt);color:#1d0b1f;background:rgba(255,255,255,.88);padding:5px 12px;border-radius:7px;letter-spacing:.04em">Se luce debajo de tu nivel en el Lobby</span>
      </div>`;
    }
    return `<div style="display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;width:100%;height:100%;padding-bottom:2px">
      <div style="padding:3px 7px 4px;background:#1d0b1f;color:#ffd21f;border:2px solid #fff;border-radius:6px;transform:skewX(-9deg);box-shadow:2px 2px 0 rgba(29,11,31,.55);display:inline-flex;align-items:center;gap:3px">
        <span style="transform:skewX(9deg);font:400 9.5px/1 var(--slab);text-transform:uppercase;letter-spacing:.03em">★ Título</span>
      </div>
    </div>`;
  }
  if(rw.k==="frame"){
    let isPicado=rw.id==="picado";
    let border=isPicado?"repeating-linear-gradient(135deg,#f5248c 0 12px,#ffd21f 12px 24px,#1490d8 24px 36px,#17a34f 36px 48px,#ff7417 48px 60px)":"linear-gradient(135deg,#ffe04d 0%,#ff7417 48%,#f5248c 100%)";
    let sz=large?142:48;
    let pad=large?11:5;
    return `<div style="display:flex;flex-direction:column;align-items:center;justify-content:center;gap:${large?10:2}px">
      <div style="position:relative;width:${sz}px;height:${sz}px;border-radius:${large?20:10}px;padding:${pad}px;background:${border};box-shadow:0 ${large?8:3}px 0 rgba(29,11,31,.62);display:grid;place-items:center">
        <div style="width:100%;height:100%;border-radius:${large?12:6}px;background:radial-gradient(circle at 50% 35%,#3f1a4d,#1d0b1f);display:grid;place-items:center;border:${large?3:1.5}px solid #fff">
          <svg viewBox="0 0 24 24" width="${large?68:24}" height="${large?68:24}" fill="#ffd21f" aria-hidden="true"><path d="M12 3c4.4 0 7 3.2 7 7.6 0 5.4-3.1 10.4-7 10.4S5 16 5 10.6C5 6.2 7.6 3 12 3zM8.2 10c.5 2.4 2.4 3.2 3.8 2.2-.3-2-1.7-2.8-3.8-2.2zm7.6 0c-2.1-.6-3.5.2-3.8 2.2 1.4 1 3.3.2 3.8-2.2z"/></svg>
        </div>
      </div>
      ${large?`<span style="font:700 12px/1 var(--txt);color:#1d0b1f;background:rgba(255,255,255,.9);padding:5px 12px;border-radius:7px;letter-spacing:.04em;text-transform:uppercase">Marco coleccionable</span>`:''}
    </div>`;
  }
  return "";
}

function _atlasImg(k){
  let manager=globalThis.__TRES_CAIDAS_ASSETS__;
  if(manager)return manager.getAtlasRecord(k);
  let e=_atlasCache[k];if(e)return e;
  let art=bpGetArt(),u=(art.s&&art.s[k])||"";if(!u)return null;
  let im=new Image,rec={im,ok:!1,bad:!1};_atlasCache[k]=rec;im.src=u;
  let done=()=>{rec.ok=!0},fail=()=>{rec.ok=!0,rec.bad=!0};
  if(im.decode)im.decode().then(done).catch(fail);else{im.onload=done;im.onerror=fail}
  return rec
}

function _atlasDraw(i){
  let rc=_atlasImg(i.atlasKey);
  // A missing atlas is not a pending load: use the existing 3D fallback.
  if(!rc){i.atlasKey="";return-1}
  if(!rc.ok)return 0;
  if(rc.bad||!rc.im.naturalWidth||!rc.im.naturalHeight){i.atlasKey="";return-1}
  let r=i.cv.clientWidth,a=i.cv.clientHeight;if(!r||!a)return 0;
  let l=Math.min(Math.max(1.3,Math.min(2,devicePixelRatio)),720/Math.max(r,a));
  let nw=Math.max(8,Math.round(r*l/8)*8),nh=Math.max(8,Math.round(a*l/8)*8);
  let sw=rc.im.naturalWidth,sh=rc.im.naturalHeight;
  if(sw<nw||sh<nh||Math.abs(sw/sh-nw/nh)>.01){i.atlasKey="";return-1}
  if(i.cv.width!==nw)i.cv.width=nw;if(i.cv.height!==nh)i.cv.height=nh;
  let cx=i.cv.getContext("2d");cx.clearRect(0,0,nw,nh);cx.drawImage(rc.im,0,0,nw,nh);return 1
}

function bpGetArt(){
  if(globalThis.__TRES_CAIDAS_ART__){_bpArt=globalThis.__TRES_CAIDAS_ART__;return _bpArt}
  if(_bpArt)return _bpArt;
  let el=document.getElementById("bp-art-data");
  if(!el)return {m:{},b:{},c:{},s:{}};
  try{_bpArt=JSON.parse(el.textContent||"{}")}catch(e){_bpArt={m:{},b:{},c:{},s:{}}}
  el.textContent="";
  return _bpArt;
}

function bpPaintCardBg(cv,rw,whoIdx){
  if(!cv)return;
  let dpr=Math.min(1.25,devicePixelRatio||1);
  let w=Math.max(16,Math.round((cv.clientWidth||120)*dpr));
  let h=Math.max(16,Math.round((cv.clientHeight||90)*dpr));
  let key=`${rw.k}:${rw.id||rw.amt}:${rw.r}:${whoIdx}:${w}x${h}`;
  if(cv.dataset.bgk===key)return;
  cv.dataset.bgk=key;
  if(cv.width!==w)cv.width=w;if(cv.height!==h)cv.height=h;
  let cached=bpBgCache.get(key);
  if(cached){
    bpBgCache.delete(key);bpBgCache.set(key,cached);
    cv.getContext("2d").drawImage(cached,0,0);
    return;
  }
  __dependencies.Oy(cv,rw.k==="t"||rw.k==="f"?rw.id:"original",rw.r,whoIdx,__dependencies._t[whoIdx]);
  let snap=document.createElement("canvas");
  snap.width=w;snap.height=h;snap.getContext("2d").drawImage(cv,0,0);
  if(bpBgCache.size>=BP_BG_MAX)bpBgCache.delete(bpBgCache.keys().next().value);
  bpBgCache.set(key,snap);
}

function bpBuildTrack(){
  if(bpBuilt)return;
  bpBuilt=true;
  let grid=__dependencies.Ye("#bp-grid");
  for(let t of BP_TIERS){
    let col=t.lvl;
    let node=document.createElement("div");
    node.className="bp-node"+(t.lvl===BP_MAX?" final":"");
    node.style.gridColumn=String(col);
    node.dataset.lvl=String(t.lvl);
    node.innerHTML=`<span><em>${t.lvl===BP_MAX?__dependencies.Aa.corona:""}${t.lvl}</em></span>`;
    grid.append(node);

    for(let lane of ["free","gold"]){
      let rw=t[lane];
      let whoIdx=rw.k==="t"?(__dependencies.or(rw.id).who??0):rw.k==="f"?(__dependencies.po(rw.id).who??1):(t.lvl%6);
      let btn=document.createElement("button");
      btn.type="button";
      btn.className=`bp-card ${lane} r${rw.r}${t.lvl===BP_MAX?" final":""}`;
      btn.style.gridColumn=String(col);
      btn.dataset.lvl=String(t.lvl);
      btn.dataset.lane=lane;
      let is3d=(rw.k==="t"||rw.k==="f");
      btn.innerHTML=`<span class="bp-ccu">
        <span class="bp-cart">
          <canvas class="bg"></canvas>
          ${is3d?'<img class="mu" alt="" decoding="async" draggable="false">':`<span class="bp-emblem">${bpEmblemSVG(rw,false)}</span>`}
        </span>
        <span class="bp-ins">${__dependencies.e0[rw.r]}</span>
        <span class="bp-st"></span>
        ${rw.excl?'<span class="bp-excl-dot">EXCLUSIVO</span>':""}
        <span class="bp-ctx"><span>${rw.name}</span></span>
      </span>`;
      btn.onclick=()=>{
        __dependencies.It.snd("tick");
        bpSel.lvl=t.lvl;bpSel.lane=lane;bpSel.cast=whoIdx;
        bpRenderSpot();bpUpdateCardStates();
      };
      grid.append(btn);
      let bgCv=btn.querySelector("canvas.bg"),muImg=btn.querySelector("img.mu");
      let loadCard=()=>{
        if(btn.dataset.bpLoaded)return;
        btn.dataset.bpLoaded="1";
        bpPaintCardBg(bgCv,rw,whoIdx);
        if(is3d && muImg){
          let src=bpGetArt().m?.[rw.k+":"+rw.id];
          if(src){
            muImg.src=src;
          }else if(__dependencies.It?.photo){
            let cv=document.createElement("canvas");cv.className="mu";
            muImg.replaceWith(cv);
            __dependencies.It.photo(cv,__dependencies.By(rw.k,rw.k==="t"?__dependencies.or(rw.id):__dependencies.po(rw.id),whoIdx,false),"",()=>bpPaintCardBg(bgCv,rw,whoIdx));
          }
        }
      };
      btn._bpLoad=loadCard;
    }
  }
  let sc=__dependencies.Ye("#bp-scroll");
  if(typeof IntersectionObserver!=="undefined" && sc){
    let io=new IntersectionObserver(entries=>{
      for(let en of entries){
        if(!en.isIntersecting)continue;
        en.target._bpLoad?.();
        io.unobserve(en.target);
      }
    },{root:sc,rootMargin:"0px 180px 0px 180px",threshold:0.01});
    __dependencies.Ea(".bp-card",grid).forEach(c=>io.observe(c));
    window._bpIO=io;
  }else{
    __dependencies.Ea(".bp-card",grid).forEach(c=>c._bpLoad?.());
  }

  __dependencies.Ea("#bp-subtabs button").forEach(b=>{
    b.onclick=()=>{__dependencies.It.snd("tick");bpSetView(b.dataset.v);};
  });
  __dependencies.Ye("#bp-prev").onclick=()=>{__dependencies.It.snd("tick");__dependencies.Ye("#bp-scroll").scrollBy({left:-280,behavior:"smooth"})};
  __dependencies.Ye("#bp-next").onclick=()=>{__dependencies.It.snd("tick");__dependencies.Ye("#bp-scroll").scrollBy({left:280,behavior:"smooth"})};
  __dependencies.Ye("#bp-jump").onclick=()=>{__dependencies.It.snd("tick");bpScrollToLvl(__dependencies.progress.nt.bp.lvl)};
  __dependencies.Ye("#bp-scroll").addEventListener("wheel",e=>{
    if(Math.abs(e.deltaY)>Math.abs(e.deltaX)){e.preventDefault();e.currentTarget.scrollLeft+=e.deltaY*1.25;}
  },{passive:false});
  __dependencies.Ye("#bp-claim-all").onclick=bpClaimAll;
  __dependencies.Ye("#bp-gold-btn").onclick=bpOpenModal;
  __dependencies.Ye("#bp-buy-lvl").onclick=bpBuyTier;
  __dependencies.Ye("#bp-sim-xp").onclick=()=>{bpAddXP(150,"¡+150 XP!");__dependencies.It.snd("join",1);__dependencies.bpRender();};
  __dependencies.Ye("#bp-mclose").onclick=()=>bpCloseModal();
  __dependencies.Ye("#bp-mclose2").onclick=()=>bpCloseModal();
  __dependencies.Ye("#bp-mbuy").onclick=()=>{
    if(__dependencies.progress.nt.bp.gold){bpCloseModal();return;}
    if(__dependencies.progress.nt.coins<BP_GOLD_COST){__dependencies.It.snd("tick");bpToast("¡Te faltan fichas!");return;}
    __dependencies.progress.nt.coins-=BP_GOLD_COST;
    bpUnlockGold(false);
    bpCloseModal();
  };
  __dependencies.Ye("#bp-mtry").onclick=()=>{bpUnlockGold(true);bpCloseModal();};
  __dependencies.Ye("#bp-modal").addEventListener("close",()=>{typeof __dependencies._pruneIa==="function"&&__dependencies._pruneIa()});
  __dependencies.Ye("#bp-modal").addEventListener("cancel",e=>{e.preventDefault();bpCloseModal()});
}

function bpScrollToLvl(lvl){
  let sc=__dependencies.Ye("#bp-scroll"), el=__dependencies.Ye(`.bp-card[data-lvl="${lvl}"][data-lane="free"]`);
  if(!sc||!el)return;
  sc.scrollTo({left:Math.max(0,el.offsetLeft-sc.clientWidth/2+el.offsetWidth/2),behavior:"smooth"});
}

function bpSetView(v){
  bpSel.view=v;
  __dependencies.Ea("#bp-subtabs button").forEach(b=>{
    let on=b.dataset.v===v;
    b.classList.toggle("on",on);b.setAttribute("aria-selected",String(on));
  });
  __dependencies.Ye("#pase").dataset.view=v;
  __dependencies.Ye("#bp-view-track").hidden=v!=="track";
  __dependencies.Ye("#bp-view-quests").hidden=v!=="quests";
  if(v==="quests")__dependencies.bpRenderQuests();
  else bpRenderSpot();
}

function bpUpdateCardStates(){
  const icCheck='<svg viewBox="0 0 24 24"><path d="M9 16.2 4.8 12l-1.4 1.4L9 19 21 7l-1.4-1.4z"/></svg>';
  const icLock='<svg viewBox="0 0 24 24"><path d="M17 10V7a5 5 0 0 0-10 0v3H5v11h14V10h-2zm-8-3a3 3 0 0 1 6 0v3H9V7z"/></svg>';
  __dependencies.Ea("#bp-grid .bp-node").forEach(n=>{
    let l=+n.dataset.lvl;
    n.classList.toggle("reached",l<__dependencies.progress.nt.bp.lvl);
    n.classList.toggle("current",l===__dependencies.progress.nt.bp.lvl);
  });
  let fill=__dependencies.Ye("#bp-rail-fill");
  if(fill){
    let frac=__dependencies.progress.nt.bp.lvl>=BP_MAX?1:((__dependencies.progress.nt.bp.lvl-1)+Math.min(1,__dependencies.progress.nt.bp.xp/BP_XP_PER))/(BP_MAX-1);
    fill.style.transform=`scaleX(${Math.max(0,Math.min(1,frac)).toFixed(4)})`;
  }
  __dependencies.Ea("#bp-grid .bp-card").forEach(c=>{
    let l=+c.dataset.lvl, lane=c.dataset.lane;
    let claimed=bpIsClaimed(l,lane), ready=bpCanClaim(l,lane), goldLock=(lane==="gold"&&!__dependencies.progress.nt.bp.gold);
    let locked=!claimed&&!ready;
    c.classList.toggle("claimed",claimed);
    c.classList.toggle("ready",ready);
    c.classList.toggle("locked",locked);
    c.classList.toggle("gold-lock",goldLock&&l<=__dependencies.progress.nt.bp.lvl);
    c.classList.toggle("sel",l===bpSel.lvl&&lane===bpSel.lane);
    let st=c.querySelector(".bp-st");
    st.innerHTML=claimed?icCheck:icLock;
  });
  __dependencies.Ye("#bp-free-cnt").textContent=`${__dependencies.progress.nt.bp.claimedFree.length}/${BP_MAX}`;
  let gLbl=__dependencies.Ye("#bp-gold-lane-lbl"), gCnt=__dependencies.Ye("#bp-gold-cnt");
  gLbl.classList.toggle("on",__dependencies.progress.nt.bp.gold);
  gCnt.textContent=__dependencies.progress.nt.bp.gold?`${__dependencies.progress.nt.bp.claimedGold.length}/${BP_MAX}`:"Bloq.";
  __dependencies.Ye("#bp-lvl-lbl").textContent=`Nv. ${__dependencies.progress.nt.bp.lvl}`;
  let xpFill=__dependencies.progress.nt.bp.lvl>=BP_MAX?1:Math.min(1,__dependencies.progress.nt.bp.xp/BP_XP_PER);
  __dependencies.Ye("#bp-xp-fill").style.transform=`scaleX(${xpFill})`;
  __dependencies.Ye("#bp-xp-txt").textContent=__dependencies.progress.nt.bp.lvl>=BP_MAX?`MÁXIMO`:`${__dependencies.progress.nt.bp.xp}/${BP_XP_PER} XP`;
  let prog=__dependencies.Ye("#bp-prog");
  prog.setAttribute("aria-valuemin","1");prog.setAttribute("aria-valuemax",String(BP_MAX));prog.setAttribute("aria-valuenow",String(__dependencies.progress.nt.bp.lvl));
  let cc=bpClaimableCount(), ca=__dependencies.Ye("#bp-claim-all");
  ca.hidden=cc===0;ca.textContent=`Reclamar (${cc})`;
  let gb=__dependencies.Ye("#bp-gold-btn");
  gb.classList.toggle("owned",__dependencies.progress.nt.bp.gold);
  gb.innerHTML=__dependencies.progress.nt.bp.gold?`${__dependencies.Aa.corona}<span>Pase Oro activo</span>`:`${__dependencies.Aa.corona}<span>Pase Oro · ${BP_GOLD_COST}</span>`;
  let bl=__dependencies.Ye("#bp-buy-lvl");
  bl.hidden=__dependencies.progress.nt.bp.lvl>=BP_MAX;
  bl.innerHTML=`+1 Nivel · ${__dependencies.Jd(BP_TIER_COST)}`;
  bpSyncBadges();
}

function bpRenderSpot(){
  let rw=bpRewardAt(bpSel.lvl,bpSel.lane);if(!rw)return;
  let root=__dependencies.Ye("#pase"), spot=__dependencies.Ye("#bp-spot"), bgCv=__dependencies.Ye("#bp-spot-bg"), muCv=__dependencies.Ye("#bp-spot-mu"), emb=__dependencies.Ye("#bp-spot-emb");
  let info=__dependencies.Ye("#bp-info"), [cl,md,hd]=__dependencies.zr[rw.r];
  spot.className=`bp-spot r${rw.r}`;
  ["--cl","--md","--hd"].forEach((k,i)=>{spot.style.setProperty(k,[cl,md,hd][i]);info.style.setProperty(k,[cl,md,hd][i]);});
  root.style.setProperty("--bp-c",cl);root.style.setProperty("--bp-m",md);root.style.setProperty("--bp-d",hd);

  let lanePill=__dependencies.Ye("#bp-spot-lane");
  lanePill.className=`bp-lane-pill ${bpSel.lane}`;
  lanePill.innerHTML=bpSel.lane==="gold"?`${__dependencies.Aa.corona}<span>Pase Oro</span>`:`<span>Gratis</span>`;
  __dependencies.Ye("#bp-spot-excl").hidden=!rw.excl;
  __dependencies.Ye("#bp-spot-lvl span").textContent=`Nivel ${bpSel.lvl}`;

  let claimed=bpIsClaimed(bpSel.lvl,bpSel.lane), ready=bpCanClaim(bpSel.lvl,bpSel.lane), goldLock=(bpSel.lane==="gold"&&!__dependencies.progress.nt.bp.gold);
  let stEl=__dependencies.Ye("#bp-spot-st");
  stEl.className="bp-state-stamp "+(claimed?"claimed":ready?"ready":"locked");
  stEl.textContent=claimed?"Reclamado":ready?"¡Disponible!":goldLock?"Requiere Pase Oro":`Desbloquea Nv. ${bpSel.lvl}`;

  let is3d=(rw.k==="t"||rw.k==="f"), muImg=__dependencies.Ye("#bp-spot-img");
  let castWrap=__dependencies.Ye("#bp-cast"), castRow=__dependencies.Ye("#bp-cast-row"), castNm=__dependencies.Ye("#bp-cast-name");
  if(is3d){
    emb.hidden=true;
    let art=bpGetArt();
    let item=rw.k==="t"?__dependencies.or(rw.id):__dependencies.po(rw.id);
    let defWho=item.who??(rw.k==="t"?0:1);
    let who=bpSel.cast??defWho;
    if(castNm)castNm.textContent=__dependencies.Ii(__dependencies._t[who].name);
    let preSrc=(who===defWho)?art.m?.[rw.k+":"+rw.id]:null;
    let rwKey=`${rw.k}:${rw.id}:${who}`;
    bpPaintCardBg(bgCv,rw,who);
    if(preSrc && muImg){
      muCv.hidden=true;muCv.__bpSeq=(muCv.__bpSeq||0)+1;
      muImg.hidden=false;
      if(muImg.dataset.rk!==rwKey){muImg.dataset.rk=rwKey;muImg.src=preSrc;}
    }else{
      if(muImg)muImg.hidden=true;
      muCv.hidden=false;
      if(__dependencies.It?.photo && muCv.dataset.rk!==rwKey){
        muCv.dataset.rk=rwKey;
        muCv.__bpSeq=(muCv.__bpSeq||0)+1;
        __dependencies.It.photo(muCv,__dependencies.By(rw.k,item,who,false),"",()=>bpPaintCardBg(bgCv,rw,who));
      }
    }
    castWrap.hidden=false;
    if(!castRow.children.length){
      __dependencies.Ri.forEach(p=>{
        let b=document.createElement("button");
        b.type="button";b.className="bp-cast-btn";b.dataset.p=String(p);
        b.style.setProperty("--c",__dependencies._t[p].main);
        b.title=__dependencies.Ii(__dependencies._t[p].name);b.setAttribute("aria-label",`Ver en ${__dependencies.Ii(__dependencies._t[p].name)}`);
        let im=document.createElement("img");im.alt="";im.decoding="async";im.draggable="false";
        b.append(im);
        b.onclick=()=>{__dependencies.It.snd("join",p);bpSel.cast=p;bpRenderSpot();};
        castRow.append(b);
      });
    }
    let thumbKey=`${rw.k}:${rw.id}`;
    let needThumbs=castRow.dataset.tk!==thumbKey;
    castRow.dataset.tk=thumbKey;
    for(let b of castRow.children){
      let p=+b.dataset.p;
      b.classList.toggle("on",p===who);
      if(needThumbs){
        let el=b.firstElementChild;
        let tSrc=rw.k==="t"?art.c?.[rw.id+"_"+p]:art.b?.[String(p)];
        if(tSrc && el.tagName==="IMG"){
          if(el.getAttribute("src")!==tSrc)el.src=tSrc;
        }else if(__dependencies.It?.photo){
          let cv=el.tagName==="CANVAS"?el:document.createElement("canvas");
          if(cv!==el){cv.width=cv.height=64;el.replaceWith(cv);}
          __dependencies.It.photo(cv,[{c:p,t:rw.k==="t"?rw.id:__dependencies.progress.nt.wear.t[p],yaw:.2,d:5.4,y:1.6}],__dependencies._t[p].bg);
        }
      }
    }
  }else{
    if(muImg)muImg.hidden=true;
    muCv.hidden=true;emb.hidden=false;castWrap.hidden=true;emb.dataset.kind=rw.k;
    let embKey=`${rw.k}:${rw.id||rw.amt}`;
    if(emb.dataset.ek!==embKey){emb.dataset.ek=embKey;emb.innerHTML=bpEmblemSVG(rw,true);}
    bpPaintCardBg(bgCv,rw,bpSel.lvl%6);
  }

  let kLabel={t:"Traje",f:"Festejo",coins:"Fichas",title:"Título",frame:"Marco"}[rw.k];
  __dependencies.Ye("#bp-info-rar").innerHTML=`${__dependencies.e0[rw.r]}<span>${kLabel} · ${__dependencies.pm[rw.r]}</span>`;
  let metaEl=__dependencies.Ye("#bp-info-meta");
  if(metaEl)metaEl.textContent=bpSel.lvl===BP_MAX?"Gran Final · Nivel 12":`Nivel ${bpSel.lvl} de ${BP_MAX}`;
  __dependencies.Ye("#bp-info-name").textContent=rw.name;
  __dependencies.Ye("#bp-info-desc").textContent=rw.desc;

  let acts=__dependencies.Ye("#bp-actions");acts.innerHTML="";
  let addBtn=(label,cls,fn,dis=false)=>{
    let b=document.createElement("button");b.type="button";b.className=cls;b.innerHTML=label;
    if(dis)b.setAttribute("aria-disabled","true");
    b.onclick=fn;acts.append(b);return b;
  };
  if(ready){
    addBtn("¡Reclamar recompensa!","big",()=>bpClaim(bpSel.lvl,bpSel.lane));
  }else if(claimed){
    if(rw.k==="t"||rw.k==="f"){
      let targetWho=bpSel.cast??0;
      let isOn=__dependencies.progress.nt.wear[rw.k][targetWho]===rw.id;
      addBtn(isOn?`✓ Equipado en ${__dependencies.Ii(__dependencies._t[targetWho].name)}`:`Equipar en ${__dependencies.Ii(__dependencies._t[targetWho].name)}`,isOn?"big ok":"big",()=>{
        __dependencies.progress.Cm(targetWho,rw.k,rw.id);__dependencies.It.snd("join",targetWho);bpToast("¡EQUIPADO!");bpRenderSpot();__dependencies.Vi();
      });
    }else if(rw.k==="title"){
      let isOn=__dependencies.progress.nt.bp.activeTitle===rw.id;
      addBtn(isOn?"✓ Título activo":"Usar en Lobby",isOn?"big ok":"big",()=>{
        __dependencies.progress.nt.bp.activeTitle=isOn?"":rw.id;__dependencies.progress.zu();__dependencies.It.snd("join",0);bpBumpQ("d_equip",1);bpSyncBadges();bpRenderSpot();
      });
    }else if(rw.k==="frame"){
      let isOn=__dependencies.progress.nt.bp.activeFrame===rw.id;
      addBtn(isOn?"✓ Marco activo":"Activar marco",isOn?"big ok":"big",()=>{
        __dependencies.progress.nt.bp.activeFrame=isOn?"":rw.id;__dependencies.progress.zu();__dependencies.It.snd("join",1);bpBumpQ("d_equip",1);bpRenderSpot();
      });
    }else{
      addBtn("✓ Ya reclamado","big ok",()=>{},true);
    }
  }else if(goldLock){
    addBtn(`${__dependencies.Aa.corona}<span>Desbloquear Pase Oro · ${BP_GOLD_COST}</span>`,"big gold",bpOpenModal);
  }else{
    addBtn(`Subir a Nv. ${bpSel.lvl}`,"big",()=>{bpSetView("quests")},true);
  }
  if(is3d){
    addBtn("Probar en 3D","flat",()=>{
      let item=rw.k==="t"?__dependencies.or(rw.id):__dependencies.po(rw.id);
      __dependencies.eg(rw.k,item);
    });
  }
}

function bpGrant(rw){
  if(rw.k==="coins"){__dependencies.progress.nt.coins+=rw.amt;}
  else if(rw.k==="t"||rw.k==="f"){if(!__dependencies.progress.cr(rw.k,rw.id))__dependencies.progress.nt.own[rw.k].push(rw.id);}
  else if(rw.k==="title"){if(!__dependencies.progress.nt.bp.titles.includes(rw.id))__dependencies.progress.nt.bp.titles.push(rw.id);if(!__dependencies.progress.nt.bp.activeTitle)__dependencies.progress.nt.bp.activeTitle=rw.id;}
  else if(rw.k==="frame"){if(!__dependencies.progress.nt.bp.frames.includes(rw.id))__dependencies.progress.nt.bp.frames.push(rw.id);if(!__dependencies.progress.nt.bp.activeFrame)__dependencies.progress.nt.bp.activeFrame=rw.id;}
}

function bpClaim(lvl,lane){
  if(!bpCanClaim(lvl,lane))return false;
  let rw=bpRewardAt(lvl,lane);
  (lane==="free"?__dependencies.progress.nt.bp.claimedFree:__dependencies.progress.nt.bp.claimedGold).push(lvl);
  bpGrant(rw);
  bpBumpQ("q_claim",1);
  __dependencies.progress.zu();
  __dependencies.It.snd("fanfare");
  bpConfetti(32,42,30);
  bpToast(rw.k==="coins"?`+${rw.amt} FICHAS!`:`¡${rw.name.toUpperCase()}!`);
  bpUpdateCardStates();bpRenderSpot();__dependencies.Vi();
  return true;
}

function bpClaimAll(){
  let n=0;
  for(let t of BP_TIERS){
    for(let lane of ["free","gold"]){
      if(bpCanClaim(t.lvl,lane)){
        (lane==="free"?__dependencies.progress.nt.bp.claimedFree:__dependencies.progress.nt.bp.claimedGold).push(t.lvl);
        bpGrant(t[lane]);
        bpBumpQ("q_claim",1);
        n++;
      }
    }
  }
  if(!n)return;
  __dependencies.progress.zu();__dependencies.It.snd("fanfare");bpConfetti(50,45,46);bpToast(`¡${n} RECOMPENSAS!`);
  bpUpdateCardStates();bpRenderSpot();__dependencies.Vi();
}

function bpAddXP(amount,msg){
  if(amount<=0)return;
  let oldLvl=__dependencies.progress.nt.bp.lvl;
  __dependencies.progress.nt.bp.xp+=amount;
  while(__dependencies.progress.nt.bp.xp>=BP_XP_PER&&__dependencies.progress.nt.bp.lvl<BP_MAX){
    __dependencies.progress.nt.bp.xp-=BP_XP_PER;__dependencies.progress.nt.bp.lvl++;
  }
  if(__dependencies.progress.nt.bp.lvl>=BP_MAX)__dependencies.progress.nt.bp.xp=BP_XP_PER;
  __dependencies.progress.zu();
  if(__dependencies.progress.nt.bp.lvl>oldLvl){
    __dependencies.It.snd("fanfare");
    bpConfetti(50,35,44);
    bpToast(`¡NIVEL ${__dependencies.progress.nt.bp.lvl}!`);
  }else if(msg){
    bpToast(msg);
  }
  bpSyncBadges();
}

function bpBuyTier(){
  if(__dependencies.progress.nt.bp.lvl>=BP_MAX)return;
  if(__dependencies.progress.nt.coins<BP_TIER_COST){__dependencies.It.snd("tick");bpToast(`FALTAN ${BP_TIER_COST-__dependencies.progress.nt.coins} FICHAS`);return;}
  __dependencies.progress.nt.coins-=BP_TIER_COST;
  __dependencies.progress.nt.bp.lvl=Math.min(BP_MAX,__dependencies.progress.nt.bp.lvl+1);
  if(__dependencies.progress.nt.bp.lvl>=BP_MAX)__dependencies.progress.nt.bp.xp=BP_XP_PER;
  __dependencies.progress.zu();
  __dependencies.It.snd("fanfare");bpConfetti(50,40,36);bpToast(`¡NIVEL ${__dependencies.progress.nt.bp.lvl}!`);
  bpSel.lvl=__dependencies.progress.nt.bp.lvl;
  bpUpdateCardStates();bpRenderSpot();bpScrollToLvl(__dependencies.progress.nt.bp.lvl);__dependencies.Vi();
}

function bpUnlockGold(demo=false){
  if(__dependencies.progress.nt.bp.gold)return;
  __dependencies.progress.nt.bp.gold=true;__dependencies.progress.zu();
  __dependencies.It.snd("fanfare");bpConfetti(50,38,52);
  bpToast(demo?"¡PASE ORO (PRUEBA)!":"¡PASE ORO ACTIVO!");
  bpUpdateCardStates();bpRenderSpot();__dependencies.Vi();
}

function bpCloseModal(){
  let d=__dependencies.Ye("#bp-modal");if(!d)return;
  d.close();
  typeof __dependencies._pruneIa==="function"&&__dependencies._pruneIa();
}

function bpOpenModal(){
  let dlg=__dependencies.Ye("#bp-modal");if(!dlg)return;
  let show=__dependencies.Ye("#bp-mshow");show.innerHTML="";
  let featured=[
    {k:"t",id:"panteon",lbl:"Nv. 12 · Exclusivo"},
    {k:"t",id:"cempasuchil",lbl:"Nv. 7 · Exclusivo"},
    {k:"f",id:"maroma",lbl:"Nv. 11 · Leyenda"}
  ];
  for(let f of featured){
    let it=f.k==="t"?__dependencies.or(f.id):__dependencies.po(f.id);
    let card=document.createElement("div");card.className="bp-mcard";
    card.innerHTML=`<canvas class="bg"></canvas><canvas class="mu"></canvas><span>${f.lbl}</span><b>${it.name}</b>`;
    show.append(card);
    let [bgCv,muCv]=card.querySelectorAll("canvas");
    __dependencies.It?.photo&&__dependencies.It.photo(muCv,__dependencies.By(f.k,it,it.who??0,false),"",()=>bpPaintCardBg(bgCv,{k:f.k,id:f.id,r:it.r},it.who??0));
  }
  let mstatus=__dependencies.Ye("#bp-mstatus"), mbuy=__dependencies.Ye("#bp-mbuy"), mtry=__dependencies.Ye("#bp-mtry");
  if(__dependencies.progress.nt.bp.gold){
    mstatus.textContent="¡Ya tienes el Pase Oro activo en la Temporada 1! Todas las recompensas doradas que alcances son tuyas.";
    mbuy.innerHTML="✓ Activo";mbuy.setAttribute("aria-disabled","true");mtry.hidden=true;
  }else if(__dependencies.progress.nt.coins>=BP_GOLD_COST){
    mstatus.textContent=`Tienes ${__dependencies.progress.nt.coins} fichas. Al activar te quedarán ${__dependencies.progress.nt.coins-BP_GOLD_COST}.`;
    mbuy.innerHTML=`Activar por ${__dependencies.Jd(BP_GOLD_COST)}`;mbuy.removeAttribute("aria-disabled");mtry.hidden=true;
  }else{
    mstatus.textContent=`Tienes ${__dependencies.progress.nt.coins} fichas (te faltan ${BP_GOLD_COST-__dependencies.progress.nt.coins}). Reclama misiones, lucha en el ring o actívalo en modo prueba para ver todas las recompensas.`;
    mbuy.innerHTML=`Necesitas ${BP_GOLD_COST}`;mbuy.setAttribute("aria-disabled","true");mtry.hidden=false;
  }
  __dependencies.It.snd("tick");
  dlg.showModal();
}

function bpBumpQ(id,amt=1){
  let d=BP_QUEST_DEFS.find(x=>x.id===id);if(!d)return;
  let q=__dependencies.progress.nt.bp.quests[id]||(__dependencies.progress.nt.bp.quests[id]={p:0,c:0});
  if(q.c)return;
  q.p=Math.min(d.goal,q.p+amt);
  __dependencies.progress.zu();bpSyncBadges();
}

function bpOnMatch(winnerIdx,rounds,secs,xp){
  bpBumpQ("d_play",1);
  bpBumpQ("q_match",1);
  if(winnerIdx>=0)bpBumpQ("q_win",1);
  if(__dependencies.Ln[__dependencies.Ws]?.id==="panteon")bpBumpQ("q_panteon",1);
  bpAddXP(Math.max(40,Math.round(xp*1.25)));
}

export const __bindings = {
  get BP_MAX() { return BP_MAX; },
  set BP_MAX(value) { BP_MAX = value; },
  get BP_QUEST_DEFS() { return BP_QUEST_DEFS; },
  set BP_QUEST_DEFS(value) { BP_QUEST_DEFS = value; },
  get _atlasDraw() { return _atlasDraw; },
  set _atlasDraw(value) { _atlasDraw = value; },
  get bpAddXP() { return bpAddXP; },
  set bpAddXP(value) { bpAddXP = value; },
  get bpBuildTrack() { return bpBuildTrack; },
  set bpBuildTrack(value) { bpBuildTrack = value; },
  get bpBumpQ() { return bpBumpQ; },
  set bpBumpQ(value) { bpBumpQ = value; },
  get bpCanClaim() { return bpCanClaim; },
  set bpCanClaim(value) { bpCanClaim = value; },
  get bpClaim() { return bpClaim; },
  set bpClaim(value) { bpClaim = value; },
  get bpClaimAll() { return bpClaimAll; },
  set bpClaimAll(value) { bpClaimAll = value; },
  get bpConfetti() { return bpConfetti; },
  set bpConfetti(value) { bpConfetti = value; },
  get bpGetArt() { return bpGetArt; },
  set bpGetArt(value) { bpGetArt = value; },
  get bpOnMatch() { return bpOnMatch; },
  set bpOnMatch(value) { bpOnMatch = value; },
  get bpRenderSpot() { return bpRenderSpot; },
  set bpRenderSpot(value) { bpRenderSpot = value; },
  get bpScrollToLvl() { return bpScrollToLvl; },
  set bpScrollToLvl(value) { bpScrollToLvl = value; },
  get bpSel() { return bpSel; },
  set bpSel(value) { bpSel = value; },
  get bpSetView() { return bpSetView; },
  set bpSetView(value) { bpSetView = value; },
  get bpSyncBadges() { return bpSyncBadges; },
  set bpSyncBadges(value) { bpSyncBadges = value; },
  get bpUnlockGold() { return bpUnlockGold; },
  set bpUnlockGold(value) { bpUnlockGold = value; },
  get bpUpdateCardStates() { return bpUpdateCardStates; },
  set bpUpdateCardStates(value) { bpUpdateCardStates = value; },
};

export function initializeBattlePass(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  BP_DATA = globalThis.__TRES_CAIDAS_DATA__.battlePass;
  BP_MAX = BP_DATA.max;
  BP_XP_PER = BP_DATA.xpPer;
  BP_GOLD_COST = BP_DATA.goldCost;
  BP_TIER_COST = BP_DATA.tierCost;
  BP_TIERS = BP_DATA.tiers;
  BP_QUEST_DEFS = BP_DATA.quests;
  if(!__dependencies.progress.nt.bp||typeof __dependencies.progress.nt.bp!=="object"){__dependencies.progress.nt.bp=bpDefaultState()}else{
  let def=bpDefaultState();
  __dependencies.progress.nt.bp.lvl=Math.max(1,Math.min(BP_MAX,(__dependencies.progress.nt.bp.lvl|0)||1));
  __dependencies.progress.nt.bp.xp=Math.max(0,(__dependencies.progress.nt.bp.xp|0)||0);
  __dependencies.progress.nt.bp.gold=!!__dependencies.progress.nt.bp.gold;
  __dependencies.progress.nt.bp.claimedFree=Array.isArray(__dependencies.progress.nt.bp.claimedFree)?__dependencies.progress.nt.bp.claimedFree:[];
  __dependencies.progress.nt.bp.claimedGold=Array.isArray(__dependencies.progress.nt.bp.claimedGold)?__dependencies.progress.nt.bp.claimedGold:[];
  __dependencies.progress.nt.bp.titles=Array.isArray(__dependencies.progress.nt.bp.titles)?__dependencies.progress.nt.bp.titles:[];
  __dependencies.progress.nt.bp.frames=Array.isArray(__dependencies.progress.nt.bp.frames)?__dependencies.progress.nt.bp.frames:[];
  __dependencies.progress.nt.bp.activeTitle=typeof __dependencies.progress.nt.bp.activeTitle==="string"?__dependencies.progress.nt.bp.activeTitle:"";
  __dependencies.progress.nt.bp.activeFrame=typeof __dependencies.progress.nt.bp.activeFrame==="string"?__dependencies.progress.nt.bp.activeFrame:"";
  __dependencies.progress.nt.bp.quests={...def.quests,...(__dependencies.progress.nt.bp.quests||{})};
}
  bpSel = {lvl:3,lane:"free",cast:3,view:"track"};
  bpBuilt = false;
  bpTitleName = id=>{for(let t of BP_TIERS)for(let l of ["free","gold"])if(t[l].k==="title"&&t[l].id===id)return t[l].name;return ""};
  bpRewardAt = (lvl,lane)=>BP_TIERS.find(t=>t.lvl===lvl)?.[lane];
  bpIsClaimed = (lvl,lane)=>(lane==="free"?__dependencies.progress.nt.bp.claimedFree:__dependencies.progress.nt.bp.claimedGold).includes(lvl);
  bpCanClaim = (lvl,lane)=>{
  if(bpIsClaimed(lvl,lane))return false;
  if(lvl>__dependencies.progress.nt.bp.lvl)return false;
  if(lane==="gold"&&!__dependencies.progress.nt.bp.gold)return false;
  return true;
};
  _bpArt = null;
  _atlasCache = {};
  bpBgCache = new Map();
  BP_BG_MAX = 28;
}
