import * as THREE from "three";
import { OrbitControls } from "three/addons/controls/OrbitControls.js";

const sceneRoot = document.getElementById("scene");
const scene = new THREE.Scene();
scene.background = new THREE.Color(0x030611);
scene.fog = new THREE.FogExp2(0x030611, 0.0008);

const camera = new THREE.PerspectiveCamera(48, innerWidth / innerHeight, 0.1, 1600);
camera.position.set(0, 95, 175);

const renderer = new THREE.WebGLRenderer({ antialias: true, powerPreference: "high-performance" });
renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
renderer.setSize(innerWidth, innerHeight);
renderer.outputColorSpace = THREE.SRGBColorSpace;
renderer.toneMapping = THREE.ACESFilmicToneMapping;
renderer.toneMappingExposure = 1.15;
sceneRoot.appendChild(renderer.domElement);

const controls = new OrbitControls(camera, renderer.domElement);
controls.enableDamping = true;
controls.dampingFactor = 0.045;
controls.minDistance = 18;
controls.maxDistance = 450;
controls.maxPolarAngle = Math.PI * 0.88;
controls.target.set(0, 0, 0);

scene.add(new THREE.AmbientLight(0x71809e, 0.45));
const sunLight = new THREE.PointLight(0xffd6a0, 3.3, 700, 1.25);
scene.add(sunLight);

// A small procedural canvas texture avoids a separate image-asset download.
function makeTexture(base, kind = "bands") {
  const canvas = document.createElement("canvas");
  canvas.width = 512; canvas.height = 256;
  const ctx = canvas.getContext("2d");
  ctx.fillStyle = base; ctx.fillRect(0, 0, 512, 256);
  if (kind === "bands") {
    for (let y = 0; y < 256; y += 4) {
      const wave = Math.sin(y * 0.12) * 12 + Math.sin(y * 0.035) * 18;
      ctx.fillStyle = `rgba(${Math.random() > .5 ? "255,220,170" : "30,20,20"},${0.04 + Math.random() * .12})`;
      ctx.fillRect(0, y, 512, 2 + Math.random() * 5);
      ctx.fillStyle = `rgba(255,255,255,${Math.random() * .08})`;
      ctx.fillRect(0, y + wave * .04, 512, 1);
    }
  } else {
    for (let i = 0; i < 1800; i++) {
      const x = Math.random() * 512, y = Math.random() * 256;
      const r = Math.random() * (kind === "crater" ? 3 : 1.6);
      ctx.fillStyle = `rgba(${Math.random() > .5 ? "255,255,255" : "0,0,0"},${Math.random() * .2})`;
      ctx.beginPath(); ctx.arc(x, y, r, 0, Math.PI * 2); ctx.fill();
    }
  }
  const tex = new THREE.CanvasTexture(canvas);
  tex.colorSpace = THREE.SRGBColorSpace;
  return tex;
}

