/* ---------- vida del ratón ----------
   Solo dibujo: lee la física y nunca la cambia. Igual, línea por línea, en RCCore/RCLife.cpp.
   Todo avanza con dt (nada al azar), así que una repetición se ve idéntica. Unidades: metros, radianes, segundos.
   Avisos (avisa): salto(carga) cae(golpe,phi) choque() cayo(tipo) golpe() vuelve() gesto(cuál,segundos) */
const GESTO={saluda:1,puno:2,triste:3,aplasta:4,aplaude:5,enojo:6};
const VD={paso:8,pasoV:4.5,oreja:[250,205],orejaC:7,cola:120,colaC:9,bufanda:130,bufandaC:8,aplaste:520,aplasteC:17,peligro0:.3,peligro1:.62,pulso:2.8};
const vidaNueva=()=>({T:0,ph:0,hug:0,turn:0,q:0,qv:0,ex:[0,0],exv:[0,0],eo:[0,0],eov:[0,0],tx:0,txv:0,ty:0,tyv:0,cx:Array(9).fill(0),cy:Array(9).fill(0),
  fx:[0,0],fxv:[0,0],fz:[0,0],fzv:[0,0],lx:[0,0,0,0,0,0],D:0,P:0,ac:0,vA:0,yA:0,casi:false,susto:0,pausa:0,al:0,alK:0,carga:0,calma:0,quieto:0,g:0,gt:0,gd:0,sac:0,li:0,fin:0,tipo:0,vuelo:0,roll:0,des:0,baila:0,lift:0});
const wrapA=a=>Math.atan2(Math.sin(a),Math.cos(a));
function avisa(m,n,a=0,b=0){const v=m.vd;
  if(n==='salto'){v.qv+=2.4+2.6*a;v.carga=a;v.al=0;for(let i=0;i<2;i++)v.eov[i]+=5+4*a;v.txv-=2*a}
  if(n==='cae'){v.qv-=Math.min(5.5,a*.55);for(let i=0;i<2;i++){v.eov[i]+=Math.min(13,a*1.3);v.exv[i]-=Math.min(8,a*.7)}v.txv+=Math.min(3,a*.25);
    const bien=Math.abs(b)<.14;if(a>3&&bien&&v.carga>=.85){v.alK=2;v.al=1}else if(a>6.5&&Math.abs(b)<.3){v.alK=1;v.al=1}v.carga=0}
  if(n==='choque'){v.susto=.5;v.pausa=1;v.qv-=2.5;for(let i=0;i<2;i++)v.eov[i]-=9}
  if(n==='cayo'){v.tipo=a%4;v.vuelo=0;v.roll=0;v.des=0;v.al=v.g=v.susto=0;v.casi=false;v.qv+=3}
  if(n==='golpe'){v.des=1e-6;v.qv-=6;for(let i=0;i<2;i++)v.eov[i]+=12}
  if(n==='vuelve'){v.sac=.6;v.li=.3;v.roll=0;v.des=0;v.qv+=2;v.al=0;v.casi=false;v.D=v.P=0}
  if(n==='gesto'){v.g=a;v.gt=0;v.gd=b;if(a===4){v.q=-.5;v.qv=0}}}
/* o: run lean lim vy ground jumped speed hug squeeze charge steer back; beat = pulsos del vals (hora de la simulación x 2,8);
   cam = giro para quedar de cara a la cámara; lejos = cámara fija y lejana, gestos más grandes; look, lookW = hacia dónde está el amigo más cercano; vuela, rest, done */
