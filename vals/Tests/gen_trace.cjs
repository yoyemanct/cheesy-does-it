// Genera partidas con la física JS original y las guarda para compararlas con la de C++.
// Uso: node gen_trace.cjs <carpeta del prototipo> <three.cjs> <carpeta de salida>
const fs=require('fs'),path=require('path');
const [,, JUEGO,THREE,OUT]=process.argv, T=require(path.resolve(THREE));
// lienzo falso: las texturas no importan aquí
const ctx=new Proxy(()=>ctx,{get:(o,k)=>k==='createImageData'?(w,h)=>({data:new Uint8ClampedArray(w*h*4)}):k===Symbol.toPrimitive?()=>0:ctx,set:()=>true,apply:()=>ctx});
const document={createElement:()=>({getContext:()=>ctx,width:1,height:1})};
const src=['p2.js','p3.js','level_gadgets.js','level_tejados.js','level_paris.js','level_paris_v2.js','p4.js'].map(f=>fs.readFileSync(path.join(JUEGO,f),'utf8')).join('\n');
const window={};
// el nivel de París lee PAR como variable global del navegador
Object.defineProperty(globalThis,'PAR',{get:()=>window.PAR,configurable:true});
const G=new Function('T','document','window',src+'\nmakeMaterials();return {LEVELS,World,Sim,WHEELS,NOI,makeMouse,poseMouse,setSeed(s){seed=s}}')(T,document,window);
const DATA=path.join(__dirname,'..','Content','Data');
let rs=1;const rnd=()=>{rs=(rs*48271)%2147483647;return rs/2147483647};

/* ---- 1. nivel JSON contra el nivel que construye el prototipo ---- */
G.LEVELS.splice(2,1); // tejados no viaja a Unreal: solo presta su cielo a París
const worlds=G.LEVELS.map((L,i)=>{const s=new T.Scene(),W=G.World(s);G.setSeed(101+i);L.build(W);W.floor=L.floor;W.snap=W.cols.map(c=>({...c}));
  const J=JSON.parse(fs.readFileSync(path.join(DATA,L.id+'.json'),'utf8')),bad=[];const eq=(a,b,n)=>{if(!Object.is((a??0)+0,(b??0)+0))bad.push(`${n}: json ${a} / js ${b}`)};
  eq(J.cols.length,W.cols.length,'cols');eq(J.bits.length,W.bits.length,'bits');eq(J.checks.length,W.checks.length,'checks');eq(J.movers.filter(m=>['slide','pendulum','sink'].includes(m.kind)).length,W.movers.length,'movers');
  W.cols.forEach((c,k)=>{const j=J.cols[k];if(j.t!==c.t)bad.push('tipo '+k);for(const f of c.t==='b'?['x0','x1','z0','z1','y0','y1','bot']:c.t==='c'?['cx','cz','r','y0','y1','bot']:['cx','cy','cz','r'])eq(j[f],c[f],`col ${k}.${f}`);if(!!j.lost!==!!c.lost)bad.push('lost '+k)});
  W.bits.forEach((b,k)=>{for(const f of 'xyz')eq(J.bits[k][f],b[f],`bit ${k}.${f}`)});W.checks.forEach((b,k)=>{for(const f of ['x','y','z','yaw','r'])eq(J.checks[k][f],b[f],`check ${k}.${f}`)});for(const f of ['x','y','z','r'])eq(J.goal[f],W.goal[f],'goal.'+f);eq(J.floor,L.floor,'floor');
  console.log(`nivel ${L.id}: ${W.cols.length} colisiones, ${W.bits.length} quesitos, ${W.checks.length} controles; diferencias con el prototipo: ${bad.length}`);bad.slice(0,8).forEach(b=>console.log('  ',b));if(bad.length)process.exitCode=1;
  // versión en texto para el programa de C++
  const o=[`floor ${J.floor} ${J.drop||0}`,`start ${J.start.x} ${J.start.y} ${J.start.z} ${J.start.yaw}`,`goal ${J.goal.x} ${J.goal.y} ${J.goal.z} ${J.goal.r}`];
  J.cols.forEach(c=>o.push(c.t==='b'?`box ${c.x0} ${c.x1} ${c.z0} ${c.z1} ${c.y0} ${c.y1} ${c.bot} ${+c.lost} ${c.mover}`:c.t==='c'?`cyl ${c.cx} ${c.cz} ${c.r} ${c.y0} ${c.y1} ${c.bot} ${+c.lost} ${c.mover}`:`sph ${c.cx} ${c.cy} ${c.cz} ${c.r} ${c.mover}`));
  J.movers.forEach(m=>o.push(m.kind==='pulley'?`pulley ${m.range} ${m.vmax} ${m.acc} ${m.wait} ${+m.sack}`:m.kind==='sink'?`sink ${m.amp} ${m.ph} ${m.beat} ${m.cycle} ${m.down} ${m.ramp}`:m.kind==='pulleyMate'?'mate':m.kind==='balloon'?`balloon ${m.range} ${m.vmax} ${m.acc} ${m.wait}`:m.kind==='slide'?`slide ${'xyz'.indexOf(m.axis)} ${m.amp} ${m.w}`:`pend ${m.x} ${m.y} ${m.z} ${m.L} ${m.amp} ${m.w} ${m.ph}`));
  J.checks.forEach(c=>o.push(`check ${c.x} ${c.y} ${c.z} ${c.yaw} ${c.r}`));J.bits.forEach(b=>o.push(`bit ${b.x} ${b.y} ${b.z}`));fs.writeFileSync(path.join(OUT,L.id+'.txt'),o.join('\n')+'\n');return W});