const planetData = [
  { name:"Mercury", type:"TERRESTRIAL PLANET", color:0x9c9388, size:1.5, orbit:17, speed:.040, diameter:"4,879 km", day:"58.6 Earth days", year:"88 Earth days", moons:"0", symbol:"☿", desc:"The smallest planet and the closest to the Sun. Its heavily cratered surface resembles Earth's Moon.", texture:"crater" },
  { name:"Venus", type:"TERRESTRIAL PLANET", color:0xd9ad72, size:2.4, orbit:25, speed:.016, diameter:"12,104 km", day:"243 Earth days", year:"225 Earth days", moons:"0", symbol:"♀", desc:"A world wrapped in thick clouds. Venus has the hottest surface of any planet in our Solar System.", texture:"bands" },
  { name:"Earth", type:"TERRESTRIAL PLANET", color:0x398bd2, size:2.6, orbit:35, speed:.010, diameter:"12,742 km", day:"23h 56m", year:"365.25 days", moons:"1", symbol:"♁", desc:"Our home planet: a world of liquid water, a protective atmosphere, and the only known place to support life.", texture:"earth" },
  { name:"Mars", type:"TERRESTRIAL PLANET", color:0xc65c3b, size:2.0, orbit:46, speed:.008, diameter:"6,779 km", day:"24h 37m", year:"687 Earth days", moons:"2", symbol:"♂", desc:"The Red Planet has giant volcanoes, ancient river valleys, and is a major target for robotic and human exploration.", texture:"crater" },
  { name:"Jupiter", type:"GAS GIANT", color:0xc99c75, size:7.0, orbit:68, speed:.004, diameter:"139,820 km", day:"9h 56m", year:"11.86 Earth years", moons:"95 known", symbol:"♃", desc:"The largest planet. Jupiter's swirling atmosphere contains enormous storms, including the Great Red Spot.", texture:"bands" },
  { name:"Saturn", type:"GAS GIANT", color:0xd9c08e, size:5.8, orbit:91, speed:.0025, diameter:"116,460 km", day:"10h 42m", year:"29.45 Earth years", moons:"146 known", symbol:"♄", desc:"Saturn is famous for its spectacular rings, made mostly of countless pieces of ice and rock.", texture:"bands" },
  { name:"Uranus", type:"ICE GIANT", color:0x83c9d0, size:4.0, orbit:113, speed:.0018, diameter:"50,724 km", day:"17h 14m", year:"84 Earth years", moons:"28 known", symbol:"♅", desc:"An ice giant with a blue-green atmosphere. Uranus rotates on its side, giving it extreme seasons.", texture:"bands" },
  { name:"Neptune", type:"ICE GIANT", color:0x426be0, size:3.9, orbit:134, speed:.0012, diameter:"49,244 km", day:"16h 6m", year:"164.8 Earth years", moons:"16 known", symbol:"♆", desc:"A distant, deep-blue world with supersonic winds. Neptune was discovered through mathematical prediction.", texture:"bands" }
];

const objects = [];
const clickable = [];
const orbitLines = [];
const labels = [];
const sun = new THREE.Mesh(
  new THREE.SphereGeometry(8, 48, 48),
  new THREE.MeshBasicMaterial({ color:0xffbd59, map:makeTexture("#f5a43d","bands") })
);
sun.name = "Sun";
scene.add(sun);
clickable.push(sun);
const sunGlow = new THREE.Sprite(new THREE.SpriteMaterial({ map:glowTexture(), color:0xff9d3c, transparent:true, blending:THREE.AdditiveBlending, depthWrite:false }));
sunGlow.scale.set(38,38,1); scene.add(sunGlow);

function glowTexture() {
  const c=document.createElement("canvas"); c.width=c.height=128;
  const x=c.getContext("2d"), g=x.createRadialGradient(64,64,2,64,64,64);
  g.addColorStop(0,"rgba(255,190,90,.55)"); g.addColorStop(.25,"rgba(255,130,35,.2)"); g.addColorStop(1,"rgba(255,100,20,0)");
  x.fillStyle=g; x.fillRect(0,0,128,128);
  return new THREE.CanvasTexture(c);
}

function createLabel(text) {
  const canvas=document.createElement("canvas"); canvas.width=256; canvas.height=64;
  const ctx=canvas.getContext("2d"); ctx.font="600 25px Arial"; ctx.fillStyle="#e8edf7"; ctx.textAlign="center";
  ctx.shadowColor="#000"; ctx.shadowBlur=8; ctx.fillText(text,128,40);
  const sprite=new THREE.Sprite(new THREE.SpriteMaterial({map:new THREE.CanvasTexture(canvas),transparent:true,depthWrite:false}));
  sprite.scale.set(13,3.25,1); scene.add(sprite); labels.push(sprite); return sprite;
}

const starGeometry = new THREE.BufferGeometry();
const starPositions = [];
for(let i=0;i<2600;i++){
  const radius=250+Math.random()*550, theta=Math.random()*Math.PI*2, phi=Math.acos(2*Math.random()-1);
  starPositions.push(radius*Math.sin(phi)*Math.cos(theta),radius*Math.cos(phi),radius*Math.sin(phi)*Math.sin(theta));
}
starGeometry.setAttribute("position",new THREE.Float32BufferAttribute(starPositions,3));
scene.add(new THREE.Points(starGeometry,new THREE.PointsMaterial({color:0xb9c9ed,size:.85,sizeAttenuation:true,transparent:true,opacity:.8})));