function poseMouse(m,o,dt){
  const v=m.vd,n=Math.max(1,Math.ceil(dt*120-1e-9)),d=dt/n;v.T+=dt;const T=v.T,lim=o.lim||1,libre=!o.vuela&&!o.done;
  /* --- qué está sintiendo --- */
  const pel=libre&&o.ground?sm(VD.peligro0,VD.peligro1,Math.abs(o.lean)/lim+.1*Math.max(0,o.dlean*Math.sign(o.lean))):0;
  v.D=damp(v.D,pel,pel>v.D?20:5,dt);const cayendo=libre&&!o.ground&&o.vy<(o.jumped?-10.5:-5);v.P=damp(v.P,cayendo?1:0,cayendo?14:10,dt);
  v.pausa=Math.max(0,v.pausa-dt);v.susto=Math.max(0,v.susto-dt);v.sac=Math.max(0,v.sac-dt);
  if(pel>.35&&v.pausa<=0&&libre){v.susto=.45;v.pausa=1.6;v.qv+=3;for(let i=0;i<2;i++)v.eov[i]-=11}
  if(v.D>.6)v.casi=true;if(v.casi&&v.D<.12&&libre&&o.ground){v.casi=false;if(!o.squeeze){v.al=1;v.alK=1}}
  const suave=libre&&o.ground&&!o.squeeze&&v.D<.15&&v.P<.05;v.calma=suave?v.calma+dt:0;v.quieto=suave&&Math.abs(o.run)<.3&&Math.abs(o.steer)<.15?v.quieto+dt:0;
  v.al=Math.max(0,v.al-dt/(v.alK===2?.85:1));if(v.g){v.gt+=dt;if(v.gt>=v.gd||o.vuela)v.g=0}
  v.fin=o.done?v.fin+dt:0;if(o.vuela)v.vuelo+=dt;if(v.des>0)v.des+=dt;
  if(dt>0){v.ac=damp(v.ac,clamp((o.run-v.vA)/dt,-14,14),9,dt);v.vA=o.run}
  // gestos: entran en .08 s y salen en .18 s; perder el equilibrio los apaga
  const G=k=>v.g===k?Math.min(1,v.gt/.08,(v.gd-v.gt)/.18)*(1-v.D):0,gs=G(1),gp=G(2),gt=G(3),ga=G(4),gc=G(5),ge=G(6);
  // quieto: a los 1,4 s se da vuelta, te saluda y luego baila el vals en el sitio
  const qc=v.quieto>1.4?(v.quieto-1.4)%9:-1,qs=qc>=0?sm(0,.25,qc)*(1-sm(2.4,2.8,qc)):0,qb=qc>=0?sm(2.6,3.2,qc)*(1-sm(8.4,9,qc)):0;
  const f1=o.done?1-sm(1,1.25,v.fin):0,f2=o.done?sm(1.05,1.3,v.fin):0;
  v.baila=damp(v.baila,f2>0?1:qb>0?qb:v.calma>1.5?.42:0,5,dt);const B=v.baila,pu=o.beat%3,vai=Math.sin(o.beat*TAU/6),uno=Math.pow(Math.max(0,Math.cos(pu*TAU/3)),2);
  const af=v.al>0&&!v.g?Math.min(1,v.al/.18,(1-v.al)/.1):0,a1=v.alK===1?af:0,a2=v.alK===2?af:0;
  /* --- pasos --- */
  v.hug=damp(v.hug,o.hug*(1-v.P),14,dt);const h=v.hug,s=1-h,R1=clamp(Math.abs(o.run)/6,0,1),an=sm(0,1.2,Math.abs(o.run)),p0=v.ph;v.ph+=o.run*VD.paso/(1+Math.abs(o.run)/VD.pasoV)*dt;const p=v.ph;
  if(Math.floor(p/Math.PI)!==Math.floor(p0/Math.PI)&&s>.5)for(let i=0;i<2;i++)v.eov[i]+=1.2+1.5*R1;
  /* --- resortes --- */
  const car=o.squeeze?o.charge:0,sad=gt,al=Math.max(v.susto>0?1:0,v.D,v.P),lat=o.steer*o.run;
  const eoT=clamp(o.vy*.07,-.3,.6)*(1-v.P)-.28*al+car*.5+(o.squeeze?.15:0)+sad*1.15+a1*.55-uno*.12*B+(v.sac>0?Math.sin(T*34)*.5:0),exT=R1*.38-clamp(v.ac*.03,-.3,.3)+car*.35+sad*.35+clamp(-o.vy*.02,0,.2);
  const tyT=Math.sin(T*(2.6+R1*5))*(.1+.05*R1)*(1-al)-o.lean*.26-o.steer*.05+vai*.16*B+(gp+f1+a2)*Math.sin(T*17)*.24+car*Math.sin(T*(13+9*car))*.1+al*Math.sin(T*44)*.035;
  const txT=-.16-car*.26+sad*.2+clamp(o.vy*.018,-.14,.12);
  const w=clamp(o.speed/7,0,1),sube=clamp(-o.vy*.13,-.12,1.7),fxT=-(.12+w*1.02+sube)+h*1.1*(1-w*.3)+(v.ac<0?clamp(-v.ac*.05,0,.5):0),fzT=clamp(-lat*.045,-.5,.5)-o.lean*.35+vai*.2*B;
  for(let j=0;j<n;j++){
    v.qv+=(VD.aplaste*(-.13*car-.42*ga*(v.gt<.32?1:0)-v.q)-VD.aplasteC*v.qv)*d;v.q=clamp(v.q+v.qv*d,-.55,.3);
    for(let i=0;i<2;i++){const k=VD.oreja[i],sd=(i?1:-1)*clamp(lat*.03,-.3,.3);v.eov[i]+=(k*(eoT-sd-v.eo[i])-VD.orejaC*v.eov[i])*d;v.eo[i]=clamp(v.eo[i]+v.eov[i]*d,-.36,1.5);v.exv[i]+=(k*(exT-v.ex[i])-VD.orejaC*v.exv[i])*d;v.ex[i]=clamp(v.ex[i]+v.exv[i]*d,-.7,1.2);
      const g=VD.bufanda*(i?1:.86);v.fxv[i]+=(g*(fxT-v.fx[i])-VD.bufandaC*v.fxv[i])*d;v.fx[i]+=v.fxv[i]*d;v.fzv[i]+=(g*(fzT-v.fz[i])-VD.bufandaC*v.fzv[i])*d;v.fz[i]+=v.fzv[i]*d;
      for(let q=0;q<3;q++){const c=i*3+q;v.lx[c]=damp(v.lx[c],q?v.lx[c-1]:v.fx[i],19,d)}}
    v.tyv+=(VD.cola*(tyT-v.ty)-VD.colaC*v.tyv)*d;v.ty+=v.tyv*d;v.txv+=(VD.cola*(txT-v.tx)-VD.colaC*v.txv)*d;v.tx+=v.txv*d;
    for(let i=0;i<9;i++){v.cx[i]=damp(v.cx[i],i?v.cx[i-1]:v.tx,34,d);v.cy[i]=damp(v.cy[i],i?v.cy[i-1]:v.ty,34,d)}}
  v.li=Math.max(0,v.li-dt*2.2);
  /* --- hacia dónde mira el cuerpo --- */
  let face=o.back?Math.PI:0;if(qs>.01||f1>0)face=o.cam*.86;if((gs>.2||gp>.2||gc>.2)&&o.speed<2)face=o.cam;if(ge>.2&&o.speed<2)face=-o.look;
  if(f2>.5){const c=(v.fin-1.05)%(COMP*5);if(c<COMP*4)v.turn+=TAU/(COMP*2)*dt;else v.turn+=wrapA(o.cam-v.turn)*(1-Math.exp(-12*dt))}else v.turn+=wrapA(face-v.turn)*(1-Math.exp(-9*dt));
  const rev=f2>.5&&(v.fin-1.05)%(COMP*5)>=COMP*4?sm(0,.25,(v.fin-1.05)%(COMP*5)-COMP*4)*(1-sm(.8,1.05,(v.fin-1.05)%(COMP*5)-COMP*4)):0; // reverencia
  m.rotation.y=v.turn;
  /* --- cuerpo --- */
  const q=v.q,hip=m.hip,bo=m.body,he=m.head,men=(gp+a2)*Math.abs(Math.sin(T*9)),tiembla=car>.9?Math.sin(T*70)*.012:0;
  hip.position.set(tiembla,lerp(.125+Math.abs(Math.sin(p))*.034*an,.075,h)+Math.max(0,-q)*-.1,lerp(0,.13,h));
  hip.rotation.set(0,Math.cos(p)*.16*an*s*(1-R1*.5)+car*Math.sin(T*(13+9*car))*.16,o.lean*.35*s+Math.sin(p)*.085*an*s*(1-R1*.45)+vai*.13*B*s);
  hip.scale.set(1-q*.55,1+q,1-q*.55);
  bo.rotation.set(lerp(-.06-R1*.17-v.ac*.016+sad*.12+a1*.1+rev*-.95+gc*-.1,-1.32,h),0,o.lean*.75*s+Math.sin(T*17)*.13*v.D*s+vai*.1*B*s);
  bo.scale.set(1+h*.08,(1-h*.05)*(1-a1*.07*Math.sin(Math.min(1,(1-v.al)*2)*Math.PI)),1-h*.12);
  const asoma=clamp(o.look,-1.25,1.25)*o.lookW*s*(1-v.D);
  he.rotation.set(lerp(.08+R1*.17+v.ac*.012,1.02-car*.22,h)+sad*.42-gp*.25-a2*.2-v.P*.35-uno*.07*B+(o.rest?Math.sin(T*3)*.12:0)+Math.max(0,-v.qv)*.012,
    -o.steer*.3*(1-Math.abs(o.lookW)*.5)-asoma+car*.5+(v.sac>0?Math.sin(T*30)*.6*Math.min(1,v.sac*3):0)+v.D*-Math.sign(o.lean)*.25,
    o.lean*.5*s-Math.sin(p)*.05*an*s+vai*-.2*B*s+gs*.22+qs*.2-a1*.16+(o.rest?Math.sin(T*2.3)*.25:0));
  /* --- patas, brazos, orejas y ojos --- */
  for(let i=0;i<2;i++){const k=i?1:-1,Q=p+(i?Math.PI:0),L=m.legs[i],A=m.arms[i],E=m.ears[i],Y=m.eyes[i],amp=an*(.52+.42*R1);
    const alza=v.D*(k*o.lean<0?1:0);  // la pata del lado que se levanta sale hacia fuera
    let lx=lerp(-Math.sin(Q)*amp,.35,h),lz=lerp(k*alza*(.95+Math.sin(T*19)*.25),k*1.05,h);lx=lerp(lx,Math.sin(T*24+i*Math.PI)*1.05,v.P);
    if(B>.3&&an<.3)lz+=k*Math.max(0,k*vai)*.5*B*s;
    L.rotation.set(lx,0,lz);L.position.y=lerp(.03+Math.max(0,Math.cos(Q))*.075*an+alza*.05,.02,h);
    let ax=lerp(Math.sin(Q)*(.3+.3*R1)*an,.55,h),az=lerp(.95+clamp(-k*o.lean*2.4,-.6,1.1)+Math.sin(T*9+i*2)*.13*Math.min(1,Math.abs(o.lean)*3)+vai*k*.3*B,.75+car*.12,h);
    const mz=(x,z,c)=>{ax=lerp(ax,x,c);az=lerp(az,z,c)};
    mz(Math.cos(T*22+i*2.5)*.7,1.6+Math.sin(T*22+i*2.5)*1.05,v.D*s);mz(.1,2.65+Math.sin(T*27+i*2)*.3,v.P);      // manotazos; caída al vacío
    if(i)mz(2.25,-.3+Math.sin((1-v.al)*Math.PI*2.2)*.35,a1);else mz(0,.25,a1);                                       // alivio: se seca la frente
    mz(0,i?2.75-Math.abs(Math.sin(T*9))*.5:.7,Math.max(a2,gp));mz(.1,i?2+Math.sin(T*13)*.5:.45,Math.max(gs,qs));   // puño arriba; saludo
    mz(.15,.12,sad);mz(1.3,-.36+Math.abs(Math.sin(T*15))*.42,gc);mz(0,1.55,ga);mz(i?.9+Math.sin(T*21)*.45:0,i?2.1:.5,ge); // pena; aplauso; aplastado; enojo
    mz(0,2.6+Math.sin(T*13+i)*.28,f1);mz(vai*.3,1.45+vai*k*.35,f2*(1-rev));mz(-.5,.75,rev);                            // meta: salta, baila y hace la reverencia
    A.rotation.set(ax,0,k*az);A.scale.set(1,1+(o.lejos?.7:.35)*Math.max(v.D*s,v.P,f1,i?Math.max(gs,gp,a2,qs,ge):0),1);
    E.rotation.set(-.12+v.ex[i],-k*.3,-k*(.38+v.eo[i]));E.scale.set(1,1+clamp(-v.eo[i]*.35,-.12,.1),1);
    const gr=1+.32*Math.max(v.susto>0?1:0,v.D,v.P,ge*.3),pest=(T*.31)%1<.03&&al<.1;
    Y.scale.set(gr,o.rest||ga>.3?.18:pest?.1:h>.5&&o.squeeze?.42-car*.24:a1>.3||a2>.3||gp>.3||rev>.3?.32:sad>.3?.6:gr,1)}
  /* --- boca y gotas --- */
  const boca=clamp(Math.max(v.D,v.P,v.susto>0?1:0,f1*.8,gp*.7,a2*.7,o.vuela&&!o.rest?1:0,ge*(.4+.4*Math.sin(T*16))),0,1);m.boca.visible=boca>.08;m.boca.scale.set(.6+.4*boca,Math.max(.05,boca),1);
  const got=Math.max(v.D,v.P*.8);for(let i=0;i<2;i++){const k=i?1:-1,u=(T*2.3+i*.5)%1,g=m.gotas[i];g.visible=got>.3;g.position.set(k*(.17+u*.3),.3+u*.42-u*u*.62,.02);const e=got*(1-u*.6);g.scale.set(e,e*1.35,e)}
  /* --- cola y bufanda --- */
  for(let i=0;i<9;i++){const k=m.tail[i];k.rotation.y=v.cy[i];k.rotation.x=lerp(i?v.cx[i]:lerp(.25,1.25,h)+v.cx[0]+.16,i?-.03+Math.sin(T*40+i)*.02:-.95+h*1.2,al*(1-v.P*.4))}
  for(let c=0;c<8;c++){const i=c%4,j=c>>2,K=m.flap[c][0],sd=j?1:-1,onda=Math.sin(T*(5+w*9)-i*.9+sd)*(.04+w*.16);K.rotation.x=i?clamp((v.lx[j*3+i-1]-(i>1?v.lx[j*3+i-2]:v.fx[j]))*.9,-.7,.7)-onda:v.fx[j]-onda;K.rotation.z=i?v.fz[j]*.25:sd*.14+v.fz[j]}
  /* --- alto sobre la rueda --- */
  v.lift=v.li+men*(o.lejos?.34:.13)+v.P*.16+f1*Math.abs(Math.sin(v.fin*Math.PI*3))*.34+f2*uno*.1*(1-rev)+(v.susto>.3&&libre?Math.sin((.45-Math.min(.45,v.susto))/.15*Math.PI)*.06:0);
  if(o.vuela)poseCaida(m,o,dt);
  m.stars.visible=!!o.rest||ga>.3;m.stars.rotation.y=T*3}
