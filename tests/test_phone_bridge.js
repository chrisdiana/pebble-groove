'use strict';
const fs=require('fs'),vm=require('vm'),assert=require('assert'),protocol=require('../src/pkjs/protocol');
(async()=>{
 let handlers={},messages=[],values={},intervals=[];
 const context={require:()=>protocol,localStorage:{getItem:k=>values[k],setItem:(k,v)=>values[k]=v},console,setTimeout:()=>1,clearTimeout:()=>{},setInterval:f=>intervals.push(f),Date,Pebble:{addEventListener:(k,f)=>handlers[k]=f,sendAppMessage:(m,ok)=>{messages.push(m);if(ok)ok();},sendConfigMessage:()=>{}}};vm.runInNewContext(fs.readFileSync('src/pkjs/index.js','utf8'),context);
 const app=m=>handlers.appmessage({payload:m});const config=m=>{let r;handlers.configmessage({data:m,respond:v=>r=v});return r;};
 app({1:7,2:123,3:2,7:1});assert(messages.some(m=>m[1]===1));
 const bytes=Array.from(fs.readFileSync('tests/fixtures/song-v8.bin'));app({1:2,2:9,3:0,4:bytes.length,5:protocol.hash(bytes)});for(let i=0;i<bytes.length;i+=256)app({1:3,2:9,3:i,6:bytes.slice(i,i+256)});app({1:4,2:9,3:bytes.length});assert(config({type:'state'}).transport.play);
 app({1:9,2:123,3:3});assert.equal(config({type:'state'}).transport.pattern,3);
 config({type:'player-status',id:123,status:1});assert(messages.some(m=>m[1]===10&&m[7]===1));
 app({1:8,2:123});assert(!config({type:'state'}).transport.play);assert(!config({type:'restore',json:'invalid'}).ok);
 // A late old session must not affect the new transport.
 app({1:7,2:124,3:0,7:0});app({1:8,2:123});assert.equal(config({type:'state'}).transport.id,124);
 // Committed restores replace the cached snapshot only after the final ACK.
 handlers={};messages=[];values['groove-backup']=protocol.wrap(bytes);vm.runInNewContext(fs.readFileSync('src/pkjs/index.js','utf8'),context);
 const candidate=protocol.wrap(Array.from({length:protocol.SIZE},(_,i)=>i===0?10:i&255));assert(config({type:'restore',json:candidate}).ok);const sid=messages.at(-1)[2];app({1:5,2:sid,3:0});
 while(context.transfer.active){const pending=messages.at(-1);assert(pending[1]===3||pending[1]===4);app({1:5,2:sid,3:pending[1]===3?pending[3]+pending[6].length:protocol.SIZE});}
 assert.equal(config({type:'state'}).backup,candidate);
 let fileHandler,savedText='',filename='';
 const fileContext={Date,Error,Pebble:{registerConfigHandler:f=>fileHandler=f,fileSystem:{getHandle:async id=>{if(id==='file')return {getFile:async()=>({text:async()=>protocol.wrap(bytes)})};if(id==='folder')return {getFileHandle:async name=>{filename=name;return {createWritable:async()=>({write:async text=>savedText=text,close:async()=>{}})};}};throw Error('Permission revoked');}}}};
 vm.runInNewContext(fs.readFileSync('phone/plugin.js','utf8'),fileContext);
 async function file(m){let r;await fileHandler(m,v=>r=v);return r;}
 assert((await file({type:'import',id:'file'})).ok);assert((await file({type:'export',id:'folder',json:protocol.wrap(bytes)})).ok);assert(filename.endsWith('.json'));assert.equal(savedText,protocol.wrap(bytes));assert(!(await file({type:'import',id:'revoked'})).ok);
 console.log('PASS: phone snapshot/start/stop/pattern/session isolation and native backup file import/export/revoked permission');
})().catch(e=>{console.error(e);process.exitCode=1;});
