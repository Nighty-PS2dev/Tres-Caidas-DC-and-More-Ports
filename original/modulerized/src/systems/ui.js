/**
 * Extracted ui system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let Ye;
let Tt;
let Bu;
let Ii;
let Py;
let Fm;
let Bl;
let n3;
let Om;
let Lm;
let Yd;
let i3;
let Im;
let Pm;
let Iy;
let Nm;
let s3;
let r3;
let wa;
let Dm;
let Xd;
let Um;
let a3;
let o3;
let fg;
let Gu;
let Vu;
let vo;
let Ly;
let cI;
let ku;
let Dy;
let Uy;
let Fy;
let Ta;
let Hu;
let Zm;
let Jm;
let l3;
let Ny;
let c3;
let u3;
let Ea;
let Gi;
let Aa;
let h3;
let jm;
let ct;
let f3;
let It;
let tg;
let ng;
let Wn;
let Jd;
let d3;
let e0;
let p3;
let By;
let ky;
let Km;
let lg;
let zy;
let bt;
let x3;
let v3;
let y3;
let _3;
let Gl;
let Hy;
let Gy;
let n0;
let M3;
let S3;

function zm(n){[0,1,2].forEach(e=>{let t=Tt("article","card"),i=Tt("h3","","Jugador "+(e+1)),s=Tt("p"),r=Tt("div","keys"),a=Tt("div","dp"),l=Tt("div","act"),o={},c=h=>{let f=Tt("button","k");return o[h]=f,f.onclick=p=>{p.stopPropagation(),__dependencies.input.Ul(),f.classList.add("cap"),f.textContent="\u2026",f.blur(),__dependencies.input.bm(e,h,()=>{kl(),n()})},f};a.append(c("up"),c("left"),c("down"),c("right"));for(let[h,f]of[["jump","Salto"],["dash","Tope"]]){let p=Tt("div","ak");p.append(Tt("span","",f),c(h)),l.append(p)}r.append(a,l),t.append(i,s,r),Ye("#cards").append(t);let u={K:o,was:{},paintKeys(){for(let h of __dependencies.input._a){let f=__dependencies.input.Br(__dependencies.input.bs[e][h]);o[h].classList.remove("cap"),o[h].textContent=f,o[h].setAttribute("aria-label",`Jugador ${e+1}: cambiar tecla de ${{up:"arriba",left:"izquierda",down:"abajo",right:"derecha",jump:"salto",dash:"tope"}[h]}, ahora ${f}`)}},paint(){s.textContent=__dependencies.input.ri[e]>=0?`Mando ${__dependencies.input.ri[e]+1}`:""}};Fm.push(u)}),kl()}

function kl(){Fm.forEach(n=>{n.paint(),n.paintKeys()})}

function Bm(n,e){__dependencies.modes.Ci.forEach((t,i)=>{let s=Tt("div","m"),r=__dependencies.presentation.zs[i],a=Ii(t.name).split(" "),l=Tt("button","mh",`<span class="tap"><canvas></canvas><canvas class="mu"></canvas></span><span class="lom">${__dependencies.presentation.$v[i]}<b>${Ii(t.name).replace(" "," <br>")}</b></span><em></em>`),o=Tt("div","fd"),c=Tt("div","chips");for(let h of[s,o])for(let f of["a","b","c","n"])h.style.setProperty("--"+f,r[f]);o.style.setProperty("--c",r.t||r.c),o.style.setProperty("--k",i3[t.id]),s.dataset.m=t.id,l.setAttribute("role","radio"),l.onclick=()=>{n(i),l.blur()},o.append(Tt("h2","mn",a.map(h=>`<span data-t="${h}">${h}</span>`).join(" "))),c.setAttribute("role","group"),c.setAttribute("aria-label","Duraci\xF3n");let u=t.opts.map((h,f)=>{let p=Tt("button","chip",`<b>${h}</b>`+(t.id==="tiempo"||t.id==="cinturon"?`<i>${t.unit(h).split(" ")[1]}</i>`:""));return p.setAttribute("aria-label",t.unit(h)),p.onclick=()=>{e(f),p.blur()},c.append(p),p});u.length?o.append(c):o.classList.add("solo"),s.append(l),Ye("#mlist").append(s),Ye("#fal").append(o),Yd.push({r:s,b:l,d:o,s:l.querySelector("em"),chips:u,cv:l.querySelectorAll("canvas")})})}

function Hl(){Yd.forEach((n,e)=>{let t=e===__dependencies.modes.gn.i,i=__dependencies.modes.Ci[e];n.r.classList.toggle("on",t),n.b.setAttribute("aria-checked",String(t)),n.d.inert=!t,n.d.classList.toggle("on",t),n.s.textContent=i.unit(i.opts[__dependencies.modes.gn.opt[e]]),n.chips.forEach((s,r)=>{s.classList.toggle("on",r===__dependencies.modes.gn.opt[e]),s.setAttribute("aria-pressed",String(r===__dependencies.modes.gn.opt[e]))})}),Ye("#mTxt").textContent=__dependencies.modes.Ci[__dependencies.modes.gn.i].text,Ye("#mOp").hidden=!__dependencies.modes.Ci[__dependencies.modes.gn.i].opts.length}

function km(n,e){let t=Ye("#fal");(n.w!==Im||n.h!==Pm)&&(Im=n.w,Pm=n.h,t.style.setProperty("--lw",Im+"px"),t.style.setProperty("--lh",Pm+"px")),e!==Iy&&(Yd[__dependencies.modes.gn.i].d.style.transform=Iy=e)}

function Hm(n,e){Yd.forEach((t,i)=>{let s=n[(i+1)%n.length],[r,a]=t.cv;e(a,[{c:s,t:__dependencies.progress.nt.wear.t[s],...__dependencies.presentation.Zv[i]}],"",()=>{let l=Math.min(1.5,900/Math.max(r.clientWidth,r.clientHeight));r.width=Math.max(8,r.clientWidth*l),r.height=Math.max(8,r.clientHeight*l),__dependencies.presentation.Jv(r,i)})})}

function Gm(){wa.hidden=__dependencies.st.mode!=="tiempo"&&__dependencies.st.mode!=="infinito",Dm="",Ye("#hud").classList.toggle("clk",!wa.hidden),Bl.forEach((e,t)=>{if(e.e.hidden=!__dependencies.at[t].on,!__dependencies.at[t].on)return;Lm(e.e,t),e.img.src=Py[__dependencies.ht[t]],e.name.textContent=__dependencies.ni(t).name,e.st="-",e.val=null;let i=__dependencies.st.mode==="rondas"||__dependencies.st.mode==="vidas"?__dependencies.st.goal:__dependencies.st.mode==="cinturon"?1:0;e.p.innerHTML="<i></i>".repeat(i),e.pips=[...e.p.children],e.p.className="pips"+(__dependencies.st.mode==="cinturon"?" bar":""),e.n.hidden=__dependencies.st.mode==="rondas"||__dependencies.st.mode==="vidas",e.e.classList.remove("has")}),Um.forEach((e,t)=>Lm(e,t));let n=__dependencies.at.filter(e=>e.on);Um.forEach((e,t)=>{e.hidden=!__dependencies.at[t].on;let i=n.indexOf(__dependencies.at[t]);e.className="zone "+(i===0?"bl":i===n.length-1?"br":"tl")}),Xd=!0}

function $d(){if(document.fonts&&document.fonts.status==="loading")return!1;let n=!1;return Bl.forEach(e=>{e.nm.style.removeProperty("font-size");let t=e.nm.clientWidth;if(t>0){n=!0;let i=parseFloat(getComputedStyle(e.nm).fontSize)||18,s=i*.55,r=document.createRange();r.selectNodeContents(e.nm);let a=r.getBoundingClientRect().width;if(a>t+.5){let l=Math.max(s,i*(t-1.5)/a);e.nm.style.fontSize=l.toFixed(2)+"px",r.selectNodeContents(e.nm);let o=r.getBoundingClientRect().width;o>t&&(e.nm.style.fontSize=Math.max(s,l*(t-1)/o).toFixed(2)+"px")}}}),n}

function Vm(){for(let n=0;n<3;n++){let e=Fm[n];for(let t of __dependencies.input._a){let i=n3[n][t];e.was[t]!==i&&(e.was[t]=i,e.K[t].classList.toggle("d",i))}}}

function Wm(){[0,1,2].forEach(n=>{let e=Tt("div","pl");e.innerHTML=`<img alt=""><div><b><small>J${n+1}</small><span></span></b><span class="pips"></span><em></em></div><strong></strong><u></u>`,Ye("#hud").append(e),Bl.push({e,img:e.querySelector("img"),name:e.querySelector("b span"),nm:e.querySelector("b"),em:e.querySelector("em"),u:e.querySelector("u"),p:e.querySelector(".pips"),n:e.querySelector("strong"),pips:[],val:null,st:"",bar:-1})}),wa=Tt("div","clock"),wa.hidden=!0,Ye("#hud").prepend(wa),document.fonts?.ready&&document.fonts.ready.then(()=>{Xd=!0})}

function Zd(n=-1){__dependencies.st.mode==="rondas"&&(Bl.forEach((e,t)=>e.pips.forEach((i,s)=>{i.className=s<__dependencies.at[t].caidas?t===n&&s===__dependencies.at[t].caidas-1?"w new":"w":""})),n>=0&&setTimeout(()=>Bl[n].pips.forEach(e=>e.classList.remove("new")),650))}

function qm(){Xd&&$d()&&(Xd=!1);for(let n=0;n<3;n++){let e=__dependencies.at[n],t=Bl[n],i=__dependencies.st.respawn&&e.lives!==0,s=e.on?e.out?i?"b":__dependencies.Pe.over?"o":"oh":e.pu>=0?"p"+e.pu:"":"";s!==t.st&&(t.st=s,t.e.classList.toggle("out",e.out),t.e.classList.toggle("pu",e.pu>=0&&!e.out),t.em.textContent=s==="b"?"Ya regresa":s==="oh"?"Avienta jitomates":s==="o"?"Fuera":e.out?"En el p\xFAblico":e.pu>=0?s3[e.pu]:"");let r=e.pu>=0&&!e.out?Math.round(e.puT/r3[e.pu]*60)/60:0;if(r!==t.bar&&(t.bar=r,t.u.style.transform=`scaleX(${r})`),!e.on||__dependencies.st.mode==="rondas")continue;if(__dependencies.st.mode==="vidas"){e.lives!==t.val&&(t.pips.forEach((l,o)=>{l.className=o<e.lives?"w":""}),t.val=e.lives);continue}let a=Math.floor(e.pts);if(a!==t.val&&(t.val!==null&&a!==t.val&&__dependencies.st.mode!=="cinturon"&&(t.n.classList.remove("up"),t.n.offsetWidth,t.n.classList.add("up")),t.val=a,t.n.textContent=a<0?"\u2212"+-a:a,__dependencies.st.mode==="cinturon"&&t.pips[0].style.setProperty("--p",a/__dependencies.st.goal)),__dependencies.st.mode==="cinturon"){let l=__dependencies.Pe.holder===n;l!==t.h&&(t.h=l,t.e.classList.toggle("has",l))}}if(!wa.hidden){let n=__dependencies.Pe.golden?"0:00":Nm(__dependencies.Pe.clock);n!==Dm&&(Dm=n,wa.textContent=n,wa.classList.toggle("hot",__dependencies.st.mode==="tiempo"&&__dependencies.Pe.clock<=10))}}

function Pi(n,e="",t=1.6,i=!1){let s=Ye("#banner");s.classList.remove("in"),s.classList.toggle("top",!!i),s.classList.toggle("win",i==="win"),s.firstElementChild.textContent=n,s.lastElementChild.textContent=e,s.firstElementChild.style.fontSize=n.length>11?`min(${(200/n.length).toFixed(1)}vw,31vh)`:"",s.style.setProperty("--d",t+"s"),s.offsetWidth,s.classList.add("in")}

function Xm(n,e){Ye("#champ .prize").innerHTML=e.coins?`+${e.coins} fichas${e.ups?`. Subieron de nivel: +${e.ups*100} m\xE1s`:""}`:"";let t=__dependencies.ni(n),i=Ye("#champ h2"),s=__dependencies.Pe.tie?"EMPATE":t.name,r=__dependencies.modes.ji(),a=__dependencies.st.mode==="infinito",l=c=>__dependencies.st.mode==="rondas"?c.caidas:__dependencies.st.mode==="vidas"?c.lives:Math.floor(c.pts);i.textContent=s,i.style.setProperty("--fit",Math.min(1,7.6/s.length)),Ye("#champ p").textContent=__dependencies.Pe.tie?`Nadie se despeg\xF3 en ${Nm(__dependencies.Pe.clock)} de lucha`:`Jugador ${n+1}, ${t.f?"campeona":"campe\xF3n"} ${a?`tras ${Nm(__dependencies.Pe.clock)} de lucha`:r.title(__dependencies.st.goal)}`,Ye("#champ th:nth-child(2)").textContent=r.col;let o=Ye("#champ tbody");o.innerHTML="",[0,1,2].filter(c=>__dependencies.at[c].on).sort((c,u)=>(u===n)-(c===n)||l(__dependencies.at[u])-l(__dependencies.at[c])||__dependencies.at[u].tumbados-__dependencies.at[c].tumbados).forEach(c=>{let u=__dependencies.at[c],h=Tt("tr","",`<td><small>J${c+1}</small>${__dependencies.ni(c).name}</td><td>${l(u)<0?"\u2212"+-l(u):l(u)}</td><td>${u.tumbados}</td><td>${u.topes}</td><td>${u.planchas}</td>`);Lm(h,c),o.append(h)}),Ye("#champ").hidden=!1}

function Ym(){Bu&&(Ye("#touch").hidden=!1,[0,1,2].forEach(n=>{let e=Tt("div","zone",'<div class="stick"><i><b class="kb"></b></i></div><button class="tj" type="button">'+a3+'Salto</button><button class="td" type="button">'+o3+"Tope</button>");Ye("#touch").append(e),Um.push(e),e.dataset.j="J"+(n+1);let t=e.firstElementChild,i=t.firstElementChild,kb=i.firstElementChild,s=__dependencies.input.Hd[n],r=-1,rc=null,dz=.14,invDz=1/(1-dz),cacheRect=()=>{let c=i.getBoundingClientRect();rc={cx:c.left+c.width*.5,cy:c.top+c.height*.5,rad:Math.max(18,c.width*.42),mv:c.width*.26}},a=o=>{if(!rc)cacheRect();let h=(o.clientX-rc.cx)/rc.rad,f=(o.clientY-rc.cy)/rc.rad,p=Math.hypot(h,f);if(p>1){h/=p;f/=p;p=1}if(p<dz){s.x=s.y=0}else{let mag=(p-dz)*invDz;s.x=h/p*mag;s.y=f/p*mag}kb.style.transform="translate3d("+(h*rc.mv).toFixed(1)+"px,"+(f*rc.mv).toFixed(1)+"px,0)"},l=o=>{if(o&&o.pointerId!==r)return;r=-1,rc=null,s.x=s.y=0,t.classList.remove("on"),kb.style.transform="translate3d(0,0,0)"};t.addEventListener("pointerdown",o=>{if(r>=0)return;o.preventDefault();r=o.pointerId;t.classList.add("on");cacheRect();try{t.setPointerCapture(r)}catch{}a(o)},{passive:!1});t.addEventListener("pointermove",o=>{o.pointerId===r&&a(o)},{passive:!0});t.addEventListener("pointerup",l);t.addEventListener("pointercancel",l);t.addEventListener("lostpointercapture",l);let bindBtn=(sel,act)=>{let b=e.querySelector(sel),bp=-1,up=o=>{if(o&&bp>=0&&o.pointerId!==bp)return;bp=-1;b.classList.remove("press")};b.addEventListener("pointerdown",o=>{o.preventDefault();if(bp>=0)return;bp=o.pointerId;b.classList.add("press");try{b.setPointerCapture(bp)}catch{}try{navigator.vibrate&&navigator.vibrate(7)}catch{}__dependencies.input.go(n,act)},{passive:!1});b.addEventListener("pointerup",up);b.addEventListener("pointercancel",up);b.addEventListener("lostpointercapture",up)};bindBtn(".tj","jump");bindBtn(".td","dash")}))}

function Oy(n,e,t,i=0,s){if(t<0){let x=n.getContext("2d"),M=n.width,S=n.height,y=Ly(M,S)/2;x.save(),x.fillStyle=s.bg,x.fillRect(0,0,M,S),x.translate(M/2,S*.46),x.scale(y,y),x.fillStyle=x.strokeStyle="#fff",x.globalAlpha=.5,Ny[u3[i]](x),x.globalAlpha=.3,x.fillStyle=s.main;let w=M/y,_=.13;x.beginPath();for(let m=0;m<14;m++){let rr=_*.42*(1-m/14),yy=S*.54/y-m*_/2,ox=(m&1)*_/2;for(let b=-w;b<w;b+=_){let xx=b+ox;x.moveTo(xx+rr,yy);x.arc(xx,yy,rr,0,7)}}x.fill();x.restore();return}let r=n.getContext("2d"),a=n.width,l=n.height,o=Ly(a,l)/2,[c,u,h]=__dependencies.characters.zr[t];r.save(),r.fillStyle=u,r.fillRect(0,0,a,l),r.translate(a/2,l*.48),r.scale(o,o);let f=a/o,p=l/o,g=(x,M,S)=>{r.fillStyle=S;for(let y=0;y<x;y++){let w=M+y*ku/x,_=ku/x/4;Ta(r,[[0,0],[Vu(w-_)*4,Gu(w-_)*4],[Vu(w+_)*4,Gu(w+_)*4]])}},d=(x,M,S,y)=>{r.fillStyle=x;let w=.115;r.beginPath();for(let _=0;;_++){let m=M+_*w*.5;if(m>S)break;let b=y?(S-m)/(S-M):(m-M)/(S-M),rr=w*.4*b;if(rr<=0)continue;let ox=(_&1)*w/2;for(let P=-f+ox;P<f;P+=w){r.moveTo(P+rr,m);r.arc(P,m,rr,0,7)}}r.fill()},v=e==="rayo"?"#ff6fae":c3[i];if(t||(r.fillStyle="#f6ead0",r.fillRect(-f,-p,2*f,2*p),d(v,-.15,p*.6)),t===1&&(r.fillStyle=h,r.globalAlpha=.42,Ta(r,[[f,-p],[f,p],[-f*.62,p]]),r.globalAlpha=1),t===2&&(g(12,.13,"#7a1fd0"),d(h,-.1,p*.62)),t===3){g(16,.1,c);let x=r.createRadialGradient(0,0,.1,0,0,1.25);x.addColorStop(0,"#fff6c9"),x.addColorStop(1,"rgba(255,216,74,0)"),r.fillStyle=x,r.fillRect(-f,-p,2*f,2*p)}r.fillStyle=r.strokeStyle=t?c:v,r.globalAlpha=[1,.62,.72,.9][t],r.save(),Ny[e]?.(r),r.restore(),r.restore()}

function ig(n){It=n,Ea("[data-ic]").forEach(s=>{s.innerHTML=Aa[s.dataset.ic]}),h3.forEach((s,r)=>{let a=Tt("button","",Aa[s]);a.dataset.t=s,a.title=`${jm[s]} (${r+1})`,a.setAttribute("aria-label",jm[s]),s==="pase"&&a.append(Tt("span","bp-pip","")),Ye("#tabs").append(Wn(a,()=>It.tab(s)))}),Ye("#bp-mini")&&Wn(Ye("#bp-mini"),()=>It.tab("pase")),[0,1,2].forEach(s=>{let r=Tt("article","slot"),a=Tt("button","fig"),l=Tt("div","plate"),o=Tt("button","ar",Gi('<path d="M15 4 7 12l8 8"/>')),c=Tt("button","nm","<small></small><b></b><em></em>"),u=Tt("button","ar",Gi('<path d="m9 4 8 8-8 8"/>')),h=Tt("button","x",Gi('<path d="m6 6 12 12M18 6 6 18"/>')),f=Tt("p","ks");Wn(a,()=>__dependencies.input.Kt[s]?It.dress(s):It.enter(s)),Wn(o,()=>It.cycle(s,-1)),Wn(u,()=>It.cycle(s,1)),Wn(c,()=>__dependencies.input.Kt[s]?It.change(s):It.enter(s)),Wn(h,()=>It.leave(s)),h.setAttribute("aria-label",`Sacar al jugador ${s+1}`),o.setAttribute("aria-label",`Jugador ${s+1}: luchador anterior`),u.setAttribute("aria-label",`Jugador ${s+1}: luchador siguiente`),l.append(o,c,u,h),r.append(a,l,f),Ye("#slots").append(r),tg.push({s:r,fig:a,plate:l,a:o,z:u,x:h,ks:f,j:c.children[0],n:c.children[1],c:c.children[2],nm:c}),Ye("#who").append(Wn(Tt("button","",`J${s+1}`),()=>It.dress(s)))}),__dependencies.Ri.forEach(s=>{let r=__dependencies.geometry._t[s],a=Tt("button","r",'<img alt=""><i></i>');a.style.setProperty("--c",r.main),a.style.setProperty("--tc",r.tc),Wn(a,()=>It.pick(s)),Ye("#roster").append(a),ng.push({b:a,c:s,i:a.querySelector("i"),img:a.firstChild})});for(let[s,r]of f3){let a=Tt("button","cat",`<span class="ct"><b>${r}</b><small></small><em></em></span><span class="art"><canvas></canvas><canvas class="mu"></canvas></span>`),l=Tt("button","",r);a.dataset.k=l.dataset.k=s,Ye("#cats").append(Wn(a,()=>yo(s))),Ye("#secc").append(Wn(l,()=>{ct.cat!==s&&yo(s)}))}Wn(Ye("#rBack"),Hr),Wn(Ye("#pBack"),Hr),Wn(Ye("#aBack"),Hr);for(let[s,r]of[["destacado","Destacado"],["t","Trajes"],["f","Festejos"]]){let a=Tt("button","",r);a.dataset.k=s,Ye("#shelves").append(Wn(a,()=>{ct.shelf=s,It.snd("tick"),t0()}))}let e=Ye("#grid"),t=s=>{let r=s.target.closest?.(".it");r&&r!==t.b&&(t.b=r,r.tryOn?.())},i=()=>{t.b&&(t.b=null,Qm())};e.addEventListener("pointerover",s=>{s.pointerType==="mouse"&&t(s)}),e.addEventListener("focusin",t),e.addEventListener("pointerleave",s=>{s.pointerType==="mouse"&&i()}),e.addEventListener("focusout",s=>{e.contains(s.relatedTarget)||i()}),addEventListener("click",s=>{s.detail&&document.activeElement?.blur?.()},!0),addEventListener("pointerdown",()=>document.body.classList.remove("nav"),!0)}

function sg(n,e){let t=ng.find(i=>i.c===n);t.img.src=e}

function Vi(){let n=__dependencies.input.Kt.filter(Boolean).length,e=__dependencies.Am(),t=document.body.dataset.s==="mode"?"modo":ct.tab;Ye("#bar h1").textContent=bt?"Vista previa":jm[t],Ea("#tabs button").forEach(s=>{s.classList.toggle("on",s.dataset.t===t),s.setAttribute("aria-current",s.dataset.t===t?"page":"false")}),Ye("#nCoins").textContent=__dependencies.progress.nt.coins,Ye("#nCrowns").textContent=__dependencies.progress.nt.crowns.reduce((s,r)=>s+r,0),Ye("#bar").classList.toggle("pad",__dependencies.input.ri.some(s=>s>=0));let i=__dependencies.progress.qd(__dependencies.progress.nt.lvl);Ye("#lvl b").textContent="Nivel "+__dependencies.progress.nt.lvl,Ye("#lvl em").textContent=`${__dependencies.progress.nt.xp}/${i}`,Ye("#lvl i").style.transform=`scaleX(${__dependencies.progress.nt.xp/i})`,Ye("#lvl").setAttribute("aria-label",`Nivel ${__dependencies.progress.nt.lvl}, ${__dependencies.progress.nt.xp} de ${i}`),tg.forEach((s,r)=>{let a=__dependencies.input.Kt[r],l=__dependencies.ni(r),o=__dependencies.input.bs[r];s.s.classList.toggle("h",a),s.s.classList.toggle("next",e===r),s.plate.style.setProperty("--c",l.main),s.plate.style.setProperty("--tc",l.tc),s.a.hidden=s.z.hidden=s.x.hidden=!a,s.j.textContent=a?"J"+(r+1):`Jugador ${r+1}`,s.n.textContent=a?Ii(l.name):Bu?"Toca para entrar":"Entra con "+__dependencies.input.Br(o.jump);let c=a?__dependencies.progress.nt.crowns[__dependencies.ht[r]]:0;s.c.hidden=!c,s.c.innerHTML=c?Aa.corona+c:"",s.nm.setAttribute("aria-label",a?`Jugador ${r+1}, ${Ii(l.name)}${c?`, ${c} coronas`:""}. Elegir otro luchador`:`Entrar como jugador ${r+1}`),s.fig.setAttribute("aria-label",a?`Vestir al jugador ${r+1}`:`Entrar como jugador ${r+1}`),s.fig.title=a?"Vestidor":"",s.ks.innerHTML=Bu?"":__dependencies.input.ri[r]>=0?`<kbd>Mando ${__dependencies.input.ri[r]+1}</kbd>`:`<kbd>${d3(r)}</kbd><span><kbd>${__dependencies.input.Br(o.jump)}</kbd> salto</span><span><kbd>${__dependencies.input.Br(o.dash)}</kbd> tope</span>`});for(let s of ng){let r=__dependencies.kr(s.c);s.b.classList.toggle("t",r>=0),s.i.textContent=r>=0?"J"+(r+1):"",s.b.setAttribute("aria-pressed",String(r>=0)),s.b.title=Ii(__dependencies.geometry._t[s.c].name),s.b.setAttribute("aria-label",Ii(__dependencies.geometry._t[s.c].name)+(r>=0?`, elegido por el jugador ${r+1}`:e>=0?`, elegir para el jugador ${e+1}`:""))}Ye("#ready").textContent=__dependencies.ti.turn>=0?`Elige luchador para el Jugador ${__dependencies.ti.turn+1}`:["Elijan luchador","Falta otro jugador","Puede entrar uno m\xE1s","Los tres est\xE1n listos"][n],Ye("#bStart").setAttribute("aria-disabled",String(n<2)),__dependencies.battlePass.bpSyncBadges(),Ea("#who button").forEach((s,r)=>{let a=__dependencies.input.Kt[r];s.classList.toggle("on",r===ct.who),s.textContent=`J${r+1}${a?"":" +"}`,s.setAttribute("aria-pressed",String(r===ct.who)),s.setAttribute("aria-label",a?`Jugador ${r+1}`:`Entrar como jugador ${r+1}`)})}

function rg(n,e,t){let i=Ye("#star"),s=__dependencies.geometry._t[n];if(!i||!s)return;i.style.setProperty("--c",s.main),i.style.setProperty("--s",s.soft),i.children[0].textContent=e?`En esta esquina, J${t+1}`:"En esta esquina";let r=i.children[1];r.textContent=r.dataset.t=Ii(s.name),i.children[2].textContent=s.apodo,i.classList.remove("in"),i.offsetWidth,i.classList.add("in")}

function Kd(){tg.forEach(n=>{n.s.classList.contains("h")||(n.s.classList.remove("nudge"),n.s.offsetWidth,n.s.classList.add("nudge"))})}

function Qd(){bt=ct.see=null,It.fit()}

function ag(n){Qd(),ct.tab=n,Ea(".pane").forEach(e=>e.hidden=e.id!==n),n==="ropero"&&yo("",!0),n==="tienda"&&t0(),n==="pase"&&__dependencies.bpRender(),Vi()}

function _shopKey(n,e,trio,cls){if(n!=="t"&&n!=="f"&&n!=="p")return"";if(n==="p")return"p:feria";let s=trio?":trio":(cls&&cls.indexOf("alto")>=0?":alto":"");return n+":"+e.id+s}

function jd(n,e,{c:t,foot:i,on:s,tag:r,eye:a,cls:l="",q:o}){let c=e.r??3,u=__dependencies.geometry._t[t],h=n==="l",f=Tt("button",`it r${h?"l":c} ${l}${s?" on":""}`),p=Tt("span","cu"),g=Tt("span","art"),d=document.createElement("canvas"),v=document.createElement("canvas"),x=h?[u.bg,u.bg,u.deep]:__dependencies.characters.zr[c];return["--cl","--md","--hd"].forEach((M,S)=>f.style.setProperty(M,x[S])),v.className="mu",g.append(d,v),h||g.append(Tt("span","ins",e0[c])),p.append(g,Tt("span","tx",`<b>${e.name}</b><span class="ft">${i}</span>`)),a&&g.append(Tt("span","eye",Aa.ojo)),r&&g.append(Tt("span","tag",r)),f.append(p),h||(f.title=__dependencies.characters.pm[c]),It.photo(v,By(n,e,t,l.includes("trio")),"",()=>{d.__kyDone||(d.__kyDone=1,ky(d,h?-1:c,e.id,t))},_shopKey(n,e,l.includes("trio"),l)),requestAnimationFrame(()=>{d.isConnected&&d.offsetParent&&!d.__kyDone&&d.clientWidth>0&&(d.__kyDone=1,ky(d,h?-1:c,e.id,t))}),f}

function og(){bt||(ct.tab==="ropero"&&_o(),ct.tab==="tienda"&&t0())}

function m3(n){Ea(".cat").forEach(e=>{let t=e.dataset.k,i=t==="f"?__dependencies.characters.po(__dependencies.progress.nt.wear.f[n]):__dependencies.characters.or(__dependencies.progress.nt.wear.t[n]),s=__dependencies.geometry._t[n],r=t==="l",a=t==="t"?__dependencies.characters.Fr:__dependencies.characters.Or,l=r?[s.bg,s.bg,s.deep]:__dependencies.characters.zr[i.r],[o,c]=e.querySelectorAll("canvas");["--cl","--md","--hd"].forEach((u,h)=>e.style.setProperty(u,l[h])),e.querySelector("small").innerHTML=r?Ii(s.name):e0[i.r]+i.name,e.querySelector("em").textContent=r?`${__dependencies.geometry._t.length} luchadores`:`Tienes ${a.filter(u=>__dependencies.progress.cr(t,u.id)).length} de ${a.length}`,c.getContext("2d").clearRect(0,0,c.width,c.height),It.photo(c,By(t,i,n),"",()=>{o.__kyDone||(o.__kyDone=1,ky(o,r?-1:i.r,i.id,n))}),requestAnimationFrame(()=>{o.isConnected&&o.offsetParent&&!o.__kyDone&&o.clientWidth>0&&(o.__kyDone=1,ky(o,r?-1:i.r,i.id,n))})})}

function yo(n,e){ct.cat=n,e||It.snd("tick"),_o(),It.layout(),!e&&document.body.classList.contains("nav")&&cg()}

function g3(n,e){let t=lg(),i=Ye("#placa"),s=__dependencies.geometry._t[t];if(n==="l"||!n){i.children[0].textContent=Ii(s.name),i.children[1].textContent=s.apodo;return}let r=__dependencies.progress.nt.wear[n][t],a=e||(n==="t"?__dependencies.characters.or(r):__dependencies.characters.po(r));i.children[0].textContent=a.name,i.children[1].innerHTML=p3(a.r)+(a.id===r?"":__dependencies.progress.cr(n,a.id)?", es tuyo":", vista previa")}

function Qm(n,e){let t=lg();if(!bt){if(g3(e?n:ct.cat,e),!e)return It.fit();It.fit(t,n==="t"?e.id:__dependencies.progress.nt.wear.t[t],n==="f"?e.id:__dependencies.progress.nt.wear.f[t]),n==="f"&&It.turn()}}

function _o(){let n=ct.cat,e=lg(),t=Ye("#grid");if(Qm(),Ye("#cats").hidden=!!n,Ye("#shelf").hidden=!n,!n)return m3(e);let i=n==="t"?__dependencies.characters.Fr:__dependencies.characters.Or;if(t.dataset.k=n,t.textContent="",Ea("#secc button").forEach(s=>{s.classList.toggle("on",s.dataset.k===n),s.setAttribute("aria-pressed",String(s.dataset.k===n))}),Ye("#tengo").textContent=n==="l"?"":`Tienes ${i.filter(s=>__dependencies.progress.cr(n,s.id)).length} de ${i.length}`,n==="l"){__dependencies.Ri.forEach(s=>{let r=__dependencies.kr(s),a=r===ct.who,l=__dependencies.geometry._t[s];t.append(Wn(jd("l",{...__dependencies.characters.or(__dependencies.progress.nt.wear.t[s]),name:Ii(l.name)},{c:s,on:a,foot:r>=0?`Jugador ${r+1}`:"Libre"}),()=>{a||(__dependencies.yy(ct.who,s),It.changed(ct.who),zy(__dependencies.Ri.indexOf(s)))}))});return}i.forEach((s,r)=>{let a=__dependencies.progress.nt.wear[n][e]===s.id,l=__dependencies.progress.cr(n,s.id),o=jd(n,s,{c:e,on:a,foot:a?"Puesto":l?Km:s.bpOnly?`Pase Nv. ${s.bpTier}`:Jd(s.price),cls:(s.r===3?"hero":"")+(l?" mine":"")});o.tryOn=()=>Qm(n,s),t.append(Wn(o,()=>{if(!l)return eg(n,s);__dependencies.progress.Cm(e,n,s.id),It.wore(e),It.snd("join",e),zy(r)}))})}

function t0(){let n=Ye("#goods"),e=ct.shelf;n.dataset.k=e,Ea("#shelves button").forEach(i=>{i.classList.toggle("on",i.dataset.k===e),i.setAttribute("aria-pressed",String(i.dataset.k===e))}),n.textContent="";let t=(i,s,r)=>{let a=__dependencies.progress.cr(i,s.id);n.append(Wn(jd(i,s,{c:s.who,foot:a?Km:Jd(s.price),eye:!0,cls:(a?"mine ":"")+(r||(s.r===3?"trio":""))}),()=>eg(i,s)))};if(e==="destacado"){let i=[...__dependencies.characters.Il.t.map(o=>["t",o]),...__dependencies.characters.Il.f.map(o=>["f",o])],s=i.filter(([o,c])=>!__dependencies.progress.cr(o,c)),r=o=>o.reduce((c,[u,h])=>c+(u==="t"?__dependencies.characters.or(h):__dependencies.characters.po(h)).price,0),a=r(s),l=Math.round(a*__dependencies.characters.Il.off/10)*10;n.append(Wn(jd("p",{...__dependencies.characters.Il,r:2},{eye:!0,foot:s.length?`<s>${a}</s>${Jd(l)}`:Km,cls:"wide"+(s.length?"":" mine"),tag:s.length?`Ahorra ${a-l}`:""}),()=>eg("p",{...__dependencies.characters.Il,r:2})));for(let[o,c]of[["t","oro"],["f","maroma"],["t","flamas"],["t","medianoche"]])t(o,o==="t"?__dependencies.characters.or(c):__dependencies.characters.po(c),"alto")}else(e==="t"?__dependencies.characters.Fr:__dependencies.characters.Or).filter(i=>i.price&&!i.bpOnly).forEach(i=>t(e,i))}

function eg(n,e){let t=n==="p"?[...e.t.map(r=>["t",r]),...e.f.map(r=>["f",r])]:[[n,e.id]],i=ct.tab==="ropero"?ct.who:__dependencies.input.Kt.indexOf(!0),s=document.activeElement?.closest?.("#grid,#goods");bt=ct.see={k:n,it:e,parts:t,at:0,c:i>=0&&__dependencies.ht[i]>=0?__dependencies.ht[i]:n==="p"?3:e.who??0,r:e.r??3,back:s?[...s.children].indexOf(document.activeElement):-1},Ye("#"+ct.tab).hidden=!0,Ye("#ver").hidden=!1,It.snd("tick"),It.see(),Wu(),Vi(),document.body.classList.contains("nav")&&Ye("#ver .row button")?.focus({preventScroll:!0})}

function Wu(n=!0){let e=Ye("#ver"),t=e.querySelector(".row"),[i,s]=_3(),r=Ye("#vtxt"),a=y3(),l=document.activeElement,o=l?.closest?.("#vparts,#vcast"),c=o&&[...o.children].indexOf(l);if(e.querySelector("h2").textContent=bt.it.name,e.querySelector(".rar").innerHTML=`${e0[bt.r]}${{t:"Traje",f:"Festejo",p:"Paquete"}[bt.k]} ${["com\xFAn","raro","\xE9pico","de leyenda"][bt.r]}`,e.querySelector(".placa b").textContent=Ii(__dependencies.geometry._t[bt.c].name),e.style.setProperty("--cl",__dependencies.characters.zr[bt.r][0]),e.style.setProperty("--hd",__dependencies.characters.zr[bt.r][2]),n){let h=Ye("#vparts");h.hidden=bt.k!=="p",h.textContent="",bt.parts.forEach((p,g)=>{let d=Tt("button",g===bt.at?"on":"",v3(p));d.setAttribute("aria-pressed",String(g===bt.at)),h.append(Wn(d,()=>{bt.at=g,It.snd("tick"),It.turn(),Wu()}))});let f=Ye("#vcast");f.textContent="",__dependencies.Ri.forEach(p=>{let g=__dependencies.kr(p),d=Tt("button","r"+(p===bt.c?" on":"")),v=document.createElement("canvas"),x=__dependencies.geometry._t[p];v.width=v.height=150,d.style.setProperty("--c",x.main),d.title=Ii(x.name),d.setAttribute("aria-label",`Verlo en ${Ii(x.name)}`),d.setAttribute("aria-pressed",String(p===bt.c)),d.append(v,Tt("i","",g>=0?"J"+(g+1):"")),It.photo(v,[{c:p,t:bt.parts[bt.at][0]==="f"&&bt.k!=="p"?__dependencies.progress.nt.wear.t[p]:a,yaw:.2,d:5.3,y:1.6}],x.bg),f.append(Wn(d,()=>{bt.c!==p&&(bt.c=p,It.snd("join",p),It.turn(),Wu())}))}),o&&o.children[c]?.focus({preventScroll:!0})}t.textContent="";let u=(h,f,p)=>{let g=Tt("button",f,h);return t.append(Wn(g,p)),g};if(i.length&&bt.it.bpOnly){r.textContent=`Exclusivo del Pase de Batalla · Temporada 1 (Nivel ${bt.it.bpTier}).`;u("Ir al Pase de batalla","big",()=>{b3(),__dependencies.Na("pase"),__dependencies.bpSelectTier(bt.it.bpTier,"gold")})}else if(i.length){let h=__dependencies.progress.nt.coins<s;r.textContent=h?`Te faltan ${s-__dependencies.progress.nt.coins} fichas. Cada lucha da hasta 160.`:`Tienes ${__dependencies.progress.nt.coins} fichas y te quedar\xEDan ${__dependencies.progress.nt.coins-s}.`,u(`Comprar ${Jd(s)}`,"big",f=>{if(h||!__dependencies.progress.Ry(i,s)){It.snd("tick"),r.classList.remove("nudge"),r.offsetWidth,r.classList.add("nudge");return}let p=document.activeElement===f;It.snd("fanfare"),Vi(),Wu(!1),It.cheer(bt.c),(p||document.body.classList.contains("nav"))&&t.querySelector("button")?.focus({preventScroll:!0})}).setAttribute("aria-disabled",String(h))}else{let h=[0,1,2].filter(d=>__dependencies.input.Kt[d]),f=bt.parts.filter(d=>d[0]==="t"),p=bt.parts.filter(d=>d[0]==="f");r.textContent=h.length?"Ya es suyo. \xBFQui\xE9n se lo pone?":"Ya es suyo. Entren a jugar para pon\xE9rselo.";let g=d=>[f.length?f[d%f.length]:null,p[0]].filter(Boolean);for(let d of h){let v=__dependencies.ht[d],x=g(d).every(([S,y])=>__dependencies.progress.nt.wear[S][v]===y);u(`J${d+1} ${Ii(__dependencies.ni(d).name)}`,"flat"+(x?" ok":""),S=>{let y=document.activeElement===S,w=[...t.children].indexOf(S);g(d).forEach(([_,m])=>__dependencies.progress.Cm(v,_,m)),bt.c=v,f.length&&(bt.at=bt.parts.indexOf(g(d)[0])),It.wore(v),It.turn(),It.snd("join",v),Wu(),y&&t.children[w]?.focus({preventScroll:!0})}).setAttribute("aria-pressed",String(x))}}u("Volver","flat",Hr),It.layout()}

function _pruneIa(){for(let q=__dependencies.Ia.length-1;q>=0;q--){let o=__dependencies.Ia[q];if(o.isV0){if(__dependencies.He!=="menu"||ct.tab!=="lobby")continue}else if(!o.cv.isConnected||!o.cv.offsetParent||(o.seq!==undefined&&o.seq!==o.cv.__bpSeq))__dependencies.Ia.splice(q,1)}}

function b3(){let n=bt.back;bt=ct.see=null,Ye("#ver").hidden=!0,Ye("#"+ct.tab).hidden=!1,It.fit(),ct.tab==="tienda"?t0():ct.tab==="pase"?__dependencies.bpRender():_o(),Vi(),It.see(),typeof _pruneIa==="function"&&_pruneIa(),n>=0&&document.body.classList.contains("nav")&&Ye(ct.tab==="tienda"?"#goods":"#grid").children[n]?.focus({preventScroll:!0})}

function cg(){let n=Gy();(n.find(e=>e.matches(".it.on"))||n.find(e=>e.matches(".it,.cat"))||n[0])?.focus()}

function ug(n){document.body.classList.add("nav");let e=Gy(),t=document.activeElement;if(!e.includes(t))return cg();let i=t.getBoundingClientRect(),s=n==="up"||n==="down",r=n==="down"||n==="right"?1:-1,a=null,l=1e9;for(let o of e){if(o===t)continue;let c=o.getBoundingClientRect(),u=c.left+c.width/2-i.left-i.width/2,h=c.top+c.height/2-i.top-i.height/2,f=(s?h:u)*r,p=s?Math.max(0,c.left-i.right,i.left-c.right)+Math.abs(u)*.2:Math.max(0,c.top-i.bottom,i.top-c.bottom)*3+Math.abs(h)*.3;if(f<6)continue;let g=f+p*2;g<l&&(l=g,a=o)}a&&(a.focus({preventScroll:!0}),a.scrollIntoView({block:"nearest",inline:"nearest"}),It.snd("tick"))}

function hg(){let n=document.activeElement;n?.tagName==="BUTTON"&&Hy().contains(n)?n.click():(document.body.classList.add("nav"),cg())}

function Hr(){let n=Ye("dialog[open]");if(n)return n.close();if(bt)return It.snd("tick"),b3();if(ct.tab==="ropero"&&ct.cat)return yo("");It.snd("tick"),It.tab("lobby")}

function dg(n,[,e,t,i,s,r,a=1]){let l={...M3,...S3[r],yaw:s,y:r==="fall"?t:Math.max(0,t)};n.yaw=s;for(let o=0;o<40;o++)n.phase=a-l.vx*.05*2.15,n.update(l,e,t,i,a,.05);n.group.visible=!0}

export const __bindings = {
  get $d() { return $d; },
  set $d(value) { $d = value; },
  get Aa() { return Aa; },
  set Aa(value) { Aa = value; },
  get Bm() { return Bm; },
  set Bm(value) { Bm = value; },
  get Bu() { return Bu; },
  set Bu(value) { Bu = value; },
  get By() { return By; },
  set By(value) { By = value; },
  get Ea() { return Ea; },
  set Ea(value) { Ea = value; },
  get Gl() { return Gl; },
  set Gl(value) { Gl = value; },
  get Gm() { return Gm; },
  set Gm(value) { Gm = value; },
  get Hl() { return Hl; },
  set Hl(value) { Hl = value; },
  get Hm() { return Hm; },
  set Hm(value) { Hm = value; },
  get Hr() { return Hr; },
  set Hr(value) { Hr = value; },
  get Ii() { return Ii; },
  set Ii(value) { Ii = value; },
  get It() { return It; },
  set It(value) { It = value; },
  get Jd() { return Jd; },
  set Jd(value) { Jd = value; },
  get Kd() { return Kd; },
  set Kd(value) { Kd = value; },
  get Om() { return Om; },
  set Om(value) { Om = value; },
  get Oy() { return Oy; },
  set Oy(value) { Oy = value; },
  get Pi() { return Pi; },
  set Pi(value) { Pi = value; },
  get Qd() { return Qd; },
  set Qd(value) { Qd = value; },
  get Tt() { return Tt; },
  set Tt(value) { Tt = value; },
  get Vi() { return Vi; },
  set Vi(value) { Vi = value; },
  get Vm() { return Vm; },
  set Vm(value) { Vm = value; },
  get Wm() { return Wm; },
  set Wm(value) { Wm = value; },
  get Xm() { return Xm; },
  set Xm(value) { Xm = value; },
  get Ye() { return Ye; },
  set Ye(value) { Ye = value; },
  get Ym() { return Ym; },
  set Ym(value) { Ym = value; },
  get Zd() { return Zd; },
  set Zd(value) { Zd = value; },
  get _o() { return _o; },
  set _o(value) { _o = value; },
  get _pruneIa() { return _pruneIa; },
  set _pruneIa(value) { _pruneIa = value; },
  get ag() { return ag; },
  set ag(value) { ag = value; },
  get ct() { return ct; },
  set ct(value) { ct = value; },
  get dg() { return dg; },
  set dg(value) { dg = value; },
  get e0() { return e0; },
  set e0(value) { e0 = value; },
  get eg() { return eg; },
  set eg(value) { eg = value; },
  get fg() { return fg; },
  set fg(value) { fg = value; },
  get hg() { return hg; },
  set hg(value) { hg = value; },
  get ig() { return ig; },
  set ig(value) { ig = value; },
  get kl() { return kl; },
  set kl(value) { kl = value; },
  get km() { return km; },
  set km(value) { km = value; },
  get n0() { return n0; },
  set n0(value) { n0 = value; },
  get og() { return og; },
  set og(value) { og = value; },
  get qm() { return qm; },
  set qm(value) { qm = value; },
  get rg() { return rg; },
  set rg(value) { rg = value; },
  get sg() { return sg; },
  set sg(value) { sg = value; },
  get ug() { return ug; },
  set ug(value) { ug = value; },
  get yo() { return yo; },
  set yo(value) { yo = value; },
  get zm() { return zm; },
  set zm(value) { zm = value; },
};

export function initializeUi(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  Ye = n=>document.querySelector(n);
  Tt = (n,e,t)=>{let i=document.createElement(n);return e&&(i.className=e),t!==void 0&&(i.innerHTML=t),i};
  Bu = matchMedia("(pointer:coarse) and (hover:none)").matches;
  Ii = n=>n[0]+n.slice(1).toLowerCase();
  Py = [];
  Fm = [];
  Bl = [];
  n3 = __dependencies.input.mo;
  Om = (n,e)=>{Py[n]=e};
  Lm = (n,e)=>{let t=__dependencies.ni(e);n.style.setProperty("--c",t.main),n.style.setProperty("--tc",t.tc)};
  Yd = [];
  i3 = {rondas:4.7,tiempo:8.9,vidas:3.7,cinturon:5.9,infinito:9.7};
  Im = 0;
  Pm = 0;
  Iy = "";
  Nm = n=>{let e=Math.ceil(n-1e-6);return`${e/60|0}:${String(e%60).padStart(2,"0")}`};
  s3 = ["Chile: a toda velocidad","Tamal: gigante","Silla: da un tope"];
  r3 = [6.5,7.5,14];
  wa = undefined;
  Dm = "";
  Xd = !1;
  Um = [];
  a3 = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 3.5h7V12c0 .7.4 1.4 1 1.8l5.4 2.8c1.3.7 2.1 2 2.1 3.4v.5H4z"/><path d="M3 21h18v1.6H3z"/></svg>';
  o3 = '<svg viewBox="0 0 24 24" aria-hidden="true"><g transform="rotate(-10 12 12)"><path d="M7.5 2.5h6A5.5 5.5 0 0 1 19 8v4.5a5 5 0 0 1-5 5H8.5A4.5 4.5 0 0 1 4 13V6.5a4 4 0 0 1 3.5-4z"/><path d="M4.3 8.2 2 9.6a2.9 2.9 0 0 0 3 5l1.2-.7z"/><rect x="7" y="18.6" width="9.5" height="3.4" rx="1.4"/></g></svg>';
  fg = {};
  __dependencies.ih(fg,{IC:()=>Aa,UIx:()=>ct,back:()=>Hr,build:()=>ig,face:()=>sg,nav:()=>ug,nudge:()=>Kd,openCat:()=>yo,paint:()=>Vi,paintDress:()=>_o,press:()=>hg,quit:()=>Qd,refresh:()=>og,seeing:()=>Gl,show:()=>ag,star:()=>rg});
  ({sin:Gu,cos:Vu,PI:vo,min:Ly,max:cI} = Math);
  ku = vo*2;
  Dy = {original:{k:.66,min:.54,p:["quieto"],yaw:.16,d:6,y:1.6},rayo:{k:1,min:.74,p:["lucha","run",1.3],yaw:.85,d:7,y:1.2,e:-.06,g:-.12},dona:{k:.62,p:["saluda"],yaw:-.3,d:6.2,y:1.62,e:.1,g:.06},sarape:{k:.7,p:["fest","forzudo",.5],yaw:0,d:6.6,y:1.5,e:-.12},talavera:{k:.66,min:.54,p:["espalda"],yaw:2.35,d:6.2,y:1.56,e:.04},medianoche:{k:1,min:.72,p:["lucha","jump",1],yaw:-.5,d:7.4,y:1.3,e:-.2,g:.12},flamas:{k:1,min:.72,p:["lucha","dash",1],yaw:-.55,d:7,y:1.16,e:-.12,g:.12,cab:-1.05},alebrije:{k:1,min:.66,p:["abre"],yaw:-.2,d:7.4,y:1.3,e:.2,g:-.07},oro:{k:.8,min:.62,p:["campeon"],yaw:.22,d:6.9,y:1.6,e:-.14},cempasuchil:{k:.9,min:.62,p:["abre"],yaw:.22,d:7.1,y:1.35,e:.1,g:-.05},panteon:{k:.86,min:.62,p:["campeon"],yaw:-.2,d:7,y:1.52,e:-.12},brazos:{k:.72,min:.56,p:["fest","brazos",.45],yaw:.1,d:6.7,y:1.66,e:-.1},cumbia:{k:1,min:.64,p:["fest","cumbia",.3],yaw:.4,d:7,y:1.3,g:.1},forzudo:{k:.6,min:.5,p:["fest","forzudo",1.6],yaw:-.5,d:5.4,y:1.62,e:-.05},trompo:{k:1,min:.62,p:["fest","trompo",.08],yaw:.2,d:7,y:1.26,e:.36},lagartijas:{k:1,min:.86,p:["fest","lagartijas",.2],yaw:.95,d:6.6,y:.8,e:.14},maroma:{k:1,p:["fest","maroma",.84],yaw:3.6,d:7,y:1.5,g:-.1}};
  Uy = {oro:[{c:0,p:["campeon"],yaw:.05,d:9,y:1.4,k:.8,min:.62},{c:1,p:["fest","forzudo",.5],x:-1.75,z:-.7,yaw:.35},{c:4,p:["fest","brazos",.45],x:1.75,z:-.7,yaw:-.35}],maroma:[{c:5,p:["fest","maroma",.84],yaw:3.6,d:9,y:1.4},{c:0,p:["abre"],x:-1.95,z:-.4,yaw:.3},{c:2,p:["fest","brazos",.45],x:1.95,z:-.4,yaw:-.3}]};
  Fy = [{k:.72,min:.5,p:["firma",0,1.35],yaw:.15,d:7,y:1.5,e:-.06},{k:.72,min:.5,p:["firma",0,1],yaw:.15,d:6.6,y:1.54,e:-.1},{k:.72,min:.5,p:["firma",0,1.6],yaw:.2,d:7.4,y:1.5,e:-.12,g:.08},{k:.72,min:.5,p:["firma",0,1.9],yaw:.1,d:6.8,y:1.6,g:-.05},{k:.72,min:.5,p:["firma",0,2.1],yaw:.35,d:6.2,y:1.3,e:.05,g:.08},{k:.72,min:.5,p:["firma",0,4],yaw:-.3,d:6.6,y:1.5,g:-.07}];
  Ta = (n,e)=>{n.beginPath(),e.forEach(([t,i],s)=>n[s?"lineTo":"moveTo"](t,i)),n.closePath(),n.fill()};
  Hu = (n,e,t,i)=>{n.beginPath(),n.arc(e,t,i,0,7),n.fill()};
  Zm = (n,e,t,i,s)=>{n.lineWidth=s,n.beginPath(),n.arc(e,t,i,0,7),n.stroke()};
  Jm = (n,e,t,i,s=5,r=.45,a=0)=>Ta(n,Array.from({length:s*2},(l,o)=>{let c=o*vo/s-vo/2+a,u=o%2?i*r:i;return[e+Vu(c)*u,t+Gu(c)*u]}));
  l3 = (n,e,t,i,s)=>{n.lineWidth=s,n.lineCap="butt",n.beginPath(),n.arc(0,0,e,t,i),n.stroke(),n.save(),n.rotate(i),Ta(n,[[e-s*1.25,-.02],[e+s*1.25,-.02],[e,s*2]]),n.restore()};
  Ny = {original(n){for(let e=0;e<14;e++)n.save(),n.rotate(e*vo/7),Ta(n,[[-.09,-.86],[.09,-.86],[.2,-2.4],[-.2,-2.4]]),n.restore();Hu(n,0,0,.74)},rayo(n){n.rotate(.2),Ta(n,[[.42,-1.5],[-.78,.18],[-.12,.18],[-.5,1.5],[.86,-.34],[.16,-.34]])},dona(n){Zm(n,0,0,.66,.44)},sarape(n){for(let e=0;e<4;e++){let t=-1.15+e*.62;n.lineWidth=.2,n.lineJoin="miter",n.beginPath();for(let i=-8;i<=8;i++)n.lineTo(i*.32,t+(i&1?.3:0));n.stroke()}},talavera(n){for(let e=0;e<8;e++)n.save(),n.rotate(e*vo/4+.39),n.beginPath(),n.ellipse(0,-.68,.25,.42,0,0,7),n.fill(),n.restore();Zm(n,0,0,1.24,.07)},medianoche(n){n.beginPath(),n.arc(-.05,-.1,.92,.45,ku-.75),n.arc(.36,-.3,.74,ku-.95,.72,!0),n.fill(),Jm(n,.72,-.66,.17,4,.36),Jm(n,.92,.28,.11,4,.36),Jm(n,.42,-.98,.08,4,.36)},flamas(n){for(let[e,t]of[[-1.5,1.2],[-.98,1.85],[-.36,1.2],[.28,1.35],[.92,2],[1.5,1.3]])n.save(),n.translate(e,1.08),n.scale(.92,t/1.5),n.beginPath(),n.moveTo(-.36,0),n.bezierCurveTo(-.62,-.62,-.02,-.7,-.08,-1.5),n.bezierCurveTo(.36,-1.05,.22,-.8,.36,-.62),n.bezierCurveTo(.5,-.4,.44,-.2,.36,0),n.fill(),n.restore()},alebrije(n){for(let[e,t,i]of[[-.62,-.5,.52],[.7,-.62,.4],[.78,.55,.5],[-.8,.62,.36]]){Zm(n,e,t,i*.62,i*.26),Hu(n,e,t,i*.24);for(let s=0;s<10;s++)Hu(n,e+Vu(s*.628)*i*1.02,t+Gu(s*.628)*i*1.02,i*.14)}},oro(n){},cempasuchil(n){for(let e=0;e<10;e++)n.save(),n.rotate(e*vo/5),n.beginPath(),n.ellipse(0,-.72,.28,.48,0,0,7),n.fill(),n.restore();Hu(n,0,0,.35)},panteon(n){Ta(n,[[0,-1.25],[.82,-.12],[0,1.25],[-.82,-.12]]);n.fillStyle="rgba(29,11,31,.45)";Ta(n,[[0,-.68],[.44,-.06],[0,.68],[-.44,-.06]])},brazos(n){for(let e=0;e<9;e++)n.save(),n.translate(0,.35),n.rotate((e-4)*.36),Ta(n,[[-.05,-.75],[.05,-.75],[.12,-1.7],[-.12,-1.7]]),n.restore()},cumbia(n){for(let[e,t,i,s]of[[-.78,-.42,.62,-.15],[.8,-.12,.78,.15]])n.save(),n.translate(e,t),n.rotate(s),n.scale(i,i),n.beginPath(),n.ellipse(-.32,.62,.27,.2,-.4,0,7),n.ellipse(.4,.46,.27,.2,-.4,0,7),n.fill(),Ta(n,[[-.18,.6],[-.18,-.6],[.66,-.82],[.66,.44],[.52,.44],[.52,-.42],[-.04,-.27],[-.04,.6]]),n.restore()},forzudo(n){n.translate(0,-.1),n.rotate(-.16),n.fillRect(-1.5,-.07,3,.14);for(let e of[-1,1])n.fillRect(e*.92-.13,-.62,.26,1.24),n.fillRect(e*1.22-.11,-.44,.22,.88)},trompo(n){n.translate(0,.1),n.scale(1,.62),n.lineCap="round",n.lineWidth=.15;for(let e=0;e<3;e++){n.beginPath();for(let t=0;t<=40;t++){let i=e*ku/3+t*.09,s=.25+t*.036;n.lineTo(Vu(i)*s,Gu(i)*s)}n.stroke()}},lagartijas(n){n.lineCap="butt";for(let e=0;e<4;e++)n.lineWidth=.17,n.beginPath(),n.moveTo(-.66+e*.36,-.9),n.lineTo(-.76+e*.36,.1),n.stroke();n.beginPath(),n.moveTo(-1.02,-.12),n.lineTo(.72,-.72),n.stroke()},maroma(n){n.translate(0,0),l3(n,.88,-vo*1.08,vo*.42,.24)}};
  c3 = ["#19b9c4","#ff8a3c","#ffb51f","#ffb51f","#19b9c4","#ff7a6b"];
  u3 = ["trompo","brazos","medianoche","talavera","alebrije","original","cempasuchil","panteon"];
  Ea = (n,e=document)=>[...e.querySelectorAll(n)];
  Gi = (n,e="0 0 24 24")=>`<svg viewBox="${e}" aria-hidden="true">${n}</svg>`;
  Aa = {ojo:Gi('<path d="M1.500 12C4 7 7.700 4.800 12 4.800S20 7 22.500 12C20 17 16.300 19.200 12 19.200S4 17 1.500 12z" fill="none" stroke="currentColor" stroke-width="2.400" stroke-linejoin="round"/><circle cx="12" cy="12" r="3.900"/>'),lobby:Gi('<path d="M6 3.6v16.8a1.4 1.4 0 0 0 2.1 1.2l13.4-8.4a1.4 1.4 0 0 0 0-2.4L8.1 2.4A1.4 1.4 0 0 0 6 3.6z"/>'),ropero:Gi('<path d="M12 9.6V8.2c0-.7.5-1.1 1-1.5a2.6 2.6 0 1 0-4-2.200M12 9.600 2.800 16.400c-1.200.9-.6 2.800.9 2.800h16.600c1.500 0 2.100-1.900.9-2.800z" fill="none" stroke="currentColor" stroke-width="2.600" stroke-linecap="round" stroke-linejoin="round"/>'),modo:Gi('<path d="M6 3h12v2h4v3c0 3-2 4.700-4.600 5-1 1.600-2.500 2.600-4.100 2.900V18H17v3H7v-3h3.700v-2.100c-1.600-.3-3.100-1.300-4.100-2.900C4 12.700 2 11 2 8V5h4zm0 4.300H4.300V8c0 1.300.6 2.100 1.900 2.500A9 9 0 0 1 6 8.600zm12 0v1.300a9 9 0 0 1-.2 1.900c1.300-.4 1.900-1.200 1.900-2.500v-.7z"/>'),tienda:Gi('<path d="M1.500 3.200h3.300c.6 0 1 .4 1.200 1L6.500 6H21c1 0 1.600.900 1.300 1.800l-1.900 6.400c-.2.600-.7 1-1.300 1H8.800l.4 1.600h10v2.400H8.200c-.6 0-1-.4-1.200-1L3.900 5.600H1.500z"/><circle cx="9.600" cy="21" r="1.900"/><circle cx="17.600" cy="21" r="1.900"/>'),ajustes:Gi('<path fill-rule="evenodd" d="m10 1.500-.6 2.900-1.900.8L5 3.600 2.200 6.400l1.600 2.500-.8 1.900-2.900.6v4l2.900.6.8 1.900-1.600 2.500L5 23.200l2.500-1.600"/>',"0 0 24 24"),corona:Gi('<path d="M2.500 7.200c0-1 1.100-1.500 1.900-.900L8 9.200l3-5.100a1.150 1.150 0 0 1 2 0l3 5.100 3.600-2.900c.8-.6 1.900-.1 1.900.9L20 17.800a1.500 1.500 0 0 1-1.500 1.200h-13A1.500 1.500 0 0 1 4 17.800z"/>'),ficha:Gi('<circle cx="12" cy="12" r="11"/><path class="f" fill-rule="evenodd" d="M12 5.200c3.800 0 5.700 2.500 5.700 5.800 0 4.200-2.400 7.600-5.700 7.600S6.300 15.200 6.300 11c0-3.300 1.900-5.800 5.700-5.800zM8 10.200c.4 2 2 2.700 3.200 1.800-.2-1.700-1.400-2.400-3.200-1.800zm8 0c-1.800-.6-3 .1-3.200 1.800 1.200.9 2.800.2 3.200-1.800zM10 14.800v1.300h4v-1.300z"/>')};
  Aa.pase=Gi('<path d="M2 7.5A2.5 2.5 0 0 1 4.5 5h15A2.5 2.5 0 0 1 22 7.5V10a2 2 0 0 0 0 4v2.5a2.5 2.5 0 0 1-2.5 2.5h-15A2.5 2.5 0 0 1 2 16.5V14a2 2 0 0 0 0-4V7.5zm10 .9 1.6 3.3 3.6.5-2.6 2.5.6 3.6L12 16.6l-3.2 1.7.6-3.6-2.6-2.5 3.6-.5L12 8.4z"/>');
  Aa.ajustes=Gi(`<path fill-rule="evenodd" d="${Array.from({length:8},(n,e)=>[[-.27,8],[-.17,11.4],[.17,11.4],[.27,8]].map(([t,i],s)=>{let r=e*Math.PI/4+t;return`${e||s?"L":"M"}${(12+Math.sin(r)*i).toFixed(2)} ${(12-Math.cos(r)*i).toFixed(2)}`}).join("")).join("")}ZM12 8.300a3.700 3.700 0 1 0 0 7.400 3.700 3.700 0 0 0 0-7.400z"/>`);
  h3 = ["lobby","ropero","modo","tienda","pase","ajustes"];
  jm = {lobby:"Lobby",ropero:"Vestidor",modo:"Modo de juego",tienda:"Tienda",pase:"Pase de batalla",ajustes:"Ajustes"};
  ct = {tab:"lobby",who:0,cat:"",shelf:"destacado",see:null};
  f3 = [["l","Luchador"],["t","Trajes"],["f","Festejos"]];
  It = undefined;
  tg = [];
  ng = [];
  Wn = (n,e)=>(n.onclick=t=>{t.stopPropagation(),e(n)},n);
  Jd = n=>`<span class="coin">${Aa.ficha}<b>${n}</b></span>`;
  d3 = n=>{let e=__dependencies.input.bs[n],t=["up","left","down","right"].map(i=>e[i]);return t.every(i=>i.startsWith("Arrow"))?"Flechas":t.map(__dependencies.input.Br).join(t.every(i=>__dependencies.input.Br(i).length===1)?"":" ")};
  e0 = [Gi('<circle cx="12" cy="12" r="7.500"/>'),Gi('<path d="M12 1.500 21.500 12 12 22.500 2.500 12z"/>'),Gi('<path d="m12 1 3.200 7.300 7.900.8-5.900 5.300 1.700 7.800L12 18.200l-6.900 4 1.700-7.800L.9 9.100l7.900-.8z"/>'),Aa.corona];
  p3 = n=>e0[n]+__dependencies.characters.pm[n];
  By = (n,e,t,i)=>n==="p"?e.cast:i?Uy[e.id].map(s=>({...s,t:n==="t"?e.id:"original"})):[{c:t,t:n==="f"?__dependencies.progress.nt.wear.t[t]:e.id,...n==="l"?Fy[t]:Dy[e.id]}];
  ky = (n,e,t,i)=>{let s=n.clientWidth,r=n.clientHeight,a=Math.min(1.5,720/Math.max(s,r));n.width=Math.max(8,s*a),n.height=Math.max(8,r*a),Oy(n,t,e,i,__dependencies.geometry._t[i])};
  Km = "Es tuyo";
  lg = ()=>__dependencies.ht[ct.who]<0?0:__dependencies.ht[ct.who];
  zy = n=>{let e=document.body.classList.contains("nav")||Ye("#grid").contains(document.activeElement);_o(),Vi(),e&&Ye("#grid").children[n]?.focus({preventScroll:!0})};
  bt = null;
  x3 = n=>__dependencies.progress.cr(n[0],n[1]);
  v3 = ([n,e])=>(n==="t"?__dependencies.characters.or(e):__dependencies.characters.po(e)).name;
  y3 = ()=>{let[n,e]=bt.parts[bt.at],t=n==="t"?e:bt.k==="p"?bt.parts[0][1]:__dependencies.progress.nt.wear.t[bt.c];return It.fit(bt.c,t,n==="f"?e:__dependencies.progress.nt.wear.f[bt.c]),t};
  _3 = ()=>{let n=bt.parts.filter(t=>!x3(t)),e=n.reduce((t,[i,s])=>t+(i==="t"?__dependencies.characters.or(s):__dependencies.characters.po(s)).price,0);return[n,bt.k==="p"?Math.round(e*bt.it.off/10)*10:e]};
  Gl = ()=>bt&&{c:bt.c,fest:bt.parts[bt.at][0]==="f"};
  Hy = ()=>Ye("dialog[open]")||Ye(bt?"#ver":"#"+ct.tab);
  Gy = ()=>Ea("button",Hy()).filter(n=>n.offsetParent&&!n.matches(".fig")&&!n.closest("[hidden]"));
  n0 = {arena:{fov:43,p:[-1,3.2,10.2],l:[0,1.35,0],cast:[[0,-1.5,.15,2.6,1.35,"dash"],[1,1.35,1,2.3,-1.45,"knock"],[4,3.7,2.7,-1.6,-.6,"slam"],[2,-4.6,0,-1.6,.9,"run",1],[5,-2.2,0,-4.4,.5,"run",4]],fx(n,e){n.burst(16,.2,1.1,2.9,7,5,["#ffc213","#f6ead0"],.6,.6,e.STAR),n.dust(5,-2.7,2.5,2.4)}},xochimilco:{fov:50,p:[.6,7.4,11.4],l:[0,.1,-.6],cast:[[5,.5,1.9,4.6,-.7,"jump"],[3,-3.7,0,1.9,1.2,"run",1.2],[1,4.2,0,1.2,-1.2,"dash"],[0,-1.1,0,-4.7,.3,"run",4],[2,.3,0,-.6,.4,"idle"]],fx(n,e){n.burst(20,1,-3,6.2,3,10,["#d8fff6","#7fe6da","#f6ead0"],1.2,.4,e.DROP)}},volcan:{fov:46,p:[1.2,4,11],l:[0,1.6,0],cast:[[4,.2,0,4.2,.5,"run",1.3],[1,-3.7,0,2.6,.9,"run",4.2],[3,1.2,.7,.4,2.8,"knock"],[2,4.5,0,-.6,-.9,"run",1.2]],rocks:[[-1.7,3.5,2.6],[3.3,5.2,-2.2],[-5.4,5.6,-3]],fx(n,e){for(let[t,i]of[[-1.9,3.2],[3.2,-2.4]])n.decal(t,i,1.7,3,"#d8202f",2);n.burst(9,3.4,.2,2.6,6,6,["#d8202f","#ff7417"],.5,.5,e.FLAME),n.dust(6,3.4,2.6,3)}},nevado:{fov:44,p:[-.8,3.6,10.8],l:[0,1.5,0],cast:[[2,.2,.15,3.7,-1,"dash"],[5,-2.3,0,3.3,.9,"flat"],[1,3.7,0,-.4,-.7,"run",1.2],[0,-4,0,-1.6,.8,"run",4.2],[4,.6,1.5,-4.2,.2,"jump"]],fx(n,e){n.dust(5,1.6,3.6,2.6),n.burst(12,1.5,.2,3.7,3,4,["#ffffff","#cfeefb"],.8,.5,e.PUFF)}},luna:{fov:47,p:[.8,2.9,11],l:[0,2.35,0],cast:[[3,.1,2.7,3.4,.25,"slam"],[0,-3.4,2.1,.4,.7,"jump"],[5,3.6,0,1.6,-.7,"run",1.2],[2,2.6,3.8,-3.6,-.3,"fly"],[1,-1.6,0,-3.4,.4,"run",4]],fx(n,e){n.burst(16,.1,1.4,3.4,5,2,["#ffc213","#ffffff"],.8,.5,e.STAR)}},panteon:{fov:47,p:[.6,3.6,11.2],l:[0,1.5,0],cast:[[0,-1.6,.9,2.2,1.3,"run",4],[1,2.2,1.4,1.6,-1.1,"jump"],[4,-2.8,0,-1.4,.4,"run",1.2],[3,1.4,0,3.6,-.6,"dash"],[5,2.9,0,-2.6,.9,"idle"]],fx(n,e){n.burst(24,.5,.5,3.5,5,7,["#ff8a1c","#ffa51f","#f57a0e","#ffb02a"],2.8,.26,e.PETAL),n.burst(8,.8,.8,2.8,4,4,["#ffb02a","#ffd23a"],.5,.8,e.STAR),n.dust(4,.5,2.6,2.2)}},azotea:{fov:46,p:[-1,4.4,11.8],l:[0,1.3,0],cast:[[4,.5,.9,3.8,-1.9,"knock"],[0,-3.2,0,1.8,1.5,"run",1.2],[5,3.3,0,.6,-1,"silla"],[1,5.9,-.9,3.8,-1.2,"fall"],[3,-.8,0,-3,1.3,"run",4]],fx(n,e){for(let t=0;t<26;t++)n.p(-9+t*7.3%17,.4+t*1.7%4.6,-5+t*3.1%11,21,0,0,"#f6ead0",.5,.16+t%3*.06,e.WIND);for(let t=0;t<16;t++)n.p(-8+t*5.9%15,.8+t*1.3%4,-4+t*2.7%9,12,1.5,0,["#ffc213","#ff4b97","#4fc3f0","#17a34f"][t%4],1.2,.36,e.CONF)}}};
  M3 = {yaw:0,vx:0,vy:0,vz:0,y:0,scale:1,out:!1,flat:0,dashT:0,slam:!1,knock:0,stun:0,grounded:!0,pu:-1};
  S3 = {idle:{},run:{vx:6.5},dash:{dashT:1},slam:{slam:!0,grounded:!1},knock:{knock:1,grounded:!1},jump:{grounded:!1,vy:5},fly:{grounded:!1,vy:-4},fall:{out:!0},flat:{flat:1},silla:{pu:2,vx:2}};
}
