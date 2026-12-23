// Pasa poses.json (de ver_cielo.cjs) a texto para vals.cpp. Uso: node vals.cjs <poses.json> <poses.txt>
const fs=require('fs'),path=require('path'),[,, I,O]=process.argv,D=JSON.parse(fs.readFileSync(I,'utf8')),o=[],m12=m=>[0,1,2,4,5,6,8,9,10,12,13,14].map(i=>m[i]).join(' ');
D.cielo.forEach((c,q)=>{const J=JSON.parse(fs.readFileSync(path.join(__dirname,`../Content/Data/cielo${q+1}.json`),'utf8')),plates=J.moverMeshes.filter(x=>J.movers[x.mover].kind==='bellows').map(x=>J.cols.find(k=>k.mover===x.mover)),pairs=[];
 for(let i=1;i<plates.length;i++)if(J.movers[J.cols.find(k=>k===plates[i]).mover].amp>0)pairs.push([plates[i-1],plates[i]]);
 for(const f of c){for(const k of ['gig','met'])for(const g of f[k])o.push([k,f.t,...g.a,g.m.map(m12).join(' ')].join(' '));if(f.telas.length!==pairs.length)throw Error('telas');f.telas.forEach(([x,y,z,s],i)=>o.push(['tela',f.t,x,y,z,s,pairs[i][0].z0,pairs[i][1].z1].join(' ')))}});
const pts=[[20.8,143.4],[19.5,147.1],[19.1,151],[19.9,154.9],[21.8,158.4]],C=180/168;
for(const f of D.paris){o.push(`pulso ${f.t} ${f.pulso}`);pts.forEach(([x,z],j)=>{const h=f.hunde[j],m=f.M.find(m=>Math.abs(m[12]-x)+Math.abs(m[14]+z)<1e-9&&Math.abs(m[13]-(4.4-.55*h))<1e-9&&Math.abs(m[0]-(1-.86*h))<1e-9);if(!m)throw Error('sombrilla '+j);o.push(`sombrilla ${f.t} ${-(j-5)*.6} ${m12(m)}`)});
 for(let i=0;i<14;i++){const l=(f.t/C/8+i/14)%1,e=1-(1-l)**2,z=-221+e*62,m=f.M.find(m=>Math.abs(m[14]-z)<1e-9);if(!m)throw Error('nota '+i);o.push(`nota ${f.t} ${i} ${m12(m)}`)}}
fs.writeFileSync(O,o.join('\n')+'\n');
