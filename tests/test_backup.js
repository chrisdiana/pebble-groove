'use strict';
var assert=require('assert'),p=require('../src/pkjs/protocol');
var bytes=Array.from({length:p.SIZE},(_,i)=>i===0?13:(i*37)&255),json=p.wrap(bytes);
assert.deepStrictEqual(p.unwrap(json),bytes);var bad=JSON.parse(json);bad.checksum^=1;assert.throws(()=>p.unwrap(JSON.stringify(bad)));assert.throws(()=>p.unwrap('{}'));var legacy=Array.from({length:p.LEGACY_SIZE},(_,i)=>i===0?5:i&255);assert.deepStrictEqual(p.unwrap(p.wrap(legacy)),legacy);assert.throws(()=>p.decode('###='));
function pair(drop,input){input=input||json;var expected=p.unwrap(input);var queue=[],tasks=[],messages=[],got,now=0;
 function schedule(f,delay){tasks.push({f:f,at:now+delay});return tasks.length-1;}function cancel(id){tasks[id]=null;}
 var a=new p.Transfer(m=>queue.push([1,m]),(s,j)=>{messages.push(s);if(j)got=j;},schedule,cancel);
 var b=new p.Transfer(m=>queue.push([0,m]),(s,j)=>{messages.push(s);if(j)got=j;},schedule,cancel);
 a.restore(input);var seen=false,steps=0;
 while(a.active||b.active||queue.length){assert(++steps<1000);if(queue.length){var item=queue.shift();if(!seen&&drop&&drop(item[1])){seen=true;continue;}(item[0]?b:a).receive(item[1]);}
 else {var index=-1;tasks.forEach((v,i)=>{if(v&&(index<0||v.at<tasks[index].at))index=i;});assert(index>=0);var item=tasks[index];tasks[index]=null;now=item.at;item.f();}}
 assert.deepStrictEqual(p.unwrap(got),expected);assert(messages.includes('Backup restored'));return {a,b,queue};}
var named=new p.Transfer(m=>{assert.strictEqual(m[1],5);},()=>{},()=>0,()=>{});named.receive({Op:2,Session:42,Length:p.SIZE,Hash:0});assert(named.active);named.clear();
var v12=bytes.slice(0,p.V12_SIZE);v12[0]=12;pair(null,p.wrap(v12));var v11=bytes.slice(0,p.V12_SIZE);v11[0]=11;pair(null,p.wrap(v11));var v10=Array.from({length:p.V10_SIZE},(_,i)=>i===0?10:i&255);pair(null,p.wrap(v10));var v9=Array.from({length:p.V9_SIZE},(_,i)=>i===0?9:i&255);pair(null,p.wrap(v9));var v8=Array.from({length:p.V8_SIZE},(_,i)=>i===0?8:i&255);pair(null,p.wrap(v8));var v7=Array.from({length:p.V7_SIZE},(_,i)=>i===0?7:i&255);pair(null,p.wrap(v7));pair(null,p.wrap(legacy));pair();pair(m=>m[1]===5&&m[3]===256);pair(m=>m[1]===2);pair(m=>m[1]===5&&m[3]===p.SIZE);pair(m=>m[1]===4);
var result,tx=new p.Transfer(()=>{},s=>result=s,()=>0,()=>{});tx.receive({1:2,2:42,4:p.SIZE,5:p.hash(bytes)});tx.receive({1:3,2:42,3:0,6:bytes.slice(0,256)});tx.receive({1:4,2:42,3:p.SIZE});assert.strictEqual(result,'Invalid backup / discarded');
console.log('PASS: canonical backup JSON/checksum, 34-chunk round trip, lost BEGIN/DATA ACK/COMMIT retries, truncated import rejection');
