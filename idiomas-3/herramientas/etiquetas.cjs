// Dibuja las etiquetas redondas con el nombre y la curación de cada lugar en un idioma de la tabla.
// Uso: node etiquetas.cjs <arte.js> <Content/UI> <idioma> [lugar...]   (es escribe en UI/, los demás en UI/<idioma>/)
const fs=require('fs'),path=require('path'),{chromium}=require(process.env.PW||'playwright');
const [,,ARTE,UI,L,...SOLO]=process.argv,filas=fs.readFileSync(path.join(UI,'Textos/textos.tsv'),'utf8').trim().split('\n').map(l=>l.split('\t')),c=filas[0].indexOf(L),t=k=>filas.find(f=>f[0]===k)[c];
const G={cueva:['Cueva',1],paris:['Paris',2],relojero:['Relojero',3],japon:['Japon',2],cielo1:['Cielo1',3,'cielo'],china:['China',3],cielo2:['Cielo2',4,'cielo'],cielo3:['Cielo3',5,'cielo'],noche:['Noche',5],puerto:['Puerto',2],abuela:['Abuela',2],madrid:['Madrid']},MADRID={pt:'Madri',ja:'マドリード',zh:'马德里'};
const ANCHA=L==='ja'||L==='zh'; // esas letras son cuadradas: a igual número se leen más chicas
(async()=>{const b=await chromium.launch(),p=await b.newPage(),out=L==='es'?UI:path.join(UI,L);fs.mkdirSync(out,{recursive:true});
const font=fs.readFileSync(path.join(UI,'Fonts',t('LetraTitulo'))).toString('base64');
await p.setContent(`<style>@font-face{font-family:Chango;src:url(data:font/ttf;base64,${font})}*{margin:0}body{background:transparent}svg{display:block;width:100vw;height:100vw}</style><div id=d></div>`);await p.addScriptTag({content:fs.readFileSync(ARTE,'utf8')+';window.E=etiqueta'});
for(const [px,pre] of [[256,'Etiqueta_'],[512,'EtiquetaG_']]){await p.setViewportSize({width:px,height:px});for(const id of SOLO.length?SOLO:Object.keys(G)){const [k,g,art]=G[id];await p.evaluate(async([a,n,m,f])=>{d.innerHTML=E(a,n,m);await document.fonts.load('20px Chango',n+m);await document.fonts.ready;
 for(const x of d.querySelectorAll('text')){const w=x.getComputedTextLength(),max=x.querySelector('textPath').getAttribute('href').startsWith('#a')?205:120;x.setAttribute('font-size',x.getAttribute('font-size')*Math.min(f,max/w))}},[art||id,g?t(`Ui${k}Name`):MADRID[L]||k,t(g?'UiGrade'+g:'UiFriends'),ANCHA?1.22:1]);await p.screenshot({path:path.join(out,pre+id+'.png'),omitBackground:true})}}
await b.close()})()
