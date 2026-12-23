// Escribe Content/Data/<nivel>.json a partir del nivel del prototipo (solo datos; las mallas salen aparte).
// Uso: node export_level.cjs <carpeta del prototipo> <three.cjs> <nivel>
const fs=require('fs'),path=require('path');
const [,, JUEGO,THREE,ID]=process.argv, T=require(path.resolve(THREE));
const ctx=new Proxy(()=>ctx,{get:(o,k)=>k==='createImageData'?(w,h)=>({data:new Uint8ClampedArray(w*h*4)}):k===Symbol.toPrimitive?()=>0:ctx,set:()=>true,apply:()=>ctx});
const document={createElement:()=>({getContext:()=>ctx,width:1,height:1})};
const src=['p2.js','p3.js','level_gadgets.js','level_tejados.js','level_paris.js','level_paris_v2.js','p4.js'].map(f=>fs.readFileSync(path.join(JUEGO,f),'utf8')).join('\n');
const W0={};Object.defineProperty(globalThis,'PAR',{get:()=>W0.PAR,configurable:true}); // PAR es global en el navegador
const G=new Function('T','document','window',src+'\nmakeMaterials();return {LEVELS,World,Polea,Globo,PA_PEND,PA2_S,V_C}')(T,document,W0);
const L=G.LEVELS.find(l=>l.id===ID),W=G.World(new T.Scene());L.build(W);
const spheres=W.cols.filter(c=>c.t==='s'),own=new Map(),movers=[],moverMeshes=[];
const S=G.PA2_S;if(W.movers.length!==G.PA_PEND.length+S.n)throw Error('móvil sin exportar');
G.PA_PEND.forEach(([f,l,amp,w,ph],i)=>{own.set(spheres[i],i);movers.push({kind:'pendulum',x:28.5,y:4.4+l+.8,z:-f,L:l,amp,w,ph});moverMeshes.push({mesh:i?'SM_Mover_Farol':'SM_Mover_Cola',mover:i,x:28.5,y:4.4+l+.8,z:-f})});
const mesh=(name,c)=>moverMeshes.push({mesh:name,mover:own.get(c),x:(c.x0+c.x1)/2,y:c.y0,z:(c.z0+c.z1)/2});
for(const g of W.gadgets){
  if(g instanceof G.Polea){own.set(g.a,movers.length);own.set(g.b,movers.length+1);movers.push({kind:'pulley',range:g.max,vmax:g.vmax,acc:g.acc,wait:2.5,sack:g.saco},{kind:'pulleyMate'});mesh('SM_Mover_Cesta',g.a);mesh('SM_Mover_Cesta',g.b)}
  else{own.set(g.c,movers.length);movers.push({kind:'balloon',range:g.largo,vmax:g.vmax,acc:g.acc,wait:g.espera});mesh('SM_Mover_Globo',g.c)}}
// los discos van al final para no mover los índices que usan los guiones
S.pts.forEach(([x,f],j)=>{const i=movers.length;own.set(W.movers[G.PA_PEND.length+j].c,i);movers.push({kind:'sink',amp:3,ph:S.fase+(j-S.n)*S.paso,beat:G.V_C,cycle:S.ciclo,down:S.baja,ramp:.16});moverMeshes.push({mesh:'SM_Paris_Sombrilla',mover:i,x,y:S.y,z:-f,fold:true})});
const cols=W.cols.map(c=>{const mover=own.get(c)??-1;return c.t==='b'?{t:'b',x0:c.x0,x1:c.x1,z0:c.z0,z1:c.z1,y0:c.y0,y1:c.y1,bot:c.bot,lost:!!c.lost,mover}:c.t==='c'?{t:'c',cx:c.cx,cz:c.cz,r:c.r,y0:c.y0,y1:c.y1,bot:c.bot,lost:!!c.lost,mover}:{t:'s',cx:c.cx,cy:c.cy,cz:c.cz,r:c.r,mover}});
const D={id:L.id,name:L.name,floor:L.floor,drop:W.drop||0,start:{x:L.start.x,y:L.start.y,z:-L.start.f||0,yaw:0},goal:W.goal,checks:W.checks,bits:W.bits.map(({x,y,z})=>({x,y,z})),cols,movers,moverMeshes,spinners:[]};
fs.writeFileSync(path.join(__dirname,'..','Content','Data',ID+'.json'),JSON.stringify(D,null,1)+'\n');console.log(ID,cols.length,'colisiones',movers.length,'móviles');