const reset=W=>{for(const g of W.gadgets||[])g.reset();W.cols.forEach((c,i)=>{for(const k in c)if(!(k in W.snap[i]))delete c[k];Object.assign(c,W.snap[i])});W.bits.forEach(b=>b.got=false)};

/* ---- 2. partidas ---- */
const EV=['charge','jump','land','bump','fall','thud','lost','void','respawn','getup','bit','check','goal'],ST=['play','fall','void'],N=31;
let rec;
class Rec extends G.Sim{
  constructor(...a){super(...a);this.live=true}
  spawn(c){super.spawn(c);if(this.live&&!this.inStep)this.cmd=[c.x,c.y,c.z,c.yaw]}
  step(dt,I){const n0=this.ev.length,cmd=this.cmd||null;this.cmd=null;this.inStep=true;const t0=this.t;
    const inp=[+!!I.w,+!!I.s,I.steer,I.bal,+!!I.jump];super.step(dt,I);this.inStep=false;let h=0,mag=0;for(const [k,a] of this.ev.slice(n0)){h=h*14+EV.indexOf(k)+1;if(typeof a==='number')mag+=a;rec.count[k]=(rec.count[k]||0)+1}
    rec.rows.push(cmd?1:0,...(cmd||[0,0,0,0]),...inp,t0,this.x,this.y,this.z,this.yaw,this.vx,this.vy,this.vz,this.phi,this.dphi,this.yawR,this.charge,this.spin,this.time,this.coy,this.air,+this.ground+2*ST.indexOf(this.state)+8*this.done+16*this.jumped_()+32*this.charging,this.falls,this.cpi,h,mag)}
  jumped_(){return +!!this.jumped}
}
const files=[];
function save(name,lv,wheel,easy,run){const W=worlds[lv];reset(W);rec={rows:[],count:{}};const r=run(W);const f=path.join(OUT,`${files.length}.bin`);fs.writeFileSync(f,Buffer.from(Float64Array.from(rec.rows).buffer));files.push([`${files.length}.bin`,G.LEVELS[lv].id,wheel,easy?1:0,rec.rows.length/N,name].join(' '));for(const k in rec.count)tot[k]=(tot[k]||0)+rec.count[k];return r}
const tot={};let done=0,bots=0;
const bot=fs.readFileSync(path.join(JUEGO,'bot.js'),'utf8').replace('window.ROUTES=','const ROUTES=window.ROUTES=');
const wheels=Object.keys(G.WHEELS);
for(let lv=0;lv<3;lv++)for(const wheel of wheels)for(const easy of [true,false]){
  // robot que recorre el nivel
  const game={get world(){return worlds[lv]},LEVELS:G.LEVELS,Sim:Rec};new Function('window','__game','PAR',bot.replace('ROUTES[lv]','ROUTES[lv===2?3:lv]').replace('lv===3&&jy','lv===2&&jy'))(window,game,window.PAR);
  for(const seed of [0,2.3]){const r=save('robot',lv,wheel,easy,()=>window.runBot(lv,wheel,easy,seed));bots++;done+=r.done;if(!r.done)console.log('  robot sin meta:',lv,wheel,easy?'asistido':'real',seed,JSON.stringify(r).slice(0,200))}
  // entradas al azar desde el inicio, los controles y las piezas móviles
  const spots=[null,...worlds[lv].checks,...(lv===2?[{x:27,y:1.4,z:-87.7,yaw:0},{x:27,y:1.4,z:-84,yaw:0},{x:32,y:4.4,z:-87.7,yaw:3},{x:28.5,y:4.4,z:-109,yaw:0},{x:28.5,y:4.4,z:-103,yaw:0},{x:28.5,y:4.4,z:-146,yaw:0},{x:22,y:4.4,z:-139,yaw:0},{x:19.1,y:4.4,z:-151,yaw:0}]:lv?[{x:0,y:3.1,z:-69,yaw:0},{x:0,y:3.1,z:-72,yaw:0},{x:0,y:0,z:-18,yaw:0},{x:.5,y:2.1,z:-41,yaw:1}]:[{x:19.5,y:2.9,z:-69.3,yaw:0},{x:19.5,y:2.9,z:-86,yaw:0},{x:19.5,y:2.9,z:-90,yaw:0},{x:19.5,y:2.9,z:-93,yaw:0},{x:8,y:2.9,z:-61.3,yaw:1.57}])];
  for(let k=0;k<spots.length*2;k++)save('azar',lv,wheel,easy,W=>{rs=1+k*7919+lv*31+wheels.indexOf(wheel)*131+easy*17;const s=new Rec(W,wheel,easy,G.LEVELS[lv].start),p=spots[k%spots.length];s.t=k*1.37;if(p)s.spawn(p);
    let I={...G.NOI},left=0,fwd=rnd();for(let n=0;n<120*40;n++){if(left--<=0){left=6+rnd()*90|0;I={w:rnd()<.35+.5*fwd?1:0,s:rnd()<.18?1:0,steer:rnd()<.45?0:rnd()*2-1,bal:rnd()<.5?0:rnd()<.7?Math.max(-1,Math.min(1,-(s.phi*4+s.dphi*1.5))):Math.sign(rnd()-.5),jump:rnd()<.4}}
      s.step(1/120,I);s.ev.length=0;if(p&&n%1200===1199)s.spawn(p)}});
}
fs.writeFileSync(path.join(OUT,'runs.txt'),files.join('\n')+'\n');
console.log(`partidas: ${files.length}; robot llega a la meta en ${done}/${bots}; eventos JS:`,JSON.stringify(tot));

