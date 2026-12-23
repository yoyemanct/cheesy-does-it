// Un lugar nuevo (japon, china o abuela) sin navegador: física y robot del prototipo. Escribe las partidas para parity.cpp y el guion para -RCScript.
// Uso: node lugar_js.cjs <japon|china|abuela> <escenarios/japon|china|cocina2> <three.cjs> <carpeta de salida>
const fs=require('fs'),path=require('path');const [,, ID,JUEGO,THREE,OUT]=process.argv,T=require(path.resolve(THREE)),leer=f=>fs.readFileSync(path.join(JUEGO,f),'utf8');fs.mkdirSync(OUT,{recursive:true});
const ctx=new Proxy(()=>ctx,{get:(o,k)=>k==='createImageData'||k==='getImageData'?(...a)=>{const [w,h]=a.slice(-2);return {data:new Uint8ClampedArray(w*h*4)}}:k===Symbol.toPrimitive?()=>0:ctx,set:()=>true,apply:()=>ctx});
const document={createElement:()=>({getContext:()=>ctx,width:1,height:1})},win={};
const ARCHIVO={abuela:'cocina'}[ID]||ID; // así se llaman sus archivos en el prototipo
const src=['p2.js','p3.js','level_gadgets.js','level_tejados.js','nivel_'+ARCHIVO+'.js','level_'+ARCHIVO+'.js','p4.js'].map(leer).join('\n');
const G=new Function('T','document','window','calm','sim',src+'\nmakeMaterials();return {LEVELS,World,Sim,WHEELS,NOI}')(T,document,win,false,null);
const J=JSON.parse(fs.readFileSync(path.join(__dirname,'../Content/Data/'+ID+'.json'),'utf8')),L=G.LEVELS.find(l=>l.id===ID),W=G.World(new T.Scene());L.build(W);W.floor=L.floor;W.snap=W.cols.map(c=>({...c}));
const bad=[],eq=(a,b,k)=>{if(Math.abs((a??0)-(b??0))>1e-9)bad.push(`${k}: ${a} / ${b}`)};
eq(J.cols.length,W.cols.length,'cols');eq(J.movers.length,W.movers.length,'movers');J.cols.forEach((c,k)=>{for(const f of c.t==='b'?['x0','x1','z0','z1','y0','y1','bot']:c.t==='c'?['cx','cz','r','y0','y1','bot']:['cx','cy','cz','r'])eq(c[f]-(/^(y0|y1|bot)$/.test(f)&&c.mover>=0?J.movers[c.mover].base||0:0),W.cols[k][f],k+f)}); // en el dragón y en las tapas, base es la altura que ya va en el choque
W.checks.forEach((c,k)=>{for(const f of ['x','y','z','yaw','r'])eq(J.checks[k][f],c[f],'control'+k+f)});W.bits.forEach((c,k)=>{for(const f of 'xyz')eq(J.bits[k][f],c[f],'quesito'+k+f)});for(const f of ['x','y','z','r'])eq(J.goal[f],W.goal[f],'meta'+f);eq(J.floor,L.floor,'suelo');eq(J.drop,W.drop,'caída');
console.log(`${ID}: ${W.cols.length} colisiones, ${W.movers.length} móviles; diferencias con el prototipo: ${bad.length}`,bad.slice(0,5).join('; '));if(bad.length)process.exitCode=1;
const o=[`floor ${J.floor} ${J.drop||0}`,`start ${J.start.x} ${J.start.y} ${J.start.z} ${J.start.yaw}`,`goal ${J.goal.x} ${J.goal.y} ${J.goal.z} ${J.goal.r}`];
J.cols.forEach(c=>o.push(c.t==='b'?`box ${c.x0} ${c.x1} ${c.z0} ${c.z1} ${c.y0} ${c.y1} ${c.bot} ${+c.lost} ${c.mover}`:c.t==='c'?`cyl ${c.cx} ${c.cz} ${c.r} ${c.y0} ${c.y1} ${c.bot} ${+c.lost} ${c.mover}`:`sph ${c.cx} ${c.cy} ${c.cz} ${c.r} ${c.mover}`));
J.movers.forEach(m=>o.push(m.kind==='sway'?`sway ${m.x} ${m.y} ${m.z} ${m.ph} ${m.beat} ${m.cycle} ${m.lag}`:`glide ${m.x} ${m.y} ${m.z} ${m.ph} ${m.beat} ${m.cycle} ${m.start} ${m.open} ${m.hold} ${m.shut} ${+m.back}`));
J.checks.forEach(c=>o.push(`check ${c.x} ${c.y} ${c.z} ${c.yaw} ${c.r}`));J.bits.forEach(b=>o.push(`bit ${b.x} ${b.y} ${b.z}`));fs.writeFileSync(path.join(OUT,ID+'.txt'),o.join('\n')+'\n');
let rs=1,rec,teclas;const rnd=()=>{rs=(rs*48271)%2147483647;return rs/2147483647},EV=['charge','jump','land','bump','fall','thud','lost','void','respawn','getup','bit','check','goal'],ST=['play','fall','void'],N=31,tot={},files=[];
class Rec extends G.Sim{
  constructor(...a){super(...a);this.live=true}
  spawn(c){super.spawn(c);if(this.live&&!this.inStep)this.cmd=[c.x,c.y,c.z,c.yaw]}
  step(dt,I){const n0=this.ev.length,cmd=this.cmd||null;this.cmd=null;this.inStep=true;const t0=this.t,inp=[+!!I.w,+!!I.s,I.steer,I.bal,+!!I.jump];teclas?.push({w:!!I.w,s:!!I.s,steer:I.steer,bal:I.bal,jump:!!I.jump});super.step(dt,I);this.inStep=false;let h=0,mag=0;for(const [k,a] of this.ev.slice(n0)){h=h*14+EV.indexOf(k)+1;if(typeof a==='number')mag+=a;tot[k]=(tot[k]||0)+1}
    rec.push(cmd?1:0,...(cmd||[0,0,0,0]),...inp,t0,this.x,this.y,this.z,this.yaw,this.vx,this.vy,this.vz,this.phi,this.dphi,this.yawR,this.charge,this.spin,this.time,this.coy,this.air,+this.ground+2*ST.indexOf(this.state)+8*this.done+16*!!this.jumped+32*this.charging,this.falls,this.cpi,h,mag)}}
