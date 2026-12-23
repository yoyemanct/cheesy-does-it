// Carga los niveles del cielo del prototipo sin navegador: las texturas no importan aquí.
const fs=require('fs'),path=require('path');
exports.cargar=(JUEGO,THREE)=>{const T=require(path.resolve(THREE));
const ctx=new Proxy(()=>ctx,{get:(o,k)=>k==='createImageData'?(w,h)=>({data:new Uint8ClampedArray(w*h*4)}):k===Symbol.toPrimitive?()=>0:ctx,set:()=>true,apply:()=>ctx});
const document={createElement:()=>({getContext:()=>ctx,width:1,height:1})};
const src=['p2.js','p3.js','level_gadgets.js','level_tejados.js','nivel_cielo.js','level_cielo.js','p4.js'].map(f=>fs.readFileSync(path.join(JUEGO,f),'utf8')).join('\n');
return {T,...new Function('T','document','window',src+'\nmakeMaterials();return {LEVELS,World,Sim,WHEELS,NOI,CIELO1,CIELO2,CIELO3,COMPAS}')(T,document,{})}};
