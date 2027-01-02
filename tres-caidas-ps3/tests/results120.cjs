const fs=require("node:fs"),vm=require("node:vm"),assert=require("node:assert/strict");
const read=name=>fs.readFileSync("../original/modulerized/"+name,"utf8");
const html=read("index.html"),app=read("src/systems/app.js"),js=read("src/systems/runtime.js");
for(const [id,handler] of [["cGo","f_"],["cMode","Qu"],["cOut","Eo"]]){
    assert(html.includes('id="'+id+'"'));
    assert(app.split("\n").some(line=>line.includes("#"+id)&&line.includes("runtime."+handler)));
}
const get=name=>js.split("\n").find(line=>line.startsWith("function "+name+"("));
const noop=()=>{},deps={hi:noop,Ra:()=>false,v0:noop,scenarios:{Ln:Array(7)}};
const env={He:"champ",Ng:()=>3,__dependencies:deps,document:{},o_:noop,c_:noop,Math:Object.create(Math)};
const stop={};
env.nc=stage=>{assert.equal(stage,"draw");throw stop;};
vm.runInNewContext(get("f_")+"\n"+get("g0"),env);
for(let previous=0;previous<7;previous++){
    for(let next=0;next<7;next++){
        if(previous===next)continue;
        env.wg=previous;
        const sequence=[previous,next];
        env.Math.random=()=>{assert(sequence.length);return (sequence.shift()+0.25)/7;};
        env.es=.8;
        env.f_();
        assert.equal(sequence.length,2);
        env.es=.81;
        assert.throws(()=>env.f_(),error=>error===stop);
        assert.equal(env.wg,next);
    }
}
console.log("Original: three actions, 0.8 s gate, 42 transitions excluding last map");