const reset=()=>{W.cols.forEach((c,i)=>{for(const k in c)if(!(k in W.snap[i]))delete c[k];Object.assign(c,W.snap[i])});W.bits.forEach(b=>b.got=false)};
const save=(name,wheel,easy,run)=>{reset();rec=[];const r=run(),f=files.length+'.bin';fs.writeFileSync(path.join(OUT,f),Buffer.from(Float64Array.from(rec).buffer));files.push([f,ID,wheel,+easy,rec.length/N,name].join(' '));return r};
const {jugar,M}=require(path.resolve(JUEGO,'prueba.cjs'));let limpia=null,n=0,meta=0,caidas=0,distintas=0,tiempos=[];
for(const easy of [true,false])for(const edad of ['perfecto','joven16','adulto35','nino8','mayor68'])for(let k=1;k<=6;k++){const g=[],r=jugar({...M[ARCHIVO.toUpperCase()],grabar:g},edad,k,easy,150);
  save('robot-'+edad,'queso',easy,()=>{const s=new Rec(W,'queso',easy,L.start);s.t=k*.731;for(const I of g){s.ev.length=0;s.step(1/120,I)}n++;meta+=s.done;caidas+=s.falls;if(s.done)tiempos.push(s.time);if(s.done!==r.done||s.falls!==r.falls.length)distintas++;if(!limpia&&s.done&&!s.falls&&easy)limpia={k:k*.731,g,t:s.time};return s})}
console.log(`robot en meta ${meta}/${n}, caídas ${caidas}, ${distintas} no repiten la prueba del prototipo, entre ${Math.min(...tiempos)} y ${Math.max(...tiempos)} s`);teclas=null;
const spots=[null,...W.checks,...J.moverMeshes.map(m=>({x:m.x,y:m.y+1,z:m.z,yaw:0}))];
for(const wheel of Object.keys(G.WHEELS))for(const easy of [true,false])spots.forEach((p,k)=>save('azar',wheel,easy,()=>{rs=1+k*7919+wheel.length*131+easy*17;const s=new Rec(W,wheel,easy,L.start);s.t=k*1.37;if(p)s.spawn(p);let I={...G.NOI},left=0;const fwd=rnd();for(let q=0;q<120*25;q++){if(left--<=0){left=6+rnd()*90|0;I={w:rnd()<.35+.5*fwd?1:0,s:rnd()<.18?1:0,steer:rnd()<.45?0:rnd()*2-1,bal:rnd()<.5?0:Math.max(-1,Math.min(1,-(s.phi*4+s.dphi*1.5))),jump:rnd()<.4}}s.ev.length=0;s.step(1/120,I);if(p&&q%600===599)s.spawn(p)}}));
fs.writeFileSync(path.join(OUT,'runs.txt'),files.join('\n')+'\n');console.log('partidas',files.length,'eventos JS:',JSON.stringify(tot));
// guion: mismos tramos que guiones_cielo.cjs, con el giro sin redondear
if(!limpia)throw Error('sin partida limpia');{const {k,g,t}=limpia,D=1/120,s=[`# ${L.name}, asistido, ${t.toFixed(1)} s y sin caídas en el prototipo. Entradas grabadas del robot`,'nivel '+ID,'rueda queso','facil 1',`fase ${k.toFixed(6)}`,`fin ${Math.ceil(t)+5}`];
 const tramo=(f,w)=>{let a=0;for(let i=1;i<=g.length;i++)if(i===g.length||f(g[i])!==f(g[a])){if(f(g[a]))s.push(`t ${((a-.5)*D).toFixed(6)} ${((i-.5)*D).toFixed(6)} ${w(f(g[a]))}`);a=i}};
 tramo(I=>I.w?1:0,()=>'rodar');tramo(I=>I.s?1:0,()=>'frenar');tramo(I=>I.jump?1:0,()=>'saltar');tramo(I=>Math.round(I.steer*2000)/2000,v=>'girar '+v);fs.writeFileSync(path.join(OUT,'guion_'+ID+'.txt'),s.join('\n')+'\n');console.log('guion',s.length,'líneas')}