/* Cuatro caídas que se turnan: 0 maroma, 1 plancha de guata, 2 corre en el aire, 3 trompo que termina patas arriba.
   La trayectoria la pone quien llama y no cambia; aquí solo gira el cuerpo alrededor de su centro. */
function poseCaida(m,o,dt){const v=m.vd,T=v.T,r=!!o.rest,k=v.tipo,u=v.vuelo;let ax=0,ay=0;const br=(i,x,z)=>m.arms[i].rotation.set(x,0,(i?1:-1)*z),pa=(i,x,z)=>m.legs[i].rotation.set(x,0,(i?1:-1)*z);
  v.lift=0;
  if(k===0){if(!r)v.roll-=13*dt;else v.roll=damp(v.roll,Math.floor(v.roll/TAU+.5)*TAU,22,dt);ax=v.roll;for(let i=0;i<2;i++){if(!r){br(i,1.1,.2);pa(i,1.5,.15)}}}
  if(k===1){v.roll=damp(v.roll,r?-1.5:-1.25,r?30:7,dt);ax=v.roll;for(let i=0;i<2;i++){br(i,r?0:Math.sin(T*24+i*3)*.4,r?2.1:1.9+Math.sin(T*24+i*2)*.5);pa(i,r?-.1+Math.max(0,Math.sin(T*16+i*3))*-.5:Math.sin(T*22+i*3)*.5,.45)}}
  if(k===2){for(let i=0;i<2;i++)if(!r){br(i,Math.sin(T*30+i*Math.PI)*1.1,.5);pa(i,Math.sin(T*34+i*Math.PI)*1.25,.05)}ax=r?0:-.18}
  if(k===3){if(!r)v.roll+=16*dt;ay=r?v.roll*Math.exp(-6*v.des):v.roll;const c=r?1-Math.exp(-20*v.des):sm(.1,.6,u)*.5;ax=1.5*c;for(let i=0;i<2;i++){br(i,.2,1.55);pa(i,.6+Math.sin(T*17+i*Math.PI)*.45*(r?1:.3),.35)}}
  if(r&&(k===0||k===2))for(let i=0;i<2;i++){pa(i,1.35,.35);br(i,.2,.5+Math.sin(T*5+i*3)*.12)}
  // gira alrededor de un punto .22 m sobre la cadera; tumbado, ese punto baja hasta que el cuerpo toca el suelo
  const c=.22,ac=r&&(k===1||k===3)?1:0,py=lerp(.125+c,.2,ac*Math.min(1,v.des/.06)),ca=Math.cos(ax),sa=Math.sin(ax);
  m.hip.rotation.set(ax,ay,Math.sin(T*18)*.1*(r?0:1));m.hip.position.set(0,(r&&!ac?.07+c:py)-c*ca,-c*sa);m.body.rotation.set(-.06,0,r?Math.sin(T*2.5)*.09:0)}
const COMP=180/168; // un compás del vals, en segundos
