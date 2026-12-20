// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Cyber Café
// Stereo PCM sink. The original mono-threaded WASM owns voice and UI state.
// Recycle four 256-frame buffers. This processor never loads a synth.
class Output extends AudioWorkletProcessor {
  constructor(){
    super();
    this.queue = [];
    this.offset = 0;
    this.port.onmessage = e => this.queue.push(e.data);
  }
  process(inputs,outputs){
    const [l,r] = outputs[0];
    for(let i=0;i<l.length;i++){
      if(!this.queue.length)break;
      const b=this.queue[0];
      l[i]=b[this.offset++]; r[i]=b[this.offset++];
      if(this.offset===b.length){
        this.queue.shift(); this.offset=0;
        this.port.postMessage(b,[b.buffer]);
      }
    }
    return true;
  }
}
registerProcessor("geno-output", Output);
