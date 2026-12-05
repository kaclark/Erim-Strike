'use strict';
const $=id=>document.getElementById(id),touch=matchMedia('(pointer:coarse)').matches;
let ready=false,wasPlaying=false,finished=false,installPrompt=null,bootTimeout;
let selectedMode=0,lastWave=0,bannerTimeout;
const ui=['menu','map-card','footer'];
let saved={};try{saved=JSON.parse(localStorage.getItem('erim-settings')||'{}');}catch{}
window.Module={canvas:$('canvas'),onRuntimeInitialized(){ready=true;clearTimeout(bootTimeout);$('runtime').textContent='ENGINE ONLINE';$('play').disabled=false;$('play-label').textContent='ENTER ARENA';$('load-note').textContent='Free to play. Ready for a little friendly fire?';Module._game_sensitivity(saved.sensitivity||1);selectMode(selectedMode);},printErr:console.warn,onAbort(error){window.engineError(String(error));}};
window.engineError=(detail='')=>{clearTimeout(bootTimeout);$('runtime').textContent='ENGINE UNAVAILABLE';$('play-label').textContent='BUILD REQUIRED';$('load-note').textContent=detail?'Engine could not start. Check the console and reload.':'Run npm run build to compile the SDL2 engine, then reload.';console.error('Engine load failed',detail);};
bootTimeout=setTimeout(()=>{if(!ready)window.engineError('Engine loading timed out');},45000);
function showGame(active){document.body.classList.toggle('in-game',active);for(const id of ui)$(id).hidden=active;$('hud').hidden=!active;$('touch-controls').hidden=!active||!touch;}
async function enter(restart=false){if(!ready)return;finished=false;showGame(true);$('settings').close();$('results').close();Module._game_mode(selectedMode);if(restart){lastWave=0;Module._game_restart();}else Module._game_start();$('canvas').focus();if(!touch){try{await $('canvas').requestPointerLock();}catch(error){console.warn('Pointer lock unavailable; drag to aim or use arrow keys.',error);}}}
function pause(){if(!ready)return;Module._game_pause();showGame(false);$('play-label').textContent='BACK TO THE ARENA';if(document.pointerLockElement)document.exitPointerLock();}
$('result-menu').onclick=()=>$('results').close();
$('play').onclick=()=>enter();$('again').onclick=()=>enter(true);$('mobile-pause').onclick=pause;
document.addEventListener('pointerlockchange',()=>{if(!document.pointerLockElement&&wasPlaying&&!touch&&!finished)pause();});
document.addEventListener('visibilitychange',()=>{if(document.hidden&&wasPlaying)pause();});
document.addEventListener('keydown',e=>{if(e.key==='Enter'&&!document.querySelector('dialog[open]')&&!wasPlaying){e.preventDefault();enter();}if(e.key==='Escape'&&wasPlaying)pause();if(wasPlaying&&['Space','ArrowUp','ArrowDown','ArrowLeft','ArrowRight'].includes(e.code))e.preventDefault();});
$('canvas').addEventListener('contextmenu',e=>e.preventDefault());
// Forward pointer-locked mouse motion to the engine; dragging is a fallback.
let dragging=false;$('canvas').addEventListener('pointerdown',()=>{dragging=true;});window.addEventListener('pointerup',()=>dragging=false);window.addEventListener('pointermove',e=>{if(ready&&wasPlaying&&(document.pointerLockElement||dragging)&&!touch)Module._game_look(e.movementX,e.movementY);});
function selectMode(mode){
 selectedMode=mode;lastWave=0;finished=false;
 if(ready)Module._game_mode(mode);
 $('mode-ffa').setAttribute('aria-pressed',String(!mode));$('mode-zombies').setAttribute('aria-pressed',String(!!mode));
 document.body.classList.toggle('zombies-selected',!!mode);
 $('match-mode').textContent=mode?'Survival':'Free for all';$('match-opponents').textContent=mode?'The undead':'5 bots';$('match-round').textContent=mode?'Endless waves':'3 minutes';
 $('mode-intro').innerHTML=mode?'The oil yard doesn’t stay dead.<br>Hold your ground. Survive another round.':'No downloads. No waiting rooms.<br>Just you, five rivals, and a whole lot of angles.';
 if(ready){$('play-label').textContent=mode?'SURVIVE THE HORDE':'ENTER ARENA';$('load-note').textContent=mode?'One life. Earn points. Watch your ammo.':'Free to play. Ready for a little friendly fire?';}
}
$('mode-ffa').onclick=()=>selectMode(0);$('mode-zombies').onclick=()=>selectMode(1);
$('ammo-buy').onclick=()=>{if(ready)Module._game_buy_ammo();$('canvas').focus();};
window.gameState=s=>{
 const zombie=!!s.mode;wasPlaying=!!s.active;
 $('hud-mode').textContent=zombie?(s.prep?'PREPARE FOR THE HORDE':'ZOMBIES'):'FREE FOR ALL';
 $('timer').textContent=zombie?(s.prep?`0:${String(s.prep).padStart(2,'0')}`:`ROUND ${s.round}`):`${Math.floor(s.secs/60)}:${String(s.secs%60).padStart(2,'0')}`;
 $('hud-map').textContent=zombie&&s.prep?`ROUND ${s.round+1} INCOMING`:'RUST / OIL YARD';
 $('score-label').textContent=zombie?'ZOMBIES LEFT':'ELIMINATIONS';
 $('kills').textContent=String(zombie?s.left:s.kills).padStart(2,'0');
 $('deaths').textContent=zombie?`${s.kills} eliminated`:`${s.deaths} ${s.deaths===1?'death':'deaths'}`;
 $('zombie-points').hidden=!zombie;$('points').textContent=s.points.toLocaleString();
 $('health').textContent=s.hp;$('health-fill').style.width=s.hp+'%';$('ammo').textContent=String(s.ammo).padStart(2,'0');
 $('ammo-reserve').textContent=zombie?s.reserve:'∞';$('reload-hint').textContent=s.reload?'RELOADING…':zombie&&s.ammo===0&&s.reserve===0?'OUT OF AMMO · FIND THE CACHE':'R   RELOAD';
 $('hitmarker').hidden=!s.hit;$('respawn').hidden=s.hp>0||zombie;$('fps').textContent=s.fps+' FPS';$('damage-overlay').hidden=!s.damage;
 $('ammo-buy').hidden=!zombie||!s.shop;$('ammo-buy').disabled=s.points<500||s.reserve>=210;
 const effects=[];if(s.instant)effects.push(`INSTA-KILL ${s.instant}s`);if(s.twice)effects.push(`DOUBLE POINTS ${s.twice}s`);
 if(s.notice===1)effects.unshift('MAX AMMO');$('buffs').textContent=effects.join(' · ');$('buffs').hidden=!zombie||!effects.length;
 if(zombie&&s.round>lastWave&&s.active){lastWave=s.round;$('wave-banner').textContent=`ROUND ${s.round}`;$('wave-banner').classList.add('visible');clearTimeout(bannerTimeout);bannerTimeout=setTimeout(()=>$('wave-banner').classList.remove('visible'),2500);}
 if(s.ended&&!s.active&&!finished){
  finished=true;if(document.pointerLockElement)document.exitPointerLock();showGame(false);
  let best=zombie?s.round:s.kills;const key=zombie?'erim-zombies-best':'erim-best';
  try{best=Math.max(best,Number(localStorage.getItem(key))||0);localStorage.setItem(key,best);}catch{}
  $('result-eyebrow').textContent=zombie?'GAME OVER':'ROUND COMPLETE';$('result-title').textContent=zombie?'The horde wins.':'Nice shooting.';
  $('result-copy').textContent=zombie?`Reached round ${s.round}. ${s.points.toLocaleString()} points remaining.`:'The oil yard will remember that.';
  $('result-kills').textContent=s.kills;$('result-deaths').textContent=zombie?s.round:s.deaths;$('best').textContent=best;
  $('result-secondary-label').textContent=zombie?'ROUND REACHED':'DEATHS';$('results').showModal();$('play-label').textContent=zombie?'SURVIVE AGAIN':'ENTER ARENA';
 }else if(!s.active&&document.body.classList.contains('in-game'))showGame(false);
};
$('settings-open').onclick=()=>{if(wasPlaying)pause();$('settings').showModal();};$('help-open').onclick=()=>$('help').showModal();document.querySelectorAll('dialog .close').forEach(b=>b.onclick=()=>b.closest('dialog').close());
$('sensitivity').value=saved.sensitivity||1;$('sensitivity-value').value=Number($('sensitivity').value).toFixed(1);$('sensitivity').oninput=e=>{const v=Number(e.target.value);$('sensitivity-value').value=v.toFixed(1);if(ready)Module._game_sensitivity(v);try{localStorage.setItem('erim-settings',JSON.stringify({sensitivity:v}));}catch{}};
$('fullscreen').onclick=async()=>{try{if(document.fullscreenElement)await document.exitFullscreen();else await document.documentElement.requestFullscreen();}catch{ $('fullscreen').textContent='Fullscreen is unavailable in this browser';}};
window.addEventListener('beforeinstallprompt',e=>{e.preventDefault();installPrompt=e;$('install').hidden=false;});$('install').onclick=async()=>{if(installPrompt){await installPrompt.prompt();installPrompt=null;$('install').hidden=true;}};window.addEventListener('appinstalled',()=>$('install').hidden=true);
if('serviceWorker' in navigator)window.addEventListener('load',()=>navigator.serviceWorker.register('sw.js').catch(console.warn));
function bindAction(id,action){const el=$(id);el.addEventListener('pointerdown',e=>{e.preventDefault();el.setPointerCapture(e.pointerId);if(ready)Module._game_action(action,1);});for(const event of ['pointerup','pointercancel','lostpointercapture'])el.addEventListener(event,()=>{if(ready)Module._game_action(action,0);});}
bindAction('touch-fire',0);bindAction('touch-reload',1);bindAction('touch-jump',2);
let stickId=null,stickStart;const stick=$('joystick');stick.addEventListener('pointerdown',e=>{stickId=e.pointerId;stickStart={x:e.clientX,y:e.clientY};stick.setPointerCapture(e.pointerId);e.preventDefault();});stick.addEventListener('pointermove',e=>{if(e.pointerId!==stickId)return;let x=(e.clientX-stickStart.x)/42,y=(e.clientY-stickStart.y)/42;const l=Math.hypot(x,y);if(l>1){x/=l;y/=l;}stick.firstElementChild.style.transform=`translate(${x*30}px,${y*30}px)`;if(ready)Module._game_move(x,y);});for(const event of ['pointerup','pointercancel','lostpointercapture'])stick.addEventListener(event,()=>{stickId=null;stick.firstElementChild.style.transform='';if(ready)Module._game_move(0,0);});
let lookId=null,lookPoint;const pad=$('look-pad');pad.addEventListener('pointerdown',e=>{lookId=e.pointerId;lookPoint={x:e.clientX,y:e.clientY};pad.setPointerCapture(e.pointerId);});pad.addEventListener('pointermove',e=>{if(e.pointerId===lookId){if(ready)Module._game_look((e.clientX-lookPoint.x)*1.5,(e.clientY-lookPoint.y)*1.5);lookPoint={x:e.clientX,y:e.clientY};}});for(const event of ['pointerup','pointercancel'])pad.addEventListener(event,()=>lookId=null);
