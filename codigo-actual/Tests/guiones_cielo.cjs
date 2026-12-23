// Convierte una partida del jugador simulado (sin caídas, asistido) en un guion para -RCScript.
// Uso: node guiones_cielo.cjs <escenarios/cielo> <carpeta de salida>
const fs=require('fs'),path=require('path'),[,, ESC,O]=process.argv,{jugar,M}=require(path.resolve(ESC,'prueba.cjs'));
for(const n of [1,2,3]){let ok=null;for(let k=1;k<60&&!ok;k++){const g=[],r=jugar({...M['CIELO'+n],grabar:g},'perfecto',k,true,150);if(r.done&&!r.falls.length)ok={k,g,t:r.t}}
 if(!ok)throw Error('sin partida limpia en '+n);const {k,g,t}=ok,D=1/120,o=[`# El vals del cielo ${n}, asistido, ${t.toFixed(1)} s y sin caídas en el prototipo. Entradas grabadas del jugador simulado`,`nivel cielo${n}`,'rueda queso','facil 1',`fase ${(k*.731).toFixed(6)}`,`fin ${Math.ceil(t)+5}`];
 // el paso i lee el reloj del guion: los tramos se cortan a mitad de paso para que no dependan del redondeo
 const tramo=(f,w)=>{let a=0;for(let i=1;i<=g.length;i++)if(i===g.length||f(g[i])!==f(g[a])){if(f(g[a]))o.push(`t ${((a-.5)*D).toFixed(6)} ${((i-.5)*D).toFixed(6)} ${w(f(g[a]))}`);a=i}};
 tramo(I=>I.w?1:0,()=>'rodar');tramo(I=>I.s?1:0,()=>'frenar');tramo(I=>I.jump?1:0,()=>'saltar');tramo(I=>Math.round(I.steer*100)/100,v=>'girar '+v);
 fs.writeFileSync(path.join(O,`cielo${n}.txt`),o.join('\n')+'\n');console.log('cielo'+n,'semilla',k,t.toFixed(2),'s',o.length,'líneas')}
