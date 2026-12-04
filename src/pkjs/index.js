'use strict';
var Clay=require('pebble-clay'),protocol=require('./protocol');
var config=[{type:'heading',defaultValue:'PebbleGroove backup'},
 {type:'text',defaultValue:'On the watch: Session → Backup → Send to phone. Then reopen these settings and copy the backup below to a file. It includes all four patterns, sounds, mixer settings, arrangement and user presets.'},
 {type:'textarea',messageKey:'EXPORT',label:'Latest backup (copy all)',attributes:{readonly:'readonly'}},
 {type:'textarea',messageKey:'IMPORT',label:'Paste backup to restore'},
 {type:'toggle',messageKey:'RESTORE',label:'Restore pasted backup on Save',defaultValue:false},
 {type:'text',messageKey:'RESULT',defaultValue:'No transfer yet.'},
 {type:'submit',defaultValue:'Save'}];
var clay=new Clay(config,null,{autoHandleEvents:false});
clay.registerComponent({name:'textarea',template:'<div class="component component-input"><label><span class="label">{{{label}}}</span><textarea data-manipulator-target rows="8" style="width:100%;font-family:monospace" {{each key: attributes}}{{key}}="{{this}}"{{/each}}></textarea></label></div>',manipulator:'val',defaults:{label:'',attributes:{}}});
function status(msg){console.log(msg);localStorage.setItem('groove-status',msg);}
var transfer=new protocol.Transfer(function(m){Pebble.sendAppMessage(m,function(){},function(){console.log('Backup message delivery failed; waiting for retry');});},function(msg,json){if(json)localStorage.setItem('groove-backup',json);status(msg);});
Pebble.addEventListener('appmessage',function(e){transfer.receive(e.payload);});
Pebble.addEventListener('showConfiguration',function(){clay.config[5].defaultValue=localStorage.getItem('groove-status')||'No transfer yet.';clay.setSettings({EXPORT:localStorage.getItem('groove-backup')||'',IMPORT:'',RESTORE:false,RESULT:localStorage.getItem('groove-status')||'No transfer yet.'});var url=clay.generateUrl();if(url.indexOf("data:")!==0){var html=decodeURIComponent(url.slice(url.indexOf("#")+1)).replace(/\${2,3}RETURN_TO\${2,3}/g,"pebblejs://close#");url=Clay.encodeDataUri(html);}Pebble.openURL(url);});
Pebble.addEventListener('webviewclosed',function(e){if(!e.response)return;try{var v=clay.getSettings(e.response,false);function value(k){return v[k]&&v[k].value;}if(value('RESTORE'))transfer.restore(value('IMPORT'));}catch(err){status('Restore error: '+err.message);}});
