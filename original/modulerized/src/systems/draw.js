/**
 * Extracted draw system. The initializer runs at the original legacy
 * initialization point. Public bindings and injected dependencies are explicit;
 * no hidden global mirror is used.
 */

let __dependencies;
let pg;
let Vl;
let mg;
let w3;
let fi;
let i0;
let Vy;
let Wy;
let qu;
let Wl;
let ql;
let r0;
let a0;
let gg;
let s0;
let T3;

function qy(n,e){let t=__dependencies.ui.Ye("#draw"),i=A=>t.querySelector(A),s=i(".bg"),r=i(".bg svg"),a=i("h2"),l=i(".info"),o=i(".marco"),c=i(".tira"),u=i("#dBack");r.innerHTML=E3();let h=n.map(A=>(o.append(A),A)),f=n.map(A=>{let C=document.createElement("div"),L=document.createElement("canvas");L.width=640,L.height=360;let F=L.getContext("2d");return F.imageSmoothingQuality="high",F.drawImage(A,0,0,640,360),C.append(L),c.append(C),C}),p=0,g=[],d=0,v=0,x=1,M=0,S=0,y=!1,w=!1,_=-9,m="",b=A=>p<A&&R.t>=A,P=A=>{if(A>=s0)return v+M*(1-Vy(fi((A-s0)/.55)));let C=fi((A-Wl)/ql),L=Math.max(0,Math.min(r0,A-Wl-ql)),F=fi((A-Wl-ql-r0)/a0);return x*(ql*C*C/2+L+a0/gg*(1-(1-F)**gg))},R={on:!1,t:0,get rev(){return S},get zoom(){return S+2.3},get live(){return this.on&&this.t>=S+2.3},start(A,C,L){d=A,m=C,y=L,w=!1,v=18+(Math.random()*5|0),M=!L&&Math.random()<.35?.44:0,S=s0+(M?.55:.1),x=(v+M)/(ql/2+r0+a0/gg);let F=__dependencies.scenarios.Ln.map((B,X)=>X).filter(B=>B!==A);for(let B=F.length-1;B>0;B--){let X=Math.random()*(B+1)|0;[F[B],F[X]]=[F[X],F[B]]}g=F,g.splice(v%Vl,0,A),this.on=!0,this.t=p=L?S-.02:0,_=-9,t.classList.remove("gana"),l.querySelectorAll("h3,p").forEach(B=>B.textContent=""),t.hidden=!1,u.hidden=!1,u.blur(),this.paint()},skip(){this.t<S?this.t=p=S-.001:this.t<this.zoom&&this.t>S+.35&&(this.t=p=this.zoom-.001)},stop(){this.on=!1,t.hidden=!0},tick(A){if(!this.on)return!1;p=this.t,this.t+=A;let C=this.t,L=Math.floor(P(p)+.5),F=Math.floor(P(C)+.5),B=this.zoom+.6;if(b(.02)&&e("card"),L!==F&&C<S&&(_=C,e("tock",fi((C-Wl)/(s0-Wl)))),b(S)){let X=__dependencies.scenarios.Ln[d],k=l.querySelectorAll("p"),H=l.querySelector("h3");H.textContent=X.card,H.style.setProperty("--fit",Math.min(1,9/X.card.length)),k[0].textContent=X.rule,k[1].textContent=m,t.classList.add("gana"),e("chair"),e("roar",.8)}return b(S+.35)&&e("bell",1),b(this.zoom)&&(e("throw"),u.hidden=!0),this.paint(),C>=B+.35&&this.stop(),C>=B&&!w?(w=!0,!0):!1},paint(){let A=this.t,C=innerWidth,L=innerHeight,[F,B]=C<L?[.667,.475]:L<480?[.6,.47]:C<L*1.5?[.667,.5]:[.667,.525],X=P(A),k=A-S,H=Vy(fi((A-this.zoom)/.6)),q=y?1:fi(A/.4),J=Me=>Me.toFixed(2)+"px",ce=1+(k>0?.055*Math.sin(Math.PI*fi(k/.32)):.022*Math.exp(-(A-_)*13)),ue=o.style;ue.width=J(C*F),ue.height=J(L*F),ue.borderRadius=J(18*(1-H)),ue.transform=`translate3d(${J(C/2)},${J(qu(L*B,L/2,H))},0) translate(-50%,-50%) scale(${(qu(1,1/F,H)*qu(ce,1,H)*qu(.5,1,Wy(q))).toFixed(5)})`,ue.opacity=A>this.zoom+.6?1-fi((A-this.zoom-.6)/.35):1,ue.setProperty("--b",1-fi(H*2.5));let Te=k>0?fi(k/.4)**2:0;for(let Me=0;Me<Vl;Me++){let Oe=g[Me],xe=((Me-X)%Vl+Vl*1.5)%Vl-Vl/2,Qe=T3(xe),qt=h[Oe].style,De=f[Oe].style,vt=xe*w3*C+Math.sign(xe)*(Te+(1-i0(q))*1.3)*C*.5,Pt=Math.abs(vt)<C*(.5+mg/2)&&!y;qt.visibility=Math.abs(xe)<.67?"visible":"hidden",qt.transform=`translate3d(${(Qe*100).toFixed(2)}%,0,0)`,De.visibility=Pt&&Te<1?"visible":"hidden",De.width=J(C*mg),De.height=J(L*mg),De.transform=`translate3d(${J(C/2+vt)},${J(L*B)},0) translate(-50%,-50%)`}a.style.opacity=q*(1-fi(H*4)),a.style.transform=`translateY(${J((1-i0(q))*-24)})`,r.style.transform=`translate(-50%,-50%) rotate(${(y?0:A*5).toFixed(2)}deg) scale(${(1+.09*i0(fi(k/.5))).toFixed(4)})`,t.style.setProperty("--cy",B),t.style.setProperty("--pie",B+F/2),s.style.opacity=1-fi((H-.35)/.5);let K=fi(k/.3),pe=l.firstElementChild.style;l.style.opacity=1-fi(H*4),pe.opacity=K,pe.transform=y?"":`scale(${qu(1.7,1,Wy(K)).toFixed(3)})`;for(let Me of[1,2]){let Oe=i0(fi((k-.2-Me*.08)/.3)),xe=l.children[Me].style;xe.opacity=Oe,xe.transform=`translateY(${J((1-Oe)*14)})`}}};return R}