const sunLabel=createLabel("SUN"); sunLabel.position.set(0,12,0);
for (const p of planetData) {
  const pivot = new THREE.Group(); scene.add(pivot);
  const mesh = new THREE.Mesh(
    new THREE.SphereGeometry(p.size, 40, 32),
    new THREE.MeshStandardMaterial({ color:p.color, map:makeTexture(p.name==="Earth"?"#2469a8":`#${p.color.toString(16).padStart(6,"0")}`,p.texture), roughness:.9, metalness:0 })
  );
  mesh.position.x=p.orbit; mesh.userData.planet=p; pivot.add(mesh);
  mesh.rotation.z = p.name==="Uranus" ? Math.PI/2 : .08;
  const orbitCurve=new THREE.EllipseCurve(0,0,p.orbit,p.orbit,0,Math.PI*2,false,0);
  const points=orbitCurve.getPoints(180).map(v=>new THREE.Vector3(v.x,0,v.y));
  const line=new THREE.LineLoop(new THREE.BufferGeometry().setFromPoints(points),new THREE.LineBasicMaterial({color:0x7b8ba8,transparent:true,opacity:.22}));
  scene.add(line); orbitLines.push(line);
  const label=createLabel(p.name.toUpperCase()); label.position.set(p.orbit,p.size+3,0);
  objects.push({data:p,pivot,mesh,label}); clickable.push(mesh);
  if(p.name==="Saturn"){
    const ring=new THREE.Mesh(new THREE.RingGeometry(p.size*1.35,p.size*2.15,80),new THREE.MeshStandardMaterial({color:0xc8b18a,side:THREE.DoubleSide,transparent:true,opacity:.72,roughness:1}));
    ring.rotation.x=-Math.PI/2.25; ring.position.copy(mesh.position); pivot.add(ring);
  }
  if(p.name==="Earth"){
    const moonPivot=new THREE.Group(); mesh.add(moonPivot);
    const moon=new THREE.Mesh(new THREE.SphereGeometry(.72,24,20),new THREE.MeshStandardMaterial({color:0xb6b7b5,map:makeTexture("#a7a7a4","crater")}));
    moon.position.set(5,0,0); moonPivot.add(moon); mesh.userData.moonPivot=moonPivot;
  }
}

const raycaster=new THREE.Raycaster(), pointer=new THREE.Vector2();
let selected=sun, paused=false, speed=1, elapsed=0, followTarget=null, dragging=false, pointerDown={x:0,y:0};
const panel=document.querySelector(".planet-panel");
const $=id=>document.getElementById(id);
async function getDataFromC(inputValue) {
  const response = await fetch("/run", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ input: inputValue })
  });
  const data = await response.json();
  console.log("Output from C:", data.output);
}

function showInfo(obj){
  selected=obj;
  const p=obj===sun?null:obj.userData.planet;
  $("planetSymbol").textContent=p?p.symbol:"☉";
  $("planetName").textContent=p?p.name:"The Sun";
  $("planetType").textContent=p?p.type:"G2V · YELLOW DWARF STAR";
  $("planetDescription").textContent=p?p.desc:"The star at the centre of our Solar System. Its gravity holds the system together and its energy makes life on Earth possible.";
  $("planetDiameter").textContent=p?p.diameter:"1,392,700 km";
  $("planetDay").textContent=p?p.day:"~25 Earth days";
  $("planetYear").textContent=p?p.year:"N/A";
  $("planetMoons").textContent=p?p.moons:"—";
  document.querySelectorAll(".planet-button").forEach(b=>b.classList.toggle("active",b.dataset.name===(p?p.name:"Sun")));
}
function selectByName(name){const obj=name==="Sun"?sun:objects.find(o=>o.data.name===name)?.mesh;if(obj){showInfo(obj);focus(obj);}}
function focus(obj){
  followTarget=obj;
  const world=new THREE.Vector3(); obj.getWorldPosition(world);
  const offset=new THREE.Vector3(0,Math.max(12,obj.geometry.parameters.radius*3),Math.max(24,obj.geometry.parameters.radius*5));
  controls.target.copy(world); camera.position.copy(world).add(offset); controls.update();
}
function createPlanetButtons(){
  const all=[{name:"Sun",color:"#ffbd59"},...planetData.map(p=>({name:p.name,color:`#${p.color.toString(16).padStart(6,"0")}`}))];
  all.forEach(item=>{const b=document.createElement("button");b.className="planet-button";b.dataset.name=item.name;b.innerHTML=`<span class="planet-dot" style="background:${item.color}"></span><span>${item.name}</span>`;b.addEventListener("click",()=>selectByName(item.name));$("planetButtons").appendChild(b);});
}
createPlanetButtons(); showInfo(sun);

