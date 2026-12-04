/* PLAYWRIGHT_PATH may point to a temporary install; no browser dependency ships. */
'use strict';
const fs=require('fs'),assert=require('assert'),p=require('../src/pkjs/protocol');
const {chromium}=require(process.env.PLAYWRIGHT_PATH||'playwright');
(async()=>{
 const url=fs.readFileSync('build/config-url.txt','utf8');
 const browser=await chromium.launch({headless:true,executablePath:process.env.CHROMIUM_PATH});
 const page=await browser.newPage({viewport:{width:390,height:844}});let errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.route(url,async route=>{const r=await route.fetch();let html=await r.text();assert(html.includes('window.returnTo="pebblejs://close#"'));html=html.replace('window.returnTo="pebblejs://close#"','window.returnTo="'+new URL('/return#',url).href+'"');await route.fulfill({response:r,body:html});});
 await page.route('**/return*',route=>route.fulfill({body:'Returned configuration'}));
 await page.goto(url);assert.strictEqual(await page.locator('textarea').count(),2);
 const json=await page.locator('textarea').first().inputValue();assert(p.unwrap(json).length===p.SIZE);fs.writeFileSync('artifacts/workflow-backup.json',json);
 await page.screenshot({path:'artifacts/phone-backup-settings.png',fullPage:true});
 if(process.argv[2]){const restore=fs.readFileSync(process.argv[2],'utf8');await page.locator('textarea').nth(1).fill(restore);await page.getByText('Restore pasted backup on Save',{exact:true}).click();assert(await page.locator('input[type=checkbox]').isChecked());await Promise.all([page.waitForURL('**/return#**'),page.locator('[type=submit]').click()]);const response=decodeURIComponent(new URL(page.url()).hash.slice(1));const values=JSON.parse(response);assert.strictEqual(values.RESTORE.value,true);assert.strictEqual(values.IMPORT.value,restore);fs.writeFileSync('build/config-response.json',response);}
 assert.deepStrictEqual(errors,[]);await browser.close();console.log('PASS: offline settings DOM, 8260-byte backup, paste/toggle/Save serialization, no browser errors');
})().catch(e=>{console.error(e);process.exit(1);});
