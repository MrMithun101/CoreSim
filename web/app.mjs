
const $ = id => document.getElementById(id);
const canvas = $('arena');
let sim, gl, stopped = false;
let muted=false, audioContext, particles=[], lastImpact=0, lastLost=false, flash=0;
const reducedMotion=matchMedia('(prefers-reduced-motion: reduce)').matches;
function sound(frequency=140,duration=.1){
  if(muted || !audioContext || audioContext.state!=='running')return;
  const oscillator=audioContext.createOscillator(),gain=audioContext.createGain();
  oscillator.connect(gain);gain.connect(audioContext.destination);
  oscillator.frequency.setValueAtTime(frequency,audioContext.currentTime);
  oscillator.frequency.exponentialRampToValueAtTime(45,audioContext.currentTime+duration);
  gain.gain.setValueAtTime(.045,audioContext.currentTime);
  gain.gain.exponentialRampToValueAtTime(.001,audioContext.currentTime+duration);
  oscillator.start();oscillator.stop(audioContext.currentTime+duration);
}
function enableAudio(){
  if(muted)return;
  try{audioContext??=new AudioContext();audioContext.resume().catch(()=>{});}catch{}
}
function burst(x,y,z,core=false){
  if(reducedMotion)return;
  for(let i=0;i<(core?32:12);i++)particles.push({x,y,z,vx:(Math.random()-.5)*5,vy:Math.random()*4,vz:(Math.random()-.5)*5,life:.65,core});
  particles=particles.slice(-96);flash=.09;
}
function fail(error) {
  stopped = true;
  $('controls').disabled = true;
  $('status').textContent = `Unable to run: ${error.message ?? error}. Reload to retry.`;
  console.error(error);
}
function shader(type, source) {
  const s = gl.createShader(type); gl.shaderSource(s, source); gl.compileShader(s);
  if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw Error(gl.getShaderInfoLog(s));
  return s;
}
function geometry(sphere) {
  const vertices = [];
  const add = (p,n) => vertices.push(...p,...n);
  if (!sphere) {
    for (let axis=0;axis<3;axis++) for (const sign of [-1,1]) {
      const n=[0,0,0]; n[axis]=sign;
      const corners=[[-1,-1],[1,-1],[1,1],[-1,1]].map(([u,v])=>{
        const p=[0,0,0];p[axis]=sign;p[(axis+1)%3]=u;p[(axis+2)%3]=v;return p;
      });
      for(const i of [0,1,2,0,2,3]) add(corners[i],n);
    }
  } else {
    const point=(a,b)=>[Math.sin(a)*Math.cos(b),Math.cos(a),Math.sin(a)*Math.sin(b)];
    for(let i=0;i<12;i++) for(let j=0;j<20;j++) {
      const points=[point(i*Math.PI/12,j*Math.PI/10),point((i+1)*Math.PI/12,j*Math.PI/10),point((i+1)*Math.PI/12,(j+1)*Math.PI/10),point(i*Math.PI/12,(j+1)*Math.PI/10)];
      for(const k of [0,1,2,0,2,3]) add(points[k],points[k]);
    }
  }
  const vao=gl.createVertexArray();gl.bindVertexArray(vao);
  const buffer=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,buffer);
  gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(vertices),gl.STATIC_DRAW);
  for(let i=0;i<2;i++){gl.enableVertexAttribArray(i);gl.vertexAttribPointer(i,3,gl.FLOAT,false,24,i*12);}
  return {vao,count:vertices.length/6};
}
let azimuth=-.68, elevation=.48, distance=23, pointer=null, hover=null, frameMs=0, physicsMs=0, frames=0, elapsed=0;
const identity=(x,y,z,sx,sy,sz)=>new Float32Array([sx,0,0,0,0,sy,0,0,0,0,sz,0,x,y,z,1]);
function resetCamera(){azimuth=-.68;elevation=.48;distance=23;}
function action(name,a=0,b=0,c=0){
  enableAudio();
  const error=sim.action(name,a,b,c);
  if(!error && name==='fire')sound(230,.12);
  if(!error && ['retry','swap','restart'].includes(name)){particles=[];flash=0;lastLost=false;lastImpact=sim.state().impact;}
  $('message').textContent=error;
  if(!error && (name==='swap'||name==='restart'||name==='retry')){resetCamera();$('yaw').value=0;$('elevation').value=8;$('speed').value=16;updateLabels();}
  hover=null;updateUI();
}
function updateLabels(){for(const id of ['yaw','elevation','speed']) $(id+'Value').textContent=$(id).value+(id==='speed'?' m/s':'°');}
function updateUI(){
  const s=sim.state(), phase=s.phase;
  $('build').hidden=phase!==0;$('aim').hidden=phase!==2;$('running').hidden=phase!==1&&phase!==3;$('result').hidden=phase!==4;
  $('phase').textContent=['Build a defense','Checking stability','Take your shot','Impact in progress','Round complete'][phase];
  $('turn').textContent=`Round ${s.round+1}/2 · Builder P${s.builder} · Attacker P${s.attacker}`;
  $('attack').disabled=s.blocks!==20;$('undo').disabled=!s.undo;
  $('hud').textContent=phase===0?`${s.blocks}/20 blocks · Protect the cyan core`:`${s.coreLost?'CORE DOWN':'CORE SAFE'} · ${s.shots}/3 shots used`;
  $('moment').hidden=!(s.coreLost&&phase===3);
  $('countdown').textContent=`${phase===1?'Settling':'Shot resolving'}: ${s.remaining.toFixed(1)} simulation seconds`;
  $('progress').max=phase===1?3:6;$('progress').value=s.remaining;
  if(s.message) $('message').textContent=s.message;
  if(phase===4){
    $('winner').textContent=s.round===0?`${s.coreLost?'Core down!':'Core defended!'} Player ${s.roundWinner} wins the round`:s.score1===s.score2?"Match tied — one point each":`Player ${s.score1>s.score2?1:2} wins the match!`;
    $('scores').textContent=`${s.coreLost?'Attacker knocked the core off.':'Builder survived all three shots.'} P1: ${s.score1} · P2: ${s.score2}. Rebuild retries this round and resets its point.`;
    $('next').textContent=s.round===0?'Swap roles':'Play again';
  }
  $('hint').textContent=hover?.reason || (phase===0?'Build around the core · Right-click removes · Drag to orbit':'Drag to orbit · Scroll to zoom');
}
try {
  gl=canvas.getContext('webgl2',{antialias:true,alpha:false});
  if(!gl) throw Error('WebGL 2 is unavailable in this browser');
  canvas.addEventListener('webglcontextlost',event=>{event.preventDefault();fail(Error('Graphics context lost'));});
  const program=gl.createProgram();
  gl.attachShader(program,shader(gl.VERTEX_SHADER,`#version 300 es
  layout(location=0) in vec3 position;layout(location=1) in vec3 normal;
  uniform mat4 vp,model;out vec3 n;
  void main(){gl_Position=vp*model*vec4(position,1);n=transpose(inverse(mat3(model)))*normal;}`));
  gl.attachShader(program,shader(gl.FRAGMENT_SHADER,`#version 300 es
  precision highp float;in vec3 n;uniform vec3 color;uniform float glow;out vec4 fragment;
  void main(){float light=.35+.65*max(dot(normalize(n),normalize(vec3(-.5,1,.6))),0.);fragment=vec4(color*mix(light,1.25,glow),1);}`));
  gl.linkProgram(program);if(!gl.getProgramParameter(program,gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  const locations=Object.fromEntries(['vp','model','color','glow'].map(n=>[n,gl.getUniformLocation(program,n)]));
  const meshes=[geometry(false),geometry(true)];gl.enable(gl.DEPTH_TEST);
  const {default:createCoreSim}=await import('./coresim.mjs');
  sim=await createCoreSim({onAbort:reason=>fail(Error(String(reason)))});
  if(stopped) throw Error('Simulation initialization failed');
  $('controls').disabled=false;$('status').textContent='Ready · C++ physics / WebAssembly';
  for(const button of document.querySelectorAll('[data-action]'))button.onclick=()=>action(button.dataset.action);
  $('fire').onclick=()=>action('fire',+$('yaw').value,+$('elevation').value,+$('speed').value);
  $('next').onclick=()=>action(sim.state().round===0?'swap':'restart');
  $('resetCamera').onclick=resetCamera;
  $('sound').onclick=()=>{muted=!muted;$('sound').textContent=muted?'Sound: muted':'Sound: on';$('sound').setAttribute('aria-pressed',String(muted));if(muted)audioContext?.suspend().catch(()=>{});else enableAudio();};
  for(const id of ['yaw','elevation','speed'])$(id).oninput=updateLabels;
  function pick(event){const r=canvas.getBoundingClientRect();return sim.pick((event.clientX-r.left)/r.width*2-1,1-(event.clientY-r.top)/r.height*2);}
  canvas.oncontextmenu=event=>event.preventDefault();
  canvas.onpointerdown=event=>{if(event.button!==0&&event.button!==2)return;pointer={id:event.pointerId,x:event.clientX,y:event.clientY,lastX:event.clientX,lastY:event.clientY,button:event.button,drag:false};canvas.setPointerCapture(event.pointerId);};
  canvas.onpointermove=event=>{
    if(pointer && pointer.id===event.pointerId){
      if(Math.hypot(event.clientX-pointer.x,event.clientY-pointer.y)>5)pointer.drag=true;
      if(pointer.drag){azimuth-=(event.clientX-pointer.lastX)*.008;elevation=Math.max(.15,Math.min(1.4,elevation+(event.clientY-pointer.lastY)*.008));}
      pointer.lastX=event.clientX;pointer.lastY=event.clientY;
    }
    hover=pointer?.drag?null:pick(event);
  };
  canvas.onpointerup=event=>{
    if(!pointer||event.pointerId!==pointer.id)return;
    const p=pick(event);
    if(!pointer.drag&&sim.state().phase===0&&p){
      if(pointer.button===2)action('remove',p.x,p.z);
      else if(p.valid)action('add',p.x,p.z);
      else $('message').textContent=p.reason;
    }
    pointer=null;canvas.releasePointerCapture(event.pointerId);
  };
  canvas.onpointercancel=()=>{pointer=null;hover=null;};
  canvas.onlostpointercapture=()=>{pointer=null;};
  canvas.onpointerleave=()=>{hover=null;};
  canvas.addEventListener('wheel',event=>{event.preventDefault();distance=Math.max(8,Math.min(40,distance+event.deltaY*.02));hover=null;},{passive:false});
  function draw(model,color,kind=0){gl.uniform1f(locations.glow,kind===2?1:0);kind=kind===2?0:kind;gl.uniformMatrix4fv(locations.model,false,model);gl.uniform3fv(locations.color,color);gl.bindVertexArray(meshes[kind].vao);gl.drawArrays(gl.TRIANGLES,0,meshes[kind].count);}
  let last=performance.now();
  document.addEventListener('visibilitychange',()=>{last=performance.now();pointer=null;hover=null;});
  function frame(now){
    if(stopped)return;
    try {
      const dt=Math.max(0,(now-last)/1000);last=now;
      const start=performance.now();if(!document.hidden)sim.tick(dt*(sim.state().coreLost && !reducedMotion ? .2 : 1));physicsMs+=performance.now()-start;
      const dpr=Math.min(devicePixelRatio||1,2),w=Math.max(1,Math.round(canvas.clientWidth*dpr)),h=Math.max(1,Math.round(canvas.clientHeight*dpr));
      if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h;hover=null;}
      gl.viewport(0,0,w,h);gl.clearColor(.055,.085,.12,1);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
      gl.uniformMatrix4fv(locations.vp,false,sim.camera(w/h,azimuth,elevation,distance));
      // Views into wasm memory are consumed before any further wasm allocation.
      const data=sim.instances();for(let i=0;i<data.length;i+=20)draw(data.subarray(i,i+16),data.subarray(i+16,i+19),data[i+19]);
      const s=sim.state();
      if(s.impact!==lastImpact){lastImpact=s.impact;burst(s.impactX,s.impactY,s.impactZ);sound();}
      if(s.coreLost&&!lastLost){burst(s.coreX,s.coreY,s.coreZ,true);sound(340,.4);}lastLost=s.coreLost;
      flash=Math.max(0,flash-dt);canvas.classList.toggle('impact',flash>0);
      for(const p of particles){p.life-=dt;p.x+=p.vx*dt;p.y+=p.vy*dt;p.z+=p.vz*dt;p.vy-=6*dt;const size=Math.max(.001,p.life*.07);draw(identity(p.x,p.y,p.z,size,size,size),p.core?[1,.3,.5]:[1,.8,.4],1);}
      particles=particles.filter(p=>p.life>0);
      // A floating beacon keeps the objective readable above the surrounding wall.
      if(!s.coreLost)for(let i=0;i<8;i++){const angle=i*Math.PI/4+(reducedMotion?0:now*.001);draw(identity(s.coreX+Math.cos(angle)*.65,s.coreY+1.3,s.coreZ+Math.sin(angle)*.65,.045,.045,.045),[.25,1,.9],1);}
      if(s.phase===0&&hover)draw(identity(hover.x*1.02,hover.height,hover.z*1.02,.51,.51,.51),hover.valid?[.25,.95,.68]:[1,.2,.25]);
      if(s.phase===2){
        const yaw=+$('yaw').value*Math.PI/180,elev=+$('elevation').value*Math.PI/180,speed=+$('speed').value;
        for(let i=0;i<20;i++){const t=i*.045;const y=1.5+speed*Math.sin(elev)*t-4.905*t*t;if(y<0)break;draw(identity(-9+speed*Math.cos(elev)*Math.cos(yaw)*t,y,speed*Math.cos(elev)*Math.sin(yaw)*t,.07,.07,.07),[.7,.95,.9],1);}
      }
      draw(identity(-9,.06,0,.65,.06,.65),[.7,.8,.9]);
      updateUI();frames++;elapsed+=dt;frameMs+=dt*1000;
      if(elapsed>=.5){$('metrics').textContent=`${(frames/elapsed).toFixed(0)} FPS · ${(frameMs/frames).toFixed(1)} ms/frame · ${(physicsMs/frames).toFixed(2)} ms physics · CPU single thread`;frames=0;elapsed=0;frameMs=0;physicsMs=0;}
      requestAnimationFrame(frame);
    }catch(error){fail(error);}
  }
  requestAnimationFrame(frame);
}catch(error){fail(error);}
