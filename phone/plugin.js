/* Native file access is isolated here; the watch does not need permissions. */
Pebble.registerConfigHandler(async function(message,respond){
 try{
  if(message.type==='import'){
   const file=await Pebble.fileSystem.getHandle(message.id);
   const selected=await file.getFile();if(selected.size>100000)throw Error('Backup file is too large');const text=await selected.text();
   if(text.length>100000)throw Error('Backup file is too large');
   respond({ok:true,json:text});
  }else if(message.type==='export'){
   if(typeof message.json!=='string'||message.json.length>100000)throw Error('Invalid backup');
   const dir=await Pebble.fileSystem.getHandle(message.id);
   const name='PebbleGroove-'+new Date().toISOString().replace(/[:.]/g,'-')+'.json';
   const file=await dir.getFileHandle(name,{create:true});const writer=await file.createWritable();
   await writer.write(message.json);await writer.close();respond({ok:true,name:name});
  }else respond({ok:false,error:'Unknown file request'});
 }catch(e){respond({ok:false,error:e.message||String(e)});}
});