/* ---- 3. pose del ratón ---- */
{const m=G.makeMouse('blanco'),names={hip:m.hip,body:m.body,head:m.head,earL:m.ears[0],earR:m.ears[1],eyeL:m.eyes[0],eyeR:m.eyes[1],armL:m.arms[0],armR:m.arms[1],legL:m.legs[0],legR:m.legs[1],stars:m.stars};m.tail.forEach((k,i)=>names['tail'+i]=k);m.flap.forEach(([k,i,s])=>names[`scarf${s>0?1:0}_${i}`]=k);
 const parts=JSON.parse(fs.readFileSync(path.join(DATA,'mouse.json'),'utf8')).parts;const out=['parts '+parts.length];for(const p of parts)out.push(`${p.name} ${p.parent||'-'} ${p.pos.join(' ')} ${p.rot.join(' ')}`);
 rs=99;const F=3000;out.push('frames '+F);let o,t=0;for(let n=0;n<F;n++){if(n%40===0)o={run:rnd()*14-5,back:rnd()<.2,lean:rnd()*2-1,vy:rnd()*14-8,speed:rnd()*10,hug:[0,0,.6,1][rnd()*4|0],squeeze:rnd()<.3,steer:rnd()*3-1.5,dazed:rnd()<.2};const dt=.004+rnd()*.03;t+=dt;G.poseMouse(m,o,dt,t);m.updateMatrixWorld(true);
  out.push([o.run,+o.back,o.lean,o.vy,o.speed,o.hug,+o.squeeze,o.steer,+o.dazed,dt,t,m.turn].join(' '));
  for(const p of parts){const k=names[p.name],e=k.matrix.elements;const q=k.position.clone();if(/^(scarf._0|tail0)$/.test(p.name))q.add(k.parent.position);out.push([+k.visible,q.x,q.y,q.z,k.scale.x,k.scale.y,k.scale.z,k.quaternion.x,k.quaternion.y,k.quaternion.z,k.quaternion.w].join(' '))}}
 fs.writeFileSync(path.join(OUT,'pose.txt'),out.join('\n')+'\n')}
