function pose(dt,t,camYaw,amigo){const s=sim;rig.position.set(s.x,s.y,s.z);rig.rotation.y=-s.yaw;leanG.rotation.z=-s.phi;const a=Math.abs(s.phi),hw=wheelG.userData.kind==='dona'?.2:wheelG.userData.kind==='queso'?HW:.15;leanG.position.y=hw*Math.sin(Math.min(a,1.5708));
  wheelG.rotation.x=-s.spin;const sq=s.charging?1-s.charge*.07:1;wheelG.scale.set(1+(1-sq)*.8,1,1);
  const o={run:s.v,back:s.v<-.35,lean:s.phi,dlean:s.dphi,lim:s.easy?1.02:.88,vy:s.ground?0:s.vy,ground:s.ground,jumped:!!s.jumped,speed:Math.hypot(s.vx,s.vz),hug:s.charging||(s.jumped&&!s.ground)?1:s.air>.25?.6:0,squeeze:s.charging,charge:s.charge,steer:s.yawR,
    beat:s.t*VD.pulso,cam:wrapA(s.yaw-(camYaw??camS.yaw)+Math.PI),look:0,lookW:0,vuela:false,rest:false,done:s.done,lejos:!!amigo};
  if(amigo){o.look=wrapA(Math.atan2(amigo.x-s.x,-(amigo.z-s.z))-s.yaw);o.lookW=.75*(1-sm(2.5,5,Math.hypot(amigo.x-s.x,amigo.z-s.z)))}
  if(flyM){const f=flyM;f.t=(f.t||0)+dt;if(!f.rest){f.vy-=GR*dt;mouse.position.x+=f.vx*dt;mouse.position.y+=f.vy*dt;mouse.position.z+=f.vz*dt;let g=s.support(mouse.position.x,mouse.position.z,mouse.position.y+.7);const qx=s.x+Math.cos(s.yaw)*R*s.side,qz=s.z+Math.sin(s.yaw)*R*s.side,enQ=a>1.2&&Math.hypot(mouse.position.x-qx,mouse.position.z-qz)<R+.04;if(enQ)g=Math.max(g,s.y+hw*2); // cae sobre el queso tumbado, no dentro
      if(f.vy<0&&g>-1e8&&mouse.position.y<=g){mouse.position.y=g;f.rest=true;if(enQ){f.qx=mouse.position.x-qx;f.qz=mouse.position.z-qz}SND.ev('thud');avisa(mouse,'golpe');burst(5,mouse.position.x,g+.05,mouse.position.z,{})}}
    if(f.rest&&f.qx!=null){mouse.position.x=s.x+Math.cos(s.yaw)*R*s.side+f.qx;mouse.position.z=s.z+Math.sin(s.yaw)*R*s.side+f.qz} // si el queso resbala, va encima
    mouse.rotation.set(0,0,0);Object.assign(o,{run:0,back:false,lean:0,dlean:0,vy:f.rest?0:f.vy,ground:!!f.rest,speed:0,hug:0,squeeze:false,charge:0,vuela:true,rest:!!f.rest,done:false,steer:0});poseMouse(mouse,o,dt);mouse.rotation.y=-s.yaw+Math.PI*.8;return}
  if(s.done){o.run=0;o.speed=0;o.hug=0}
  poseMouse(mouse,o,dt);mouse.position.y=R*2+mouse.vd.lift}
