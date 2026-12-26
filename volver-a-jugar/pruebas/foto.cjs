// Fotografía las pantallas que escribe ui_test. Uso: node foto.cjs carpeta_json carpeta_UI carpeta_salida [parte/total]
const fs=require('fs'),path=require('path');const {chromium}=require(process.env.PW||'playwright');
const [,,J,UI,O,parte='0/1']=process.argv;const [K,N]=parte.split('/').map(Number);const FONDO={partida:'tilt',salto:'paris_4',pausa:'paris_4',meta:'paris_5',duelo:'duelo',amigos:'duelo'};
(async()=>{fs.mkdirSync(O,{recursive:true});const b=await chromium.launch(),p=await b.newPage();
const d=f=>'data:'+(f.endsWith('ttf')?'font/ttf':f.endsWith('jpg')?'image/jpeg':'image/png')+';base64,'+fs.readFileSync(f).toString('base64');
const imgs={};for(const f of fs.readdirSync(UI))if(f.endsWith('.png'))imgs[f.slice(0,-4)]=d(path.join(UI,f));else if(/^[a-z]{2}$/.test(f))for(const g of fs.readdirSync(path.join(UI,f)))imgs[f+'/'+g.slice(0,-4)]=d(path.join(UI,f,g));
const B=process.env.FONDOS;if(B)for(const f of ['tilt','paris_4','paris_5','duelo','menu'])imgs['#'+f]=d(path.join(B,f+'.jpg'));
const T=fs.readFileSync(path.join(UI,'Textos/textos.tsv'),'utf8').trim().split(/\r?\n/).map(l=>l.split('\t')),FUENTES=[];
T[0].slice(1,-1).forEach((l,k)=>['LetraTitulo','LetraNegrita','LetraTexto'].forEach((n,i)=>FUENTES.push([l+i,d(path.join(UI,'Fonts',T.find(r=>r[0]===n)[k+1]))])));
await p.setContent('<canvas id=c></canvas>');
await p.evaluate(async([imgs,fonts])=>{window.I={};for(const k in imgs){const i=new Image();i.src=imgs[k];await i.decode();I[k]=i}for(const[n,u]of fonts){const f=new FontFace('f'+n,`url(${u})`);await f.load();document.fonts.add(f)}},[imgs,FUENTES]);;
for(const f of fs.readdirSync(J).filter(f=>f.endsWith('.json')).filter((f,i)=>i%N===K)){const s=JSON.parse(fs.readFileSync(path.join(J,f))),k=Object.keys(FONDO).find(k=>f.replace(/^(largo|ancho|alto|hoy|enlargo|cjk|(alto)?[a-z]{2})_/,'').startsWith(k));
const r=await p.evaluate(([s,bg,n,L])=>{const c=document.getElementById('c');c.width=s.w;c.height=s.h;const g=c.getContext('2d'),lost=[];const B=I['#'+bg];g.fillStyle='#444';g.fillRect(0,0,s.w,s.h);if(B){const e=Math.max(s.w/B.width,s.h/B.height);g.drawImage(B,(s.w-B.width*e)/2,(s.h-B.height*e)/2,B.width*e,B.height*e)}
// en la carrera, un fondo por vista
if(n>1)for(let v=0;v<(n==3?4:n);v++){const x=v%2*s.w/2,y=n>2&&v>1?s.h/2:0,w=s.w/2,h=n>2?s.h/2:s.h,F=I['#'+['paris_4','tilt','paris_5','paris_4'][v]],e=Math.max(w/F.width,h/F.height);g.save();g.beginPath();g.rect(x,y,w,h);g.clip();g.drawImage(F,x+(w-F.width*e)/2,y+(h-F.height*e)/2,F.width*e,F.height*e);g.restore()}
const col=(c,a)=>`rgba(${c>>16&255},${c>>8&255},${c&255},${a})`;
// se pinta por capas, como Slate: si el reparto en capas estuviera mal, se vería
s.c.map((c,i)=>[c,i]).sort((a,b)=>a[0].l-b[0].l||a[1]-b[1]).forEach(([c])=>{g.save();if(c.g){g.translate(c.px,c.py);g.rotate(c.g*Math.PI/180);g.translate(-c.px,-c.py)}
if(c.k==0){g.fillStyle=col(c.c,c.a);g.beginPath();g.roundRect(c.x,c.y,c.w,c.h,c.r);g.fill()}
else if(c.k==1){if(!I[c.s])lost.push(c.s);else{g.globalAlpha=c.a;g.drawImage(I[c.s],c.x,c.y,c.w,c.h)}}
else if(c.k==2){g.font=c.z+'px f'+L+c.f;g.textBaseline='alphabetic';g.lineJoin='round';const m=g.measureText('x'),y=c.y+m.fontBoundingBoxAscent;if(c.o){g.strokeStyle=col(0x3b0f16,c.a);g.lineWidth=c.o*2;g.strokeText(c.s,c.x,y)}g.fillStyle=col(c.c,c.a);g.fillText(c.s,c.x,y)}
else{g.strokeStyle=col(c.c,c.a);g.lineWidth=c.t;g.lineJoin='round';g.beginPath();for(let i=0;i<c.p.length;i+=2)g[i?'lineTo':'moveTo'](c.p[i],c.p[i+1]);g.stroke()}g.restore()});return {lost,u:c.toDataURL('image/jpeg',.85)}},[s,k?FONDO[k]:'menu',B?Number((f.match(/(?<!sala_)carrera(\d)/)||[])[1]||0):0,(f.match(/^(?:alto)?(en|pt|ja|zh)_/)||[])[1]||'es']);
if(r.lost.length)console.log(f,'falta imagen',[...new Set(r.lost)].join(' '));fs.writeFileSync(path.join(O,f.replace('.json','.jpg')),Buffer.from(r.u.split(',')[1],'base64'))}
await b.close()})()
