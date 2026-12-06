import { chromium } from 'playwright';
import { spawn } from 'node:child_process';
import { access, mkdir } from 'node:fs/promises';
import assert from 'node:assert/strict';
const port=8091;
const baseURL=process.env.ERIM_TEST_URL||`http://localhost:${port}`;
const server=process.env.ERIM_TEST_URL?null:spawn('python3',['-m','http.server',String(port),'--bind','127.0.0.1','--directory','dist'],{stdio:'ignore'});
let browser;
try {
 for(let i=0;i<50;i++){try{const r=await fetch(baseURL);if(r.ok)break;}catch{}await new Promise(r=>setTimeout(r,100));}
 const candidates=[process.env.PLAYWRIGHT_CHROMIUM_EXECUTABLE,`${process.env.HOME}/Library/Caches/ms-playwright/chromium-1187/chrome-mac/Chromium.app/Contents/MacOS/Chromium`].filter(Boolean);
 let executablePath;for(const candidate of candidates){try{await access(candidate);executablePath=candidate;break;}catch{}}
 browser=await chromium.launch({headless:true,executablePath});
 const context=await browser.newContext({viewport:{width:1440,height:900}});
 const page=await context.newPage();const errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.goto(baseURL);
 await page.waitForFunction(()=>window.Module?._game_stat&&document.querySelector('#play').disabled===false);
 await page.evaluate(()=>navigator.serviceWorker.ready);
 await page.waitForFunction(()=>!!navigator.serviceWorker.controller);
 await mkdir('.build',{recursive:true});await page.screenshot({path:'.build/menu.png'});
 assert.equal(await page.locator('#runtime').textContent(),'ENGINE ONLINE');
 await page.locator('#settings-open').click();await page.locator('#sensitivity').fill('1.4');await page.locator('#settings .close').click();
 assert.equal(await page.evaluate(()=>JSON.parse(localStorage.getItem('erim-settings')).sensitivity),1.4);
 await page.locator('#play').click();await page.waitForFunction(()=>Module._game_stat(5)===1);
 await page.keyboard.down('w');await page.waitForTimeout(350);await page.keyboard.up('w');
 await page.mouse.down();await page.waitForTimeout(300);await page.mouse.up();
 assert.ok(await page.evaluate(()=>Module._game_stat(1))<30,'shooting consumes ammunition');
 await page.keyboard.press('r');await page.waitForFunction(()=>Module._game_stat(1)===30,{},{timeout:5000});
 assert.equal(await page.evaluate(()=>Module._game_stat(1)),30,'reload completes');
 await page.screenshot({path:'.build/game.png'});
 await page.keyboard.press('Escape');await page.waitForFunction(()=>Module._game_stat(5)===0);
 const secs=await page.evaluate(()=>Module._game_stat(4));await page.waitForTimeout(250);assert.equal(await page.evaluate(()=>Module._game_stat(4)),secs);
 await page.setViewportSize({width:390,height:844});await page.screenshot({path:'.build/mobile.png'});
 const overflow=await page.evaluate(()=>document.querySelector('#play').getBoundingClientRect().right>innerWidth);assert.equal(overflow,false);
 await context.setOffline(true);await page.reload();await page.waitForFunction(()=>document.querySelector('#play').disabled===false);
 assert.equal(await page.locator('#runtime').textContent(),'ENGINE ONLINE','offline reload boots WASM');
 await context.setOffline(false);
 // A second engine mode uses the same map, with finite ammo and a wave countdown.
 await page.setViewportSize({width:1440,height:900});
 await page.locator('#mode-zombies').click();assert.equal(await page.locator('#match-mode').textContent(),'Survival');
 await page.screenshot({path:'.build/zombies-menu.png'});
 await page.locator('#play').click();await page.waitForFunction(()=>Module._game_stat(6)===1&&Module._game_stat(5)===1);
 assert.equal(await page.evaluate(()=>Module._game_stat(10)),150);
 await page.evaluate(()=>Module._game_action(0,1));await page.waitForTimeout(250);await page.evaluate(()=>Module._game_action(0,0));
 assert.ok(await page.evaluate(()=>Module._game_stat(1))<30);
 await page.keyboard.press('r');await page.waitForFunction(()=>Module._game_stat(1)===30,{},{timeout:5000});
 assert.ok(await page.evaluate(()=>Module._game_stat(10))<150,'zombie reload consumes reserves');
 await page.keyboard.press('Escape');await page.waitForFunction(()=>Module._game_stat(5)===0);
 const prep=await page.evaluate(()=>Module._game_stat(12));await page.waitForTimeout(250);assert.equal(await page.evaluate(()=>Module._game_stat(12)),prep);
 await page.locator('#play').click();await page.waitForFunction(()=>Module._game_stat(7)===1,{},{timeout:10000});
 assert.equal(await page.locator('#score-label').textContent(),'ZOMBIES LEFT');await page.screenshot({path:'.build/zombies.png'});
 await page.keyboard.press('Escape');await page.locator('#mode-ffa').click();await page.locator('#play').click();
 await page.waitForFunction(()=>Module._game_stat(6)===0&&Module._game_stat(5)===1);assert.equal(await page.locator('#ammo-reserve').textContent(),'∞');
 assert.deepEqual(errors,[]);
 const mobile=await browser.newContext({viewport:{width:844,height:390},isMobile:true,hasTouch:true});const touchPage=await mobile.newPage();await touchPage.goto(baseURL);await touchPage.waitForFunction(()=>document.querySelector('#play').disabled===false);await touchPage.locator('#play').tap();await touchPage.waitForFunction(()=>Module._game_stat(5)===1);assert.equal(await touchPage.locator('#touch-controls').isVisible(),true);await touchPage.locator('#touch-fire').tap();await touchPage.locator('#mobile-pause').tap();await touchPage.waitForFunction(()=>Module._game_stat(5)===0);await mobile.close();
 console.log('Browser tests passed: WASM boot, settings, movement, firing, reload, pause, responsive layout, offline WASM reload, zombie selection, finite ammo, wave start, mode switching, touch controls.');
} finally {await browser?.close();server?.kill();}