function E3(){let n=["M0-17C11-17 15-9 15 0 15 11 8 18 0 18S-15 11-15 0C-15-9-11-17 0-17ZM-11-4C-9 2-4 3-2 0-3-5-8-6-11-4ZM11-4C9 2 4 3 2 0 3-5 8-6 11-4ZM-5 9H5V12H-5Z","M0-17 5-5 18-5 8 3 12 16 0 8-12 16-8 3-18-5-5-5Z","M-15-7C-8-3-2 0 3 6 8 12 14 13 18 12 10 20-2 18-8 11-13 6-15 0-15-7ZM-17-8C-16-13-12-16-9-16L-8-13C-11-12-13-10-13-7Z","M0-17 15-8.5V8.5L0 17-15 8.5V-8.5ZM0-10-9-5V5L0 10 9 5V-5Z"],e="";return[[150,90],[330,90],[510,90],[690,90]].forEach(([t,i])=>{e+=`<circle r="${t}" fill="none" stroke-width="${i}"/>`}),[240,420,600,780].forEach((t,i)=>{let s=9+i*6;for(let r=0;r<s;r++){let a=(r+i*.4)/s*360;e+=`<path d="${n[(r+i)%4]}" transform="rotate(${a.toFixed(1)}) translate(${t}) rotate(${r*67%360}) scale(1.25)"/>`}}),e}

export const __bindings = {
  get pg() { return pg; },
  set pg(value) { pg = value; },
  get qy() { return qy; },
  set qy(value) { qy = value; },
};

export function initializeDraw(__injectedDependencies) {
  __dependencies = __injectedDependencies;
  pg = (n,e)=>e>1280/720?2*Math.atan(Math.tan(n.fov*Math.PI/360)*1280/720/e)*180/Math.PI:n.fov;
  Vl = __dependencies.scenarios.Ln.length;
  mg = .327;
  w3 = .345;
  fi = n=>n<0?0:n>1?1:n;
  i0 = n=>1-(1-n)**3;
  Vy = n=>n<.5?4*n**3:1-(2-2*n)**3/2;
  Wy = n=>1+2.3*(n-1)**3+1.3*(n-1)**2;
  qu = (n,e,t)=>n+(e-n)*t;
  Wl = .3;
  ql = .5;
  r0 = .9;
  a0 = 3.3;
  gg = 2.2;
  s0 = Wl+ql+r0+a0;
  T3 = n=>{let e=Math.abs(n),t=fi((e-.34)/.32);return Math.sign(n)*t*t*(3-2*t)};
}
