// node traza.cjs <vida.js+pose.js en esta carpeta> <p4.js> <salida> : la física real y el dibujo del prototipo, cuadro a cuadro
const fs=require('fs'),D=__dirname+'/';const [,,p4,out]=process.argv;
const pre=`const TAU=Math.PI*2,clamp=(x,a,b)=>Math.min(b,Math.max(a,x)),lerp=(a,b,t)=>a+(b-a)*t,sm=(a,b,x)=>{x=clamp((x-a)/(b-a),0,1);return x*x*(3-2*x)},damp=(a,b,k,dt)=>lerp(a,b,1-Math.exp(-k*dt)),R=.55,HW=.19;
let sim,rig,leanG,wheelG,mouse,flyM=null;const camS={yaw:0},SND={ev(){}},burst=()=>{};`;
const v3=(x=0,y=0,z=0)=>({x,y,z,set(a,b,c){this.x=a;this.y=b;this.z=c}}),J=(x,y,z,rx=0,ry=0,rz=0)=>({position:v3(x,y,z),rotation:v3(rx,ry,rz),scale:v3(1,1,1),visible:true});
const F=new Function('J','v3',pre+fs.readFileSync(D+'vida.js','utf8')+fs.readFileSync(p4,'utf8')+fs.readFileSync(D+'pose.js','utf8')+`;return (seed,easy,amigo,dtf)=>{
 let q=seed;const az=()=>{q=(q*48271)%2147483647;return q/2147483647};const W={cols:[],bits:[],checks:[],movers:[],gadgets:[],floor:-20,goal:{x:0,y:0,z:-60,r:3}};const col=(x0,x1,f0,f1,y)=>W.cols.push({t:'b',x0,x1,z0:-f1,z1:-f0,y0:y,y1:y,bot:y-1,vx:0,vy:0,vz:0,ox:0,oy:0,oz:0});col(-14,14,-14,30,0);col(-9,9,30,36,.9);col(-14,14,38,90,.9);W.goal.y=.9;
 sim=new Sim(W,'queso',easy,{x:0,y:0,f:0});const root=J(0,0,0),m=mouse=root;m.vd=vidaNueva();m.hip=J(0,.125,0);m.body=J(0,0,0);m.head=J(0,.41,-.02);m.arms=[-1,1].map(s=>J(s*.165,.255,-.02));m.legs=[-1,1].map(s=>J(s*.1,.03,0));m.ears=[-1,1].map(s=>J(s*.185,.235,.03));m.eyes=[-1,1].map(s=>J(s*.105,.125,-.165,0,-s*.42,0));m.tail=Array.from({length:9},(_,i)=>J(0,i?0:.06,i?.068:.17));m.flap=[];for(const s of [-1,1])for(let i=0;i<4;i++)m.flap.push([i?J(0,-.072,0):J(s*.045+.02,.3,.16),i,s]);m.stars=J(0,.4,0);m.boca=J(0,-.048,-.235);m.gotas=[J(0,.3,.02),J(0,.3,.02)];
 rig=J(0,0,0);leanG=J(0,0,0);wheelG=J(0,R,0);wheelG.userData={kind:'queso'};flyM=null;
 const home=()=>{m.position.set(0,R*2,0);m.vd.turn=0;flyM=null};home();const P=[m.hip,m.body,m.head,m.stars,m.boca,...m.gotas,...m.ears,...m.eyes,...m.arms,...m.legs,...m.tail,...m.flap.map(f=>f[0])],L=[];
 let I=NOI,acc=0;const N=60*40;L.push(['P',easy?1:0,amigo?1:0,dtf].join(' '));const A={x:3,z:-5};
 for(let n=0;n<N;n++){const dt=dtf>0?dtf:.004+az()*.04;if(n%22===0)I=n>200&&n<560?NOI:{w:az()<.8?1:0,s:az()<.12?1:0,steer:az()<.4?az()*2-1:0,bal:az()<.3?az()*2-1:0,jump:az()<.35};
  if(n===1300){sim.spawn({x:0,y:.9,z:-52,yaw:0});home()}if(n>1300&&!sim.done)I={w:1,s:0,steer:0,bal:0,jump:false};
  let g=0;if(amigo&&n%170===20){g=1+(n/170|0)%6;avisa(m,'gesto',g,1.1)}
  acc+=dt;let k=0;while(acc>=1/120){sim.step(1/120,I);acc-=1/120;k++}
  for(const [e,a] of sim.ev){if(e==='jump')avisa(m,'salto',a);if(e==='land')avisa(m,'cae',a,sim.phi);if(e==='bump')avisa(m,'choque');if(e==='fall'){avisa(m,'cayo',sim.falls);const D0=leanG.position.y,h=m.position.y,c=Math.cos(sim.phi)*h+D0,d=Math.sin(sim.phi)*h;m.position.set(sim.x+Math.cos(sim.yaw)*d,sim.y+c,sim.z+Math.sin(sim.yaw)*d);flyM={vx:sim.vx*.5+Math.cos(sim.yaw)*sim.side*1.7,vy:2.6,vz:sim.vz*.5+Math.sin(sim.yaw)*sim.side*1.7}}if(e==='respawn'||e==='getup'){home();avisa(m,'vuelve')}}sim.ev.length=0;
  const cy=Math.sin(n*.01);pose(dt,0,cy,amigo?A:null);
  L.push(['I',dt,k,I.w,I.s,I.steer,I.bal,I.jump?1:0,g,n===1300?1:0].join(' '));L.push('O '+[m.position.x,m.position.y,m.position.z,m.rotation.y,m.vd.lift,...P.flatMap(j=>[j.position,j.rotation,j.scale].flatMap(v=>[v.x,v.y,v.z]).concat(j.visible?1:0))].join(' '))}
 L.push('E '+sim.falls+' '+(sim.done?1:0));return L.join('\\n')}`)(J,v3);
let t='',n=0;for(let s=1;s<=24;s++){t+=F(s*7919+3,s%3>0,s%4===0,s%2?1/60:0)+'\n';n++}fs.writeFileSync(out,t);console.log(n,'partidas',(t.length/1e6|0)+' MB');
