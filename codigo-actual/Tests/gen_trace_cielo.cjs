// Partidas de los tres recorridos del cielo con la física JS, para compararlas con la de C++ (parity.cpp).
// Uso: node gen_trace_cielo.cjs <carpeta escenarios/cielo> <three.cjs> <carpeta de salida>
const fs=require('fs'),path=require('path');const [,, JUEGO,THREE,OUT]=process.argv;
const G=require('./cielo_js.cjs').cargar(JUEGO,THREE),{jugar,M}=require(path.resolve(JUEGO,'prueba.cjs'));
const DATA=path.join(__dirname,'..','Content','Data');let rs=1;const rnd=()=>{rs=(rs*48271)%2147483647;return rs/2147483647};
const EV=['charge','jump','land','bump','fall','thud','lost','void','respawn','getup','bit','check','goal'],ST=['play','fall','void'],N=31;let rec;const tot={},files=[];
class Rec extends G.Sim{
  constructor(...a){super(...a);this.live=true}
  spawn(c){super.spawn(c);if(this.live&&!this.inStep)this.cmd=[c.x,c.y,c.z,c.yaw]}
  step(dt,I){const n0=this.ev.length,cmd=this.cmd||null;this.cmd=null;this.inStep=true;const t0=this.t,inp=[+!!I.w,+!!I.s,I.steer,I.bal,+!!I.jump];super.step(dt,I);this.inStep=false;let h=0,mag=0;for(const [k,a] of this.ev.slice(n0)){h=h*14+EV.indexOf(k)+1;if(typeof a==='number')mag+=a;tot[k]=(tot[k]||0)+1}
    rec.push(cmd?1:0,...(cmd||[0,0,0,0]),...inp,t0,this.x,this.y,this.z,this.yaw,this.vx,this.vy,this.vz,this.phi,this.dphi,this.yawR,this.charge,this.spin,this.time,this.coy,this.air,+this.ground+2*ST.indexOf(this.state)+8*this.done+16*!!this.jumped+32*this.charging,this.falls,this.cpi,h,mag);this.ev.length=0}}
const reset=W=>{W.cols.forEach((c,i)=>{for(const k in c)if(!(k in W.snap[i]))delete c[k];Object.assign(c,W.snap[i])});W.bits.forEach(b=>b.got=false)};
function save(name,id,W,wheel,easy,run){reset(W);rec=[];const r=run(W);const f=files.length+'.bin';fs.writeFileSync(path.join(OUT,f),Buffer.from(Float64Array.from(rec).buffer));files.push([f,id,wheel,+easy,rec.length/N,name].join(' '));return r}
for(const n of [1,2,3]){const id='cielo'+n,L=G.LEVELS.find(l=>l.id===id),W=G.World(new G.T.Scene());L.build(W);W.floor=L.floor;W.snap=W.cols.map(c=>({...c}));
  const J=JSON.parse(fs.readFileSync(path.join(DATA,id+'.json'),'utf8')),bad=[],eq=(a,b,k)=>{if((a??0)+0!==(b??0)+0)bad.push(`${k}: ${a} / ${b}`)};
  eq(J.cols.length,W.cols.length,'cols');eq(J.movers.length,W.movers.length,'movers');eq(J.drop,W.drop,'drop');W.cols.forEach((c,k)=>{for(const f of c.t==='b'?['x0','x1','z0','z1','y0','y1','bot']:['cx','cz','r','y0','y1','bot'])eq(J.cols[k][f],c[f],k+f)});W.checks.forEach((c,k)=>{for(const f of ['x','y','z','yaw','r'])eq(J.checks[k][f],c[f],'control'+k+f)});W.bits.forEach((c,k)=>{for(const f of 'xyz')eq(J.bits[k][f],c[f],'quesito'+k+f)});for(const f of ['x','y','z','r'])eq(J.goal[f],W.goal[f],'meta'+f);
  console.log(`nivel ${id}: ${W.cols.length} colisiones, ${W.movers.length} móviles; diferencias con el prototipo: ${bad.length}`,bad.slice(0,5).join('; '));if(bad.length)process.exitCode=1;
  const o=[`floor ${J.floor} ${J.drop}`,`start ${J.start.x} ${J.start.y} ${J.start.z} ${J.start.yaw}`,`goal ${J.goal.x} ${J.goal.y} ${J.goal.z} ${J.goal.r}`];
  J.cols.forEach(c=>o.push(c.t==='b'?`box ${c.x0} ${c.x1} ${c.z0} ${c.z1} ${c.y0} ${c.y1} ${c.bot} ${+c.lost} ${c.mover}`:`cyl ${c.cx} ${c.cz} ${c.r} ${c.y0} ${c.y1} ${c.bot} ${+c.lost} ${c.mover}`));
  J.movers.forEach(m=>o.push(m.kind==='sink'?`sink ${m.amp} ${m.ph} ${m.beat} ${m.cycle} ${m.down} ${m.ramp}`:`bellows ${m.amp} ${m.ph} ${m.beat} ${m.open} ${m.hold} ${m.shut}`));
  J.checks.forEach(c=>o.push(`check ${c.x} ${c.y} ${c.z} ${c.yaw} ${c.r}`));J.bits.forEach(b=>o.push(`bit ${b.x} ${b.y} ${b.z}`));fs.writeFileSync(path.join(OUT,id+'.txt'),o.join('\n')+'\n');
  // el jugador simulado del prototipo: se graban sus controles y se repiten aquí
  let done=0,all=0;for(const easy of [true,false])for(const edad of ['perfecto','joven16','adulto35','nino8','mayor68'])for(let k=1;k<=6;k++){const g=[],r=jugar({...M['CIELO'+n],grabar:g},edad,k,easy,150);
    save('robot-'+edad,id,W,'queso',easy,W=>{const s=new Rec(W,'queso',easy,L.start);s.t=k*.731;for(const I of g)s.step(1/120,I);all++;done+=s.done;if(s.done!==r.done||s.falls!==r.falls.length)console.log('  el nivel dibujado no repite la prueba',id,edad,k,s.falls,r.falls.length)})}
  console.log(`  robot en meta ${done}/${all}`);
  // entradas al azar desde el inicio, los controles y encima de cada pieza móvil
  const on=J.moverMeshes.map(m=>({x:m.x,y:m.y,z:m.z,yaw:0})),spots=[null,...W.checks,...on];
  for(const wheel of Object.keys(G.WHEELS))for(const easy of [true,false])spots.forEach((p,k)=>save('azar',id,W,wheel,easy,W=>{rs=1+k*7919+n*31+wheel.length*131+easy*17;const s=new Rec(W,wheel,easy,L.start);s.t=k*1.37;if(p)s.spawn(p);let I={...G.NOI},left=0;const fwd=rnd();for(let q=0;q<120*25;q++){if(left--<=0){left=6+rnd()*90|0;I={w:rnd()<.35+.5*fwd?1:0,s:rnd()<.18?1:0,steer:rnd()<.45?0:rnd()*2-1,bal:rnd()<.5?0:Math.max(-1,Math.min(1,-(s.phi*4+s.dphi*1.5))),jump:rnd()<.4}}s.step(1/120,I);if(p&&q%600===599)s.spawn(p)}}))}
fs.writeFileSync(path.join(OUT,'runs.txt'),files.join('\n')+'\n');console.log('partidas',files.length,'eventos JS:',JSON.stringify(tot));
