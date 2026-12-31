/**
 * Extracted battlePassView system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;


function bpRenderQuests(){
  let dWrap=__dependencies.ui.Ye("#bp-q-daily"), sWrap=__dependencies.ui.Ye("#bp-q-season");
  if(!dWrap||!sWrap)return;
  dWrap.innerHTML="";sWrap.innerHTML="";
  let doneCnt=0, readyCnt=0, xpAvail=0;
  for(let d of __dependencies.battlePass.BP_QUEST_DEFS){
    let q=__dependencies.progress.nt.bp.quests[d.id]||(__dependencies.progress.nt.bp.quests[d.id]={p:0,c:0});
    let done=q.p>=d.goal, claimed=!!q.c;
    if(claimed)doneCnt++;
    else{xpAvail+=d.xp;if(done)readyCnt++;}
    let pct=Math.min(100,Math.round(q.p/d.goal*100));
    let card=document.createElement("article");
    card.className="bp-quest"+(claimed?" claimed":done?" done":"");
    card.innerHTML=`
      <div class="bp-qico"><svg viewBox="0 0 24 24" aria-hidden="true">${d.ico}</svg></div>
      <div class="bp-qinfo">
        <b>${d.name}</b>
        <small>${d.desc}</small>
        <div class="bp-qbar-wrap"><div class="bp-qbar"><i style="width:${pct}%"></i></div><em>${q.p}/${d.goal}</em></div>
      </div>
      <div class="bp-qact">
        <span class="bp-xpchip">+${d.xp} XP</span>
      </div>`;
    let act=card.querySelector(".bp-qact");
    if(claimed){
      act.insertAdjacentHTML("beforeend",`<span class="bp-qcheck"><svg viewBox="0 0 24 24"><path d="M9 16.2 4.8 12l-1.4 1.4L9 19 21 7l-1.4-1.4z"/></svg>Hecho</span>`);
    }else if(done){
      let btn=document.createElement("button");btn.type="button";btn.className="bp-qbtn";btn.textContent="¡Reclamar!";
      btn.onclick=()=>{
        q.c=1;__dependencies.battlePass.bpAddXP(d.xp,`+${d.xp} XP!`);__dependencies.ui.It.snd("fanfare");__dependencies.battlePass.bpConfetti(55,48,26);
        bpRenderQuests();__dependencies.battlePass.bpUpdateCardStates();
      };
      act.append(btn);
    }else{
      let btn=document.createElement("button");btn.type="button";btn.className="bp-qbtn sim";btn.textContent="+1 Progreso";
      btn.title="Avanza este reto para probar la interfaz";
      btn.onclick=()=>{
        __dependencies.ui.It.snd("join",2);__dependencies.battlePass.bpBumpQ(d.id,1);bpRenderQuests();__dependencies.battlePass.bpUpdateCardStates();
      };
      act.append(btn);
    }
    (d.grp==="daily"?dWrap:sWrap).append(card);
  }
  let qDone=__dependencies.ui.Ye("#bp-qs-done"), qReady=__dependencies.ui.Ye("#bp-qs-ready"), qXp=__dependencies.ui.Ye("#bp-qs-xp");
  if(qDone)qDone.textContent=`${doneCnt}/${__dependencies.battlePass.BP_QUEST_DEFS.length}`;
  if(qReady)qReady.textContent=String(readyCnt);
  if(qXp)qXp.textContent=`+${xpAvail.toLocaleString("es-MX")} XP`;
}

function bpSelectTier(lvl,lane="free"){
  __dependencies.battlePass.bpSel.lvl=Math.max(1,Math.min(__dependencies.battlePass.BP_MAX,lvl));
  __dependencies.battlePass.bpSel.lane=lane;
  __dependencies.battlePass.bpBuildTrack();__dependencies.battlePass.bpSetView("track");__dependencies.battlePass.bpUpdateCardStates();__dependencies.battlePass.bpRenderSpot();
  requestAnimationFrame(()=>__dependencies.battlePass.bpScrollToLvl(__dependencies.battlePass.bpSel.lvl));
}

function bpKeyNav(dir){
  if(__dependencies.battlePass.bpSel.view==="quests")return;
  if(dir==="left"){__dependencies.battlePass.bpSel.lvl=Math.max(1,__dependencies.battlePass.bpSel.lvl-1);__dependencies.ui.It.snd("tick");__dependencies.battlePass.bpUpdateCardStates();__dependencies.battlePass.bpRenderSpot();__dependencies.battlePass.bpScrollToLvl(__dependencies.battlePass.bpSel.lvl);}
  else if(dir==="right"){__dependencies.battlePass.bpSel.lvl=Math.min(__dependencies.battlePass.BP_MAX,__dependencies.battlePass.bpSel.lvl+1);__dependencies.ui.It.snd("tick");__dependencies.battlePass.bpUpdateCardStates();__dependencies.battlePass.bpRenderSpot();__dependencies.battlePass.bpScrollToLvl(__dependencies.battlePass.bpSel.lvl);}
  else if(dir==="up"){__dependencies.battlePass.bpSel.lane="free";__dependencies.ui.It.snd("tick");__dependencies.battlePass.bpUpdateCardStates();__dependencies.battlePass.bpRenderSpot();}
  else if(dir==="down"){__dependencies.battlePass.bpSel.lane="gold";__dependencies.ui.It.snd("tick");__dependencies.battlePass.bpUpdateCardStates();__dependencies.battlePass.bpRenderSpot();}
  else if(dir==="jump"){__dependencies.battlePass.bpCanClaim(__dependencies.battlePass.bpSel.lvl,__dependencies.battlePass.bpSel.lane)&&__dependencies.battlePass.bpClaim(__dependencies.battlePass.bpSel.lvl,__dependencies.battlePass.bpSel.lane);}
  else if(dir==="dash"){__dependencies.ui.Hr();}
}

function bpRender(){
  __dependencies.photos._bpEnsureInputShield();
  /* v2.9.1: idle Yu flush handled by m_() cooldown + hidden/match hooks */
  __dependencies.battlePass.bpBuildTrack();
  __dependencies.battlePass.bpBumpQ("d_visit",1);
  __dependencies.battlePass.bpSetView(__dependencies.battlePass.bpSel.view);
  __dependencies.battlePass.bpUpdateCardStates();
  requestAnimationFrame(()=>__dependencies.battlePass.bpScrollToLvl(__dependencies.progress.nt.bp.lvl));
}

export const __bindings = {
  get bpKeyNav() { return bpKeyNav; },
  set bpKeyNav(value) { bpKeyNav = value; },
  get bpRender() { return bpRender; },
  set bpRender(value) { bpRender = value; },
  get bpRenderQuests() { return bpRenderQuests; },
  set bpRenderQuests(value) { bpRenderQuests = value; },
  get bpSelectTier() { return bpSelectTier; },
  set bpSelectTier(value) { bpSelectTier = value; },
};

export function initializeBattlePassView(__injectedDependencies) {
  __dependencies = __injectedDependencies;

}
