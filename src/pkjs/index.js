'use strict';
var protocol=require('./protocol'),backup=localStorage.getItem('groove-backup')||'',revision=1,statusText=localStorage.getItem('groove-status')||'Ready',transport=null,request=null,restoreCandidate=null,fetching=false,fetchTimer=null;
function state(){return {backup:backup,revision:revision,status:statusText,transport:transport};}
function push(){if(typeof Pebble.sendConfigMessage==='function')try{Pebble.sendConfigMessage(state());}catch(e){console.log(e.message);}}
function status(s){statusText=s;localStorage.setItem('groove-status',s);push();}
function send(m){Pebble.sendAppMessage(m,function(){},function(){status('Watch connection unavailable; try again');});}
var transfer=new protocol.Transfer(send,function(msg,json){fetching=false;if(fetchTimer){clearTimeout(fetchTimer);fetchTimer=null;}if(msg==='Backup restored'&&restoreCandidate){json=restoreCandidate;restoreCandidate=null;}else if(msg==='Watch rejected restore'||msg==='Backup timed out')restoreCandidate=null;if(json){backup=json;revision++;localStorage.setItem('groove-backup',json);if(request&&transport&&request.id===transport.id&&request.start)transport.play=true;request=null;}status(msg);});
function snapshot(r){if(transfer.active||fetching)return false;fetching=true;request=r||null;send({1:1});fetchTimer=setTimeout(function(){if(fetching&&!transfer.active){fetching=false;request=null;status('Watch did not answer; try Get song again');}},8000);return true;}
Pebble.addEventListener('appmessage',function(e){var m=e.payload,op=+(m.Op===undefined?m[1]:m.Op),id=+(m.Session===undefined?m[2]:m.Session),off=+(m.Offset===undefined?m[3]:m.Offset),value=+(m.Status===undefined?m[7]:m.Status);
 if(op===7){transport={id:id,play:false,pattern:off,solo:value-1,track:Math.max(0,Math.min(7,+(m.Length===undefined?m[4]:m.Length)||0)),heartbeat:Date.now()};if(!snapshot({id:id,start:true}))status('Wait for current backup transfer');else status('Open phone player and enable audio');return;}
 if(op===8){if(transport&&transport.id===id){transport.play=false;request=null;push();}return;}
 if(op===9){if(transport&&transport.id===id){transport.pattern=off;push();}return;}
 if(op===12){if(transport&&transport.id===id){transport.solo=value-1;snapshot({id:id,start:false});}return;}
 if(op===14){if(transport&&transport.id===id){transport.heartbeat=Date.now();transport.track=Math.max(0,Math.min(7,+(m.Length===undefined?m[4]:m.Length)||0));}return;}
 if(op===13){if(transport&&transport.id===id){transport.track=off;push();}return;}
 transfer.receive(m);
});
Pebble.addEventListener('configmessage',function(e){var m=e.data||{};try{
 if(m.type==='state'){e.respond(state());return;}
 if(m.type==='backup'){var started=snapshot(null);e.respond({ok:started,error:started?null:'Wait for the current transfer'});return;}
 if(m.type==='restore'){protocol.unwrap(m.json);if(transfer.active||fetching)throw Error('Wait for the current transfer');if(transport){transport.play=false;request=null;push();}restoreCandidate=m.json;transfer.restore(m.json);e.respond({ok:true});return;}
 if(m.type==='player-status'){if(transport&&transport.id===m.id){send({1:10,2:m.id,7:m.status});transport.started=!!m.status;transport.pageSeen=Date.now();if(!m.status){transport.play=false;request=null;}}e.respond({ok:true});return;}
 if(m.type==='position'){if(transport&&transport.id===m.id&&transport.play){transport.pageSeen=Date.now();send({1:11,2:m.id,3:m.step,4:m.pattern,6:m.scope});}e.respond({ok:true});return;}
 e.respond({ok:false,error:'Unknown request'});
 }catch(err){e.respond({ok:false,error:err.message});status(err.message);}
});

setInterval(function(){if(transport&&transport.started&&Date.now()-transport.pageSeen>5000){transport.play=transport.started=false;request=null;send({1:10,2:transport.id,7:0});status('Phone player closed — playback stopped');}},1000);
