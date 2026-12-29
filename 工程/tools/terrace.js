// Local photo viewer. Its source is the game's native panoramic camera.
// The eight buttons pick sight lines on one continuous sphere.
(() => {
'use strict';
const $=id=>document.getElementById(id), world=$('view'),body=document.body;
const $dialog=$('about'),shelf=$('scenes'),play=$('tour');
const pi=Math.PI,deg=pi/180;
const clamp=(x,a,b)=>Math.max(a,Math.min(x,b));
const wrap=x=>x-360*Math.floor((x+180)/360);
const noMotion=matchMedia('(prefers-reduced-motion: reduce)').matches;
const landmarks=[
    ['江南水乡',-110,-6.1,41.5],
    ['桂林山水',-69,-2.44,47],
    ['张家界',-23.8,3.42,49],
    ['西藏雪山',15.7,4.87,44],
    ['新疆草原',68.9,-2.9,39.1],
    ['敦煌大漠',112.9,-6.55,42],
    ['长城秋色',148.1,1.3,41.87],
    ['上海外滩',-156.89,5.43,52]
];
const home=['登顶',0,.36,55.2];
let yaw=home[1],pitch=home[2],vfov=home[3];
let started=false,renderer=null,glide=null,cruising=false,quietTimer=0;
let active=-2,frame=0,last=0,zoomTarget=vfov;
const keys=new Set(),touch=new Map();
const angle=()=>Math.min(126*deg,2*Math.atan(Math.tan(vfov*deg/2)*innerWidth/innerHeight));
function wake(){
    body.classList.remove('quiet');
    clearTimeout(quietTimer);
    quietTimer=setTimeout(()=>{
        if(!$dialog.open&&!touch.size&&!document.querySelector('button:hover')&&!document.querySelector('button:focus-visible')){
            body.classList.add('quiet');
        }
    },cruising?1800:4050);
}
function animate(){
    if(!frame&&started)frame=requestAnimationFrame(update);
}
function draw(){
    if(!started)return;
    pitch=clamp(pitch,-89.8,89.8);
    yaw=wrap(yaw);
    renderer.render(deg*pitch,deg*yaw,angle());
    let id=-1,d=18.5;
    if(Math.abs(pitch)<40){
        landmarks.forEach((p,i)=>{
            const a=Math.abs(wrap(yaw-p[1]));
            if(a<d){id=i;d=a;}
        });
    }
    if(active!==id){
        [...shelf.children].forEach((b,i)=>b.setAttribute('aria-current',String(i===id)));
        active=id;
    }
    world.dataset.pose=[yaw,pitch,vfov].map(v=>v.toFixed(3)).join(',');
}
function cruise(on){
    cruising=Boolean(on);
    play.setAttribute('aria-pressed',String(cruising));
    play.title=(cruising?'停止环视':'慢速环视')+'（空格）';
    if(on){glide=null;animate();}
    wake();
}
function interrupt(){
    cruise(false);
    glide=null;
}
function go(next){
    interrupt();
    const da=wrap(next[1]-yaw);
    const duration=noMotion?1:Math.min(2290,515+12.43*Math.abs(da));
    glide={start:performance.now(),duration,y:yaw,p:pitch,f:vfov,da,dp:next[2]-pitch,dz:next[3]-vfov};
    zoomTarget=next[3];
    animate();
}
function zoom(factor){
    interrupt();
    zoomTarget=clamp(zoomTarget*factor,21.8,78);
    animate();
}
function update(now){
    frame=0;
    const dt=Math.max(.001,Math.min(.046,(now-last)/1000));last=now;
    if(glide){
        const g=glide,t=clamp((now-g.start)/g.duration,0,1);
        const f=t*t*(3-2*t);
        yaw=g.y+g.da*f;pitch=g.p+g.dp*f;vfov=g.f+g.dz*f;
        if(t>=1)glide=null;
    }else{
        if(keys.size){
            yaw+=dt*((+keys.has('ArrowRight'))-(+keys.has('ArrowLeft')))*.501*vfov;
            pitch+=dt*((+keys.has('ArrowUp'))-(+keys.has('ArrowDown')))*.398*vfov;
        }
        if(cruising)yaw+=dt*7.2;
        vfov+=(zoomTarget-vfov)*(noMotion?1:1-Math.exp(-dt*13.8));
        if(Math.abs(zoomTarget-vfov)<.008)vfov=zoomTarget;
    }
    draw();
    if(cruising||keys.size||glide||vfov!==zoomTarget)animate();
}
function resize(){
    if(!started)return;
    renderer.resize();
    draw();
}
function fullscreen(){
    if(document.fullscreenElement)document.exitFullscreen().catch(()=>{});
    else if(body.requestFullscreen)body.requestFullscreen().catch(()=>{});
    else if(body.webkitRequestFullscreen)body.webkitRequestFullscreen();
    wake();
}
function info(){
    interrupt();keys.clear();$dialog.showModal();
}
landmarks.forEach((p,i)=>{
    let b=document.createElement('button');
    b.textContent=p[0];b.title='转向'+p[0]+'（'+(i+1)+'）';
    b.type='button';b.addEventListener('click',()=>go(p));shelf.appendChild(b);
});
$('brand').onclick=()=>go(home);
$('full').onclick=fullscreen;
if(!body.requestFullscreen&&!body.webkitRequestFullscreen)$('full').hidden=true;
play.onclick=()=>cruise(!cruising);
$('help').onclick=info;
$('close').onclick=()=>$dialog.close();
$('zoomIn').onclick=()=>zoom(.78);
$('zoomOut').onclick=()=>zoom(1/.78);
$dialog.onclose=()=>{world.focus({preventScroll:true});wake();};
$dialog.addEventListener('click',ev=>{
    const r=$dialog.getBoundingClientRect();
    if(ev.clientX<r.left||ev.clientX>r.right||ev.clientY<r.top||ev.clientY>r.bottom)$dialog.close();
});
function fingers(){
    const [p,q]=[...touch.values()];
    if(!p)return null;
    return q?[(p.x+q.x)/2,(p.y+q.y)/2,Math.hypot(p.x-q.x,p.y-q.y)]:[p.x,p.y,0];
}
world.addEventListener('pointerdown',e=>{
    if(e.button!==0)return;
    interrupt();world.focus({preventScroll:true});
    world.setPointerCapture(e.pointerId);world.classList.add('drag');
    touch.set(e.pointerId,{x:e.clientX,y:e.clientY});
    zoomTarget=vfov;
});
world.addEventListener('pointermove',e=>{
    if(!touch.has(e.pointerId))return;
    const p=fingers();touch.set(e.pointerId,{x:e.clientX,y:e.clientY});
    const q=fingers();
    const scale=2*Math.tan(angle()/2)/world.clientWidth;
    yaw-=Math.atan((q[0]-p[0])*scale)/deg;
    pitch+=Math.atan((q[1]-p[1])*scale)/deg;
    if(p[2]>5&&q[2]>5)vfov=zoomTarget=clamp(vfov*p[2]/q[2],21.8,78);
    animate();
});
function release(e){
    touch.delete(e.pointerId);
    if(!touch.size){
        world.classList.remove('drag');
        wake();
    }
}
['pointerup','pointercancel','lostpointercapture'].forEach(type=>world.addEventListener(type,release));
world.addEventListener('wheel',e=>{
    e.preventDefault();
    const delta=e.deltaY*(e.deltaMode===1?18:e.deltaMode===2?90:1);
    zoom(Math.exp(clamp(delta*.00159,-.3,.3)));
},{passive:false});
world.addEventListener('dblclick',fullscreen);
document.addEventListener('pointermove',wake,{passive:true});
window.addEventListener('resize',resize);
document.addEventListener('fullscreenchange',()=>{
    $('full').setAttribute('aria-pressed',String(!!document.fullscreenElement));
    resize();
});
window.addEventListener('blur',()=>{keys.clear();touch.clear();world.classList.remove('drag');});
document.addEventListener('visibilitychange',()=>{if(document.hidden)keys.clear();else resize();});
document.addEventListener('keydown',e=>{
    if(e.altKey||e.ctrlKey||e.metaKey||$dialog.open)return;
    wake();
    const k=e.key;
    if(k==='Tab'){body.classList.remove('clean');return;}
    if(k.startsWith('Arrow')){
        e.preventDefault();interrupt();keys.add(k);animate();return;
    }
    if(e.repeat)return;
    if(k===' '&&e.target.matches('button:focus-visible'))return;
    if(k===' ')cruise(!cruising);
    else if(k==='Home'||k==='0')go(home);
    else if(k.toLowerCase()==='h')body.classList.toggle('clean');
    else if(k.toLowerCase()==='f')fullscreen();
    else if(k.toLowerCase()==='i')info();
    else if(k==='+'||k==='=')zoom(.78);
    else if(k==='-'||k==='_')zoom(1/.78);
    else if(/^[1-8]$/.test(k))go(landmarks[Number(k)-1]);
    else return;
    e.preventDefault();
});
document.addEventListener('keyup',e=>{keys.delete(e.key);});
async function start(){
    if(matchMedia('(pointer:coarse)').matches)$('hint').textContent='滑动环顾　·　双指缩放　·　点选八景';
    const tag=$('photos'),data=JSON.parse(tag.textContent);
    tag.remove();
    let photos=await Promise.all(data.map(src=>new Promise((resolve,reject)=>{
        const photo=new Image();photo.onload=()=>resolve(photo);photo.onerror=reject;
        photo.src='data:image/jpeg;base64,'+src;
    })));
    data.length=0;
    const init=()=>{
        renderer=libpannellum.renderer(world);
        renderer.init(photos,'cubemap',false,2*pi,pi,0,()=>{
            started=true;
            world.dataset.mode=world.querySelector('.pnlm-world')?'css':'webgl';
            resize();
            body.classList.add('ready');
            wake();
            animate();
        },{backgroundColor:[.042,.067,.11]});
    };
    try{init();}
    catch(e){
        // Older hardware may only accept a 2048-pixel cube face.
        if(e.type!=='webgl error'&&e.type!=='webgl size error')throw e;
        if(renderer)renderer.destroy();
        const d=Math.min(e.maxWidth||2048,2048);
        photos=await Promise.all(photos.map(async img=>{
            const face=document.createElement('canvas'),g=face.getContext('2d');
            face.width=face.height=d;g.imageSmoothingQuality='high';
            g.drawImage(img,0,0,d,d);
            const small=new Image();small.src=face.toDataURL('image/jpeg',.94);
            await small.decode();return small;
        }));
        init();
    }
}
start().catch(e=>{
    console.error(e);
    $('progress').textContent='请用新版 Edge 或 Chrome 打开，或查看随附的全景原片。';
});
})();
