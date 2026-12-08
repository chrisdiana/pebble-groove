(function(){
 'use strict';
 var $=function(id){return document.getElementById(id);},latest='',revision=-1,state=null,ready=false,lastQueue=-1,loading=false,pluginReady=false;
 function message(text){$('status').textContent=text;}
 async function send(data){if(!window.Pebble||!Pebble.sendMessage)throw Error('Open PebbleGroove settings in the Pebble app');return Pebble.sendMessage('pkjs',data);}
 function fail(e){message(e.name==='AbortError'?'File selection cancelled':e.message||String(e));}
 var player=new PhonePlayer(function(playing,id){$('playerState').textContent=playing?'Playing on phone — keep this page open':'Stopped';$('stop').disabled=!playing;if(ready)send({type:'player-status',id:id,status:playing?1:0}).catch(fail);});
 async function update(next){
  if(loading)return;loading=true;
  try{
   state=next;if(next.status)message(next.status);
   if(next.backup&&next.revision!==revision){GrooveProtocol.unwrap(next.backup);latest=next.backup;revision=next.revision;$('exportText').value=latest;$('save').disabled=false;$('backupState').textContent='Backup snapshot ready — Get song to refresh';if(player.enabled)player.load(latest);}
   var t=next.transport;
   if(t&&t.play&&Date.now()-t.heartbeat>8000){t.play=false;message('Watch disconnected — phone playback stopped');}
   if(t&&player.enabled)player.module._pg_solo(t.solo);
   if(t&&t.play&&player.enabled&&latest){if(!player.playing||player.id!==t.id){player.load(latest);player.start(t.id,t.solo);lastQueue=t.pattern;}else if(t.pattern!==lastQueue){player.queue(t.pattern);lastQueue=t.pattern;}player.scope(t.track||0);}
   else if(t&&!t.play&&player.playing&&player.id===t.id)player.stop();
   $('play').disabled=!player.enabled||!latest;
  }catch(e){fail(e);}finally{loading=false;}
 }
 async function poll(){if(!ready)return;try{await update(await send({type:'state'}));}catch(e){fail(e);}}
 if(window.Pebble&&Pebble.addEventListener){
  Pebble.addEventListener('ready',function(e){if(e.target==='plugin')pluginReady=true;if(e.target==='pkjs'){ready=true;poll();}});
  Pebble.addEventListener('message',function(e){if(e.target==='pkjs'&&e.data)update(e.data);});
 }else message('Browser preview: import a song file to listen. Watch connection is available inside the Pebble app.');
 $('enableAudio').onclick=async function(){try{message('Starting audio…');await player.enable();if(latest)player.load(latest);$('enableAudio').textContent='Phone audio enabled';$('play').disabled=!latest;$('playerState').textContent='Ready — press Play on watch or below';message('Phone audio enabled. Keep this page open.');if(state)await update(state);}catch(e){console.error(e);message('Phone audio is unavailable here. Watch audio remains available.');}};
 $('play').onclick=function(){try{var t=state&&state.transport;player.start(t&&t.play?t.id:0,t&&t.play?t.solo:-1);}catch(e){fail(e);}};$('stop').onclick=function(){player.stop();};
 $('refresh').onclick=async function(){try{var r=await send({type:'backup'});message(r.ok?'Receiving song from watch…':r.error);}catch(e){fail(e);}};
 $('save').onclick=async function(){try{GrooveProtocol.unwrap(latest);if(window.Pebble&&Pebble.showDirectoryPicker){if(!pluginReady)throw Error('File service is starting; try again');var folder=await Pebble.showDirectoryPicker({mode:'readwrite'});var reply=await Pebble.sendMessage('plugin',{type:'export',id:folder.id,json:latest});if(!reply.ok)throw Error(reply.error);message('Saved '+reply.name);}else{var url=URL.createObjectURL(new Blob([latest],{type:'application/json'})),a=document.createElement('a');a.href=url;a.download='PebbleGroove-backup.json';a.click();setTimeout(function(){URL.revokeObjectURL(url);},1000);message('Backup file downloaded');}}catch(e){fail(e);}};
 async function restore(text){GrooveProtocol.unwrap(text);if(!ready){latest=text;$('exportText').value=text;$('save').disabled=false;$('backupState').textContent='Backup file loaded for browser playback';if(player.enabled){player.load(text);$('play').disabled=false;}message('Backup loaded');return;}var reply=await send({type:'restore',json:text});if(!reply.ok)throw Error(reply.error);message('Restoring song to watch…');}
 $('importNative').onclick=async function(){try{if(window.Pebble&&Pebble.showOpenFilePicker){if(!pluginReady)throw Error('File service is starting; try again');var files=await Pebble.showOpenFilePicker({types:[{accept:{'application/json':['.json']}}]});if(!files.length)return;var reply=await Pebble.sendMessage('plugin',{type:'import',id:files[0].id});if(!reply.ok)throw Error(reply.error);await restore(reply.json);}else $('fileInput').click();}catch(e){fail(e);}};
 $('fileInput').onchange=async function(){try{var file=this.files[0];if(file){if(file.size>100000)throw Error('Backup file is too large');await restore(await file.text());}}catch(e){fail(e);}this.value='';};
 $('restoreText').onclick=async function(){try{await restore($('importText').value);}catch(e){fail(e);}};
 setInterval(poll,1000);
 var ticks=0;setInterval(function(){if(!player.playing)return;var m=player.module;if(m._pg_finished()){player.stop();return;}var ptr=m._pg_scope(),pos=m._pg_scope_pos(),data=[],canvas=$('scope'),ctx=canvas.getContext('2d');ctx.clearRect(0,0,canvas.width,canvas.height);ctx.strokeStyle='#6fe9eb';ctx.beginPath();for(var i=0;i<64;i++){var v=m.HEAP8[ptr+((pos+i)&63)];data.push(v&255);var x=i*canvas.width/63,y=55-v*.4;if(!i)ctx.moveTo(x,y);else ctx.lineTo(x,y);}ctx.stroke();if(ready&&player.id&&++ticks%2===0)send({type:'position',id:player.id,step:m._pg_step(),pattern:m._pg_pattern(),scope:data}).catch(fail);},125);
 window.addEventListener('pagehide',function(){player.stop();});window.GroovePage={player:player,update:update,restore:restore};
})();
