(function(root){
 'use strict';
 function PhonePlayer(onState){this.onState=onState;this.playing=false;this.enabled=false;this.id=0;this.offset=256;this.phase=0;}
 PhonePlayer.prototype.enable=async function(){
  if(!this.context){var Audio=root.AudioContext||root.webkitAudioContext;if(!Audio)throw Error('Audio playback is unavailable in this browser');this.context=new Audio();this.gain=this.context.createGain();this.gain.connect(this.context.destination);this.node=this.context.createScriptProcessor(1024,0,1);var self=this;
   this.node.onaudioprocess=function(e){var out=e.outputBuffer.getChannelData(0);if(!self.playing){out.fill(0);return;}var ratio=16000/self.context.sampleRate;for(var i=0;i<out.length;i++){out[i]=(self.current+(self.next-self.current)*self.phase)/32768;self.phase+=ratio;while(self.phase>=1){self.current=self.next;self.next=self.sample();self.phase--;}}};this.node.connect(this.gain);
  }
  var resumed=this.context.resume();if(!this.module)this.module=await createGrooveDSP();await resumed;this.enabled=true;
 };
 PhonePlayer.prototype.load=function(json){var bytes=GrooveProtocol.unwrap(json),m=this.module,p=m._malloc(bytes.length);try{m.HEAPU8.set(bytes,p);if(!m._pg_load(p,bytes.length))throw Error('Song is not supported by this player');}finally{m._free(p);}this.hasSong=true;this.gain.gain.value=m._pg_volume()/100;};
 PhonePlayer.prototype.sample=function(){if(this.offset>=256){this.pointer=this.module._pg_render()>>1;this.offset=0;}return this.module.HEAP16[this.pointer+this.offset++];};
 PhonePlayer.prototype.start=function(id,solo){if(!this.enabled||!this.hasSong)throw Error('Enable phone audio and load a song first');this.module._pg_start(typeof solo==='number'?solo:-1);this.offset=256;this.phase=0;this.current=this.sample();this.next=this.sample();this.id=id||0;this.playing=true;this.onState(true,this.id);};
 PhonePlayer.prototype.stop=function(){var was=this.playing;this.playing=false;if(was)this.onState(false,this.id);};
 PhonePlayer.prototype.queue=function(pattern){if(this.playing)this.module._pg_queue(pattern);};
 PhonePlayer.prototype.scope=function(track){if(this.module)this.module._pg_scope_track(track);};
 root.PhonePlayer=PhonePlayer;
})(window);