renderer.domElement.addEventListener("pointerdown",e=>{pointerDown={x:e.clientX,y:e.clientY};dragging=false;});
renderer.domElement.addEventListener("pointermove",e=>{if(Math.hypot(e.clientX-pointerDown.x,e.clientY-pointerDown.y)>5)dragging=true;});
renderer.domElement.addEventListener("pointerup",e=>{
  if(dragging)return;
  const rect=renderer.domElement.getBoundingClientRect();
  pointer.x=((e.clientX-rect.left)/rect.width)*2-1;
  pointer.y=-((e.clientY-rect.top)/rect.height)*2+1;
  raycaster.setFromCamera(pointer,camera);
  const hit=raycaster.intersectObjects(clickable,false)[0];
  if(hit)showInfo(hit.object);
});

$("playPause").addEventListener("click",()=>{paused=!paused;$("playPause").textContent=paused?"▶":"Ⅱ";$("playPause").setAttribute("aria-label",paused?"Play simulation":"Pause simulation");});
$("speed").addEventListener("input",e=>{speed=Number(e.target.value);$("speedLabel").textContent=`${speed.toFixed(1)}× SPEED`;});
$("orbitToggle").addEventListener("change",e=>orbitLines.forEach(line=>line.visible=e.target.checked));
$("labelToggle").addEventListener("change",e=>{labels.forEach(label=>label.visible=e.target.checked);sunLabel.visible=e.target.checked;});
$("closePanel").addEventListener("click",()=>panel.classList.add("hidden"));
$("planetButtons").addEventListener("click",()=>panel.classList.remove("hidden"));
$("focusPlanet").addEventListener("click",()=>{panel.classList.remove("hidden");focus(selected);});
$("resetView").addEventListener("click",()=>{followTarget=null;camera.position.set(0,95,175);controls.target.set(0,0,0);controls.update();});

const clock=new THREE.Clock();
function animate(){
  requestAnimationFrame(animate);
  const delta=Math.min(clock.getDelta(),.05);
  if(!paused){
    elapsed+=delta*speed*8;
    sun.rotation.y+=delta*.08*speed;
    objects.forEach(o=>{
      o.pivot.rotation.y+=delta*o.data.speed*speed*8;
      o.mesh.rotation.y+=delta*.2*speed;
      if(o.mesh.userData.moonPivot)o.mesh.userData.moonPivot.rotation.y+=delta*1.2*speed;
    });
  }
  $("simTime").textContent=`Day ${String(Math.floor(elapsed)+1).padStart(3,"0")}`;
  if(followTarget){const pos=new THREE.Vector3();followTarget.getWorldPosition(pos);controls.target.lerp(pos,.08);}
  controls.update();renderer.render(scene,camera);
}
animate();
addEventListener("resize",()=>{camera.aspect=innerWidth/innerHeight;camera.updateProjectionMatrix();renderer.setSize(innerWidth,innerHeight);renderer.setPixelRatio(Math.min(devicePixelRatio,2));});
setTimeout(()=>$("loading").classList.add("done"),700);
