"use strict";
const sendProgress = self.sendProgress = (value, label) => postMessage({value,label});
const resource = async name => {
  const response = await fetch(name);
  if (!response.ok) throw Error('Could not load '+name+'. Reload the page and try again.');
  return new Uint8Array(await response.arrayBuffer());
};
self.renderShape = svg => {
  const obj = new resvg.Resvg(svg, {font:{loadSystemFonts:false}});
  let output;
  try {
    output = obj.render();
    return output.asPng().slice();
  } finally {
    output?.free();
    obj.free();
  }
};
function status(s) {
  if (s.startsWith('Textures:')) {
    const n = Number(s.split(' ')[1]);
    sendProgress(23+Math.round(n/3500*45),'Packing textures · '+n.toLocaleString('en-US'));
  } else if(s.startsWith('Decor ')) sendProgress(28,'Building character animations');
  else if(s==='Audio') sendProgress(70,'Packing sound and music');
  else if(s==='Blend') sendProgress(76,'Preparing mixing frames');
  else if(s==='Intro') sendProgress(83,'Rendering intro panels');
}

async function audio(fs) {
  const folder = "Papa's Freezeria/sounds/";
  const decoder = new self["mpg123-decoder"].MPEGDecoder();
  await decoder.ready;
  try {
    for(const filename of fs.readdir(folder)) {
      if(!/^\d+_.*\.mp3$/.test(filename)) continue;
      const {channelData,samplesDecoded,sampleRate} = decoder.decode(fs.readFile(folder+filename));
      if(!samplesDecoded || !sampleRate) throw Error('Could not decode '+filename);
      const step=sampleRate/11025;
      const pcm=new Int16Array(Math.ceil(samplesDecoded/step));
      for(let i=0;i<pcm.length;i++){
        const start=Math.floor(i*step), stop=Math.min(samplesDecoded,Math.max(start+1,Math.floor((i+1)*step)));
        let sum=0;
        for(const ch of channelData) for(let j=start;j<stop;j++) sum+=ch[j];
        pcm[i]=Math.max(-32768,Math.min(32767,Math.round(sum*32768/((stop-start)*channelData.length))));
      }
      fs.writeFile('build/'+filename.split('_')[0]+'.pcm',new Uint8Array(pcm.buffer));
      await decoder.reset();
    }
  } finally { decoder.free(); }
}

self.onmessage = async ({data}) => {
  try {
    sendProgress(2,'Loading local build tools');
    importScripts('vendor/pyodide.js','vendor/index.min.js','vendor/mpg123-decoder.min.js');
    const indexURL = new URL('vendor/',self.location.href).href;
    const [py,tools,layout,engine] = await Promise.all([
      loadPyodide({indexURL,stdout:status}), resource('tools.zip'), resource('layout.json'),
      resource('engine.zip'), resvg.initWasm(await resource('vendor/index_bg.wasm'))
    ]);
    sendProgress(9,'Starting image and audio tools');
    await py.loadPackage(['numpy','pillow']);
    py.unpackArchive(tools,'zip');
    const fs=py.FS;
    fs.writeFile('layout.json',layout);
    fs.writeFile('engine.zip',engine);
    fs.mkdir('/input');
    fs.mount(fs.filesystems.WORKERFS,{blobs:data.files.map((data,i)=>({name:String(i),data}))},'/input');
    sendProgress(14,'Checking Flash export');
    py.globals.set('paths',data.paths?JSON.stringify(data.paths):'');
    py.runPython('import sys; sys.path.insert(0,"tools"); import browser; browser.prepare(paths or None)');
    sendProgress(20,'Decoding local audio');
    await audio(fs);
    sendProgress(23,'Packing Flash textures');
    py.runPython('browser.build_game()');
    const zip = fs.readFile('Freezeria-PSP.zip');
    postMessage({zip},[zip.buffer]);
  } catch (e) {
    const detail=String(e.message || e).trim();
    console.error(detail);
    let message=detail.split('\n').pop().replace(/^(ValueError|Error|BadZipFile): /,'');
    if(message.includes('StopIteration') || message.includes('AssertionError') || message.includes('IndexError'))
      message='A required asset or script is missing. Check that this is a full, unmodified export.';
    postMessage({error:message,detail});
  }
};
