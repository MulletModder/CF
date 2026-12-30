// runs in a worker, so that the match goes on when the page is in the background
self.relays=[['broker.emqx.io','wss://broker.emqx.io:8084/mqtt'],['broker.hivemq.com','wss://broker.hivemq.com:8884/mqtt'],['test.mosquitto.org','wss://test.mosquitto.org:8081/mqtt']];
self.S={list:[null], // the "sockets" of compat.h
  make(){this.list.push({q:[],open:false,dead:false});return this.list.length-1;},
  find(h){return self.relays.findIndex(r=>r[0]===h)+1;},
  open(s,i){const k=this.list[s];if(k.ws)return;try{const w=k.ws=new WebSocket(self.relays[i-1][1],['mqtt']);w.binaryType='arraybuffer';w.onopen=()=>{k.open=true;};w.onclose=w.onerror=()=>{k.dead=true;};w.onmessage=e=>{k.q.push(new Uint8Array(e.data));};}catch(e){k.dead=true;}},
  send(s,b){const k=this.list[s];if(k.dead)return -2;if(!k.open)return -1;if(k.ws.bufferedAmount>20000)return -3;k.ws.send(b);return b.length;},
  recv(s,H,p,n){const k=this.list[s];if(!k.q.length)return k.dead?-2:-3;const d=k.q[0],m=Math.min(d.length,n);H.set(d.subarray(0,m),p);if(m<d.length)k.q[0]=d.subarray(m);else k.q.shift();return m;},
  close(s){const k=this.list[s];if(k&&k.ws)k.ws.close();this.list[s]={q:[],open:false,dead:true};}};
self.finished=()=>postMessage({done:1});
self.Module={print:t=>postMessage({line:t}),printErr:t=>postMessage({line:'! '+t}),onRuntimeInitialized:()=>postMessage({ready:1})};
onmessage=e=>{const d=e.data;if(d.relay)self.relays=self.relays.map(r=>[r[0],d.relay]);if(d.stop){self.stopit=1;return;}self.stopit=0;Module.ccall('go',null,['number','string'],[d.host?1:0,d.code||''],{async:true});};
