// Escribe Content/Data/cielo1|2|3.json a partir del prototipo (solo datos).
// Uso: node export_cielo.cjs <carpeta escenarios/cielo> <three.cjs>
const fs=require('fs'),path=require('path');
const G=require('./cielo_js.cjs').cargar(process.argv[2],process.argv[3]);
const cm=v=>Math.round(v*100);
exports.nombres={placa:(m,i)=>`SM_Cielo_Placa_${cm(m.x1-m.x0)}x${cm(m.largo)}_${i%2?'Rojo':'Vino'}`,tecla:m=>`SM_Cielo_Tecla_${cm(m.x1-m.x0)}x${cm(m.largo)}`,boton:m=>`SM_Cielo_Boton_${cm(m.r)}`,tela:m=>`SM_Cielo_Tela_${cm(m.x1-m.x0-.12)}`};
for(const n of [1,2,3]){const L=G.LEVELS.find(l=>l.id==='cielo'+n),C=G['CIELO'+n],N=exports.nombres,sf=n===2?'_A':'';
  const W=G.World(new G.T.Scene());L.build(W);const own=new Map(),movers=[],moverMeshes=[];
  const pon=(m,mesh,x,y,z)=>{const i=movers.length,w=W.movers[i];own.set(w.c,i);movers.push(m);moverMeshes.push({mesh:mesh+sf,mover:i,x,y,z});
    if(Math.abs(w.bx-x)+Math.abs(w.by-y)+Math.abs(w.bz-z)>1e-9)throw Error('origen distinto en '+i)};
  const beat=G.COMPAS,hunde=(m,j)=>({kind:'sink',amp:3,ph:m.fase+(j-m.n)*m.paso,beat,cycle:m.ciclo,down:m.baja,ramp:.16});
  for(const m of C.fuelles)for(let i=0;i<m.n;i++)pon({kind:'bellows',amp:i*m.abre,ph:m.fase,beat,open:m.ab,hold:m.q1,shut:m.q2},N.placa(m,i),(m.x0+m.x1)/2,m.y,-(m.f+i*(m.largo+m.luz)+m.largo/2));
  for(const m of C.teclas)for(let j=0;j<m.n;j++)pon(hunde(m,j),N.tecla(m),(m.x0+m.x1)/2,m.y,-(m.f+j*(m.largo+m.luz)+m.largo/2));
  for(const m of C.botones||[])m.pts.forEach(([x,f],j)=>pon(hunde(m,j),N.boton(m),x,m.y,-f));
  if(movers.length!==W.movers.length)throw Error('móvil sin exportar');
  const cols=W.cols.map(c=>{const mover=own.get(c)??-1;return c.t==='b'?{t:'b',x0:c.x0,x1:c.x1,z0:c.z0,z1:c.z1,y0:c.y0,y1:c.y1,bot:c.bot,lost:!!c.lost,mover}:{t:'c',cx:c.cx,cz:c.cz,r:c.r,y0:c.y0,y1:c.y1,bot:c.bot,lost:!!c.lost,mover}});
  const D={id:L.id,name:L.name,medal:L.medal,floor:L.floor,drop:W.drop,start:{x:L.start.x,y:L.start.y,z:-L.start.f||0,yaw:0},goal:W.goal,checks:W.checks,bits:W.bits.map(({x,y,z})=>({x,y,z})),cols,movers,moverMeshes,spinners:[]};
  // cada pieza móvil tiene que dar lo mismo que la función del prototipo
  let e=0;const q=u=>u<=0?0:u>=1?1:u*u*(3-2*u),mod=(a,b)=>((a%b)+b)%b;for(let k=0;k<6000;k++){const t=k*.0171;movers.forEach((m,i)=>{const r=W.movers[i].fn(t);let o;if(m.kind==='sink'){const b=mod(t/m.beat+m.ph,m.cycle);o=[0,-m.amp*(q(b/m.ramp)-q((b-m.down)/m.ramp)),0]}else{const b=mod(t/m.beat+m.ph,2*m.open+m.hold+m.shut);o=[0,0,-m.amp*(b<m.open?q(b/m.open):b<m.open+m.hold?1:b<2*m.open+m.hold?1-q((b-m.open-m.hold)/m.open):0)]}for(let z=0;z<3;z++)e=Math.max(e,Math.abs(o[z]-r[z]))})}
  fs.writeFileSync(path.join(__dirname,'..','Content','Data',L.id+'.json'),JSON.stringify(D,null,1)+'\n');console.log(L.id,cols.length,'colisiones',movers.length,'móviles, error de fórmula',e)}
