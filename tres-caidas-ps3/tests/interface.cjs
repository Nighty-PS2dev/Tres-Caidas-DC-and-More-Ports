// Exercise the original badge, navigation and drawing routines with a small DOM.
const fs=require('fs'),vm=require('vm'),assert=require('assert/strict');
const source=name=>fs.readFileSync(process.argv[2]+'/src/systems/'+name+'.js','utf8').replaceAll('\r','');
const rows=name=>require('child_process').execFileSync('build/'+name+'.exe',['ui'],{encoding:'utf8'}).trim().split(/\r?\n/).map(r=>r.split(' ').map(Number));
const data=JSON.parse(fs.readFileSync(process.argv[2]+'/src/data/battle-pass.json','utf8'));
const slice=(s,a,b)=>{const start=s.indexOf(a),end=s.indexOf(b,start);assert(start>=0&&end>start);return s.slice(start,end);};
const bp=source('battlePass'),view=source('battlePassView');
const api={BP_MAX:12,bpScrollToLvl(){},bpUpdateCardStates(){},bpRenderSpot(){}};
const nt={},ctx=vm.createContext({BP_TIERS:data.tiers,BP_QUEST_DEFS:data.quests,
    __dependencies:{progress:{nt},battlePass:api,ui:{It:{snd(){}}}}});
vm.runInContext(slice(bp,'function bpDefaultState','function bpSyncBadges')+
    slice(bp,'  bpIsClaimed =','  _bpArt =')+slice(view,'function bpKeyNav','function bpRender()'),ctx);
let line=0;
const inputs=rows('account_test');
for(let lvl=1;lvl<=12;lvl++)for(const gold of [false,true]){
    const b=nt.bp=Object.assign(ctx.bpDefaultState(),{lvl,gold});
    const sel=api.bpSel={lvl:1,lane:'free'};
    for(let j=0;j<40;j++){
        ctx.bpKeyNav(j<12?'right':j>=28?'left':['left','right','up','down'][(j+lvl)%4]);
        if(j<8)b.quests[data.quests[j].id].p=data.quests[j].goal;
        if(j>=16&&j<24)b.quests[data.quests[j-16].id].c=1;
        assert.deepEqual(inputs[line++],[sel.lvl,+(sel.lane==='gold'),ctx.bpTotalBadge()]);
    }
}
assert.equal(line,inputs.length);
console.log('bpKeyNav + bpTotalBadge',line);
const samples=rows('presentation');
let index=0,max=0,maxStrip=0;
for(const [direct,bounce] of [[false,false],[false,true],[true,false]]){
    const node=()=>({style:{setProperty(){}},children:[],classList:{add(){},remove(){}},
        append(child){this.children.push(child);},querySelector(){return node()},querySelectorAll(){return [node(),node()]},
        blur(){},getContext(){return {drawImage(){}}}});
    const info=node(),marco=node(),strip=node();
    info.children=[node(),node(),node()];info.firstElementChild=info.children[0];
    const areas={'.info':info,'.marco':marco,'.tira':strip};
    const root={...node(),querySelector:key=>areas[key]??node()};
    const maps=Array.from({length:7},(_,i)=>({card:'map'+i,rule:'r'}));
    const rand=[.45,bounce?.1:.8];
    const draw=vm.createContext({innerWidth:640,innerHeight:480,document:{createElement:node},
        Math:Object.assign(Object.create(Math),{random:()=>rand.shift()??.3})});
    vm.runInContext(source('draw').replace(/^export /gm,''),draw);
    draw.initializeDraw({scenarios:{Ln:maps},ui:{Ye:()=>root}});
    const cards=maps.map(node),d=draw.qy(cards,()=>{});
    d.start(0,'mode',direct);
    for(let j=0;j<(direct?70:175);j++){
        const [t,scale,slide,offset]=samples[index++];
        d.tick(t-d.t);
        const css=Number(marco.style.transform.match(/scale\(([^)]+)/)[1]);
        const x=Number(cards[0].style.transform.match(/translate3d\(([^%]+)/)[1])/100;
        assert(Math.abs(css-scale)<.0001,[index,css,scale].join(' '));
        if(cards[0].style.visibility==='visible'){
            max=Math.max(max,Math.abs(x-slide));
            assert(Math.abs(x-slide)<.0002,[index,x,slide].join(' '));
        }
        const side=strip.children[0].style;
        if(side.visibility==='visible'){
            const u=Number(side.transform.match(/translate3d\(([^p]+)/)[1])-320;
            if(Math.abs(offset)<425){
                maxStrip=Math.max(maxStrip,Math.abs(u-offset));
                assert(Math.abs(u-offset)<.01,[index,u,offset].join(' '));
            }
        }
    }
}
assert.equal(index,samples.length);
console.log('draw.qy',index,{max,maxStrip});
