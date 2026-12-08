'use strict';
var SIZE=8560, V9_SIZE=8412, V8_SIZE=8376, V7_SIZE=8260, V6_SIZE=8044, LEGACY_SIZE=7900, CHUNK=256;
function hash(bytes){var h=2166136261;for(var i=0;i<bytes.length;i++){h^=bytes[i];h=Math.imul(h,16777619);}return h>>>0;}
var alphabet='ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';
function encode(a){var s='';for(var i=0;i<a.length;i+=3){var n=(a[i]<<16)|((a[i+1]||0)<<8)|(a[i+2]||0);s+=alphabet[(n>>>18)&63]+alphabet[(n>>>12)&63]+(i+1<a.length?alphabet[(n>>>6)&63]:'=')+(i+2<a.length?alphabet[n&63]:'=');}return s;}
function decode(s){if(typeof s!=='string'||s.length%4||!/^[A-Za-z0-9+/]*={0,2}$/.test(s))throw Error('Invalid base64');var a=[];for(var i=0;i<s.length;i+=4){var n=(alphabet.indexOf(s[i])<<18)|(alphabet.indexOf(s[i+1])<<12)|((alphabet.indexOf(s[i+2])&63)<<6)|(alphabet.indexOf(s[i+3])&63);a.push((n>>>16)&255);if(s[i+2]!=='=')a.push((n>>>8)&255);if(s[i+3]!=='=')a.push(n&255);}return a;}
function wrap(a){return JSON.stringify({format:'pebble-groove',version:a[0],encoding:'base64',length:a.length,checksum:hash(a),song:encode(a)});}
function unwrap(json){var o=JSON.parse(json);var size=o.version===10?SIZE:o.version===9?V9_SIZE:o.version===8?V8_SIZE:o.version===7?V7_SIZE:o.version===6?V6_SIZE:o.version===5?LEGACY_SIZE:0;if(o.format!=='pebble-groove'||!size||o.encoding!=='base64'||o.length!==size)throw Error('Unsupported backup');var a=decode(o.song);if(a.length!==size||hash(a)!==(o.checksum>>>0)||a[0]!==o.version)throw Error('Backup checksum mismatch');return a;}
function Transfer(send,finished,schedule,unschedule){this.send=send;this.finished=finished;this.schedule=schedule||setTimeout;this.unschedule=unschedule||clearTimeout;this.active=false;this.timer=null;}
Transfer.prototype.clear=function(){if(this.timer!==null)this.unschedule(this.timer);this.timer=null;};
Transfer.prototype.arm=function(){var self=this;self.clear();self.timer=self.schedule(function(){self.timer=null;if(!self.active)return;if(!self.exporting||++self.retries>4){self.active=false;self.finished('Backup timed out');return;}self.send(self.pending);self.arm();},self.exporting?2500:30000);};
Transfer.prototype.issue=function(op){this.pending={1:op,2:this.session|0,3:this.offset};if(op===2){this.pending[4]=this.size;this.pending[5]=hash(this.bytes)|0;}if(op===3)this.pending[6]=this.bytes.slice(this.offset,this.offset+CHUNK);this.retries=0;this.send(this.pending);this.arm();};
Transfer.prototype.restore=function(json){if(this.active)throw Error('Transfer already in progress');this.bytes=unwrap(json);this.size=this.bytes.length;this.active=this.exporting=true;this.session=Date.now()>>>0;this.offset=0;this.issue(2);};
Transfer.prototype.ack=function(status){this.send({1:5,2:this.session|0,3:this.offset,7:status||0});};
Transfer.prototype.receive=function(m){var names=['','Op','Session','Offset','Length','Hash','Data','Status'],normalized={};for(var k=1;k<names.length;k++)normalized[k]=m[k]===undefined?m[names[k]]:m[k];m=normalized;var op=+m[1],sid=m[2]>>>0,off=+m[3]||0;
 if(op===2){if(this.active&&(this.exporting||sid!==this.session))return;if(+m[4]!==SIZE && +m[4]!==V9_SIZE && +m[4]!==V8_SIZE && +m[4]!==V7_SIZE && +m[4]!==V6_SIZE && +m[4]!==LEGACY_SIZE)return;if(!this.active){this.active=true;this.exporting=false;this.size=+m[4];this.session=sid;this.checksum=m[5]>>>0;this.offset=0;this.bytes=[];}this.ack();this.arm();return;}
 if(op===4&&!this.active&&sid===this.completed){this.session=sid;this.offset=this.size;this.ack();return;}
 if(!this.active||sid!==this.session)return;
 if(op===5&&this.exporting){if(+m[7]){this.clear();this.active=false;this.finished('Watch rejected restore');return;}var pending=+this.pending[1];if(pending===2&&off===0){this.issue(3);return;}if(pending===3){if(off!==Math.min(this.size,this.offset+CHUNK))return;this.offset=off;this.issue(off===this.size?4:3);return;}if(pending===4&&off===this.size){this.clear();this.active=false;this.finished('Backup restored');}return;}
 if(this.exporting)return;
 if(op===3){var a=m[6];if(!a||!a.length||a.length>CHUNK||off+a.length>this.size){this.ack(1);return;}if(off===this.offset){for(var i=0;i<a.length;i++){if(a[i]<0||a[i]>255||a[i]!==Math.floor(a[i])){this.ack(1);return;}this.bytes.push(a[i]);}this.offset+=a.length;}this.ack();this.arm();return;}
 if(op===4){this.clear();var ok=this.offset===this.size&&hash(this.bytes)===this.checksum;this.active=false;if(ok){this.completed=sid;this.finished('Backup saved on phone',wrap(this.bytes));}else this.finished('Invalid backup / discarded');this.ack(ok?0:1);}
};
module.exports={Transfer:Transfer,hash:hash,wrap:wrap,unwrap:unwrap,encode:encode,decode:decode,SIZE:SIZE,V9_SIZE:V9_SIZE,V8_SIZE:V8_SIZE,V7_SIZE:V7_SIZE,LEGACY_SIZE:LEGACY_SIZE};
