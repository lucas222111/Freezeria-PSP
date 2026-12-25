"use strict";
const $ = id => document.getElementById(id);
const required = ['buttons','fonts','images','scripts','shapes','sounds','sprites','texts'];
let selection=null, worker=null, downloadURL=null;
function stop(){
  worker?.terminate();
  worker=null;
  $('progress').hidden=$('cancel').hidden=true;
  $('change').hidden=!selection;
  $('build').disabled=!selection;
  $('build').hidden=false;
}
function reset(){
  selection=null;
  $('heading').textContent='Freezeria for PSP';
  stop();
  if(downloadURL) URL.revokeObjectURL(downloadURL);
  downloadURL=null;
  $('download').removeAttribute('href');
  $('download').hidden=$('selection').hidden=$('details').hidden=true;
  $('choose').hidden=$('pickers').hidden=false;
  $('message').textContent='';
  $('message').className='';
  $('archive').value=$('folder').value='';
}
function fail(message,detail=''){
  stop();
  $('message').className='error';
  $('message').textContent=message;
  $('details').hidden=!detail;
  $('details').querySelector('pre').textContent=detail;
}
function select(rows){
  reset();
  if(!rows.length) return fail('No files found. Choose a folder or ZIP export.');
  const zip=rows.length===1 && /\.zip$/i.test(rows[0][0]);
  if(!zip && rows.length===1) return fail('Choose the full decompiled folder or its ZIP. A single file won’t work.');
  const label=zip?rows[0][1].name:rows[0][0].split('/')[0];
  if(!zip){
    const suffix='scripts/_assets/assets.swf';
    const roots=rows.filter(([name])=>name.endsWith('/'+suffix));
    if(roots.length!==1) return fail('Choose one complete export folder containing '+suffix+'.');
    const base=roots[0][0].slice(0,-suffix.length);
    rows=rows.filter(([name])=>name.startsWith(base) && required.includes(name.slice(base.length).split('/')[0]));
    const folders=new Set(rows.map(([name])=>name.slice(base.length).split('/')[0]));
    const missing=required.filter(f=>!folders.has(f));
    if(missing.length) return fail('Missing folders: '+missing.join(', ')+'. Choose the parent folder of your export.');
  }
  const bytes=rows.reduce((total,[,f])=>total+f.size,0);
  if(bytes>1500*1024**2 || rows.length>65000) return fail('Choose one 1× export under 1,500 MB with fewer than 65,000 files.');
  if(!bytes) return fail('The selection is empty.');
  selection={files:rows.map(([,f])=>f),paths:zip?null:rows.map(([name,f])=>[name,f.size])};
  $('choose').hidden=$('pickers').hidden=true;
  $('change').hidden=false;
  $('selection').hidden=false;
  $('fileName').textContent=label;
  $('fileInfo').textContent=(zip?'ZIP archive':rows.length.toLocaleString()+' files')+' · '+(bytes/1048576).toFixed(1)+' MB';
  $('build').disabled=false;
}
$('change').onclick=reset;
$('pickZip').onclick=()=>$('archive').click();
$('pickFolder').onclick=()=>$('folder').click();
for(const input of [$('archive'),$('folder')]){
  input.onchange=()=>{if(input.files.length) select(Array.from(input.files,f=>[f.webkitRelativePath||f.name,f]))};
}
async function walk(entry,rows){
  if(entry.isFile){
    const file=await new Promise((ok,no)=>entry.file(ok,no));
    rows.push([entry.fullPath.slice(1),file]);
  } else {
    const reader=entry.createReader();
    while(true){
      const batch=await new Promise((ok,no)=>reader.readEntries(ok,no));
      if(!batch.length)break;
      for(let i=0;i<batch.length;i+=16)await Promise.all(batch.slice(i,i+16).map(e=>walk(e,rows)));
    }
  }
}
for(const event of ['dragover','drop'])window.addEventListener(event,e=>e.preventDefault());
$('drop').ondragover=()=>{if(!worker)$('drop').classList.add('over')};
$('drop').ondragleave=()=>$('drop').classList.remove('over');
$('drop').ondrop=async e=>{
  e.preventDefault();
  $('drop').classList.remove('over');
  if(worker)return;
  const entries=Array.from(e.dataTransfer.items || [],i=>i.webkitGetAsEntry?.()).filter(Boolean);
  if(!entries.some(e=>e.isDirectory))return select(Array.from(e.dataTransfer.files,f=>[f.name,f]));
  if(entries.length!==1)return fail('Drop just one parent folder.');
  reset();
  $('message').textContent='Reading folder…';
  const rows=[];
  try {await walk(entries[0],rows); select(rows)}
  catch {fail('Could not read that folder. Try the folder picker or use a ZIP.')}
};
function progress(value,label){
  $('progress').hidden=false;
  $('stage').textContent=label;
  $('percent').textContent=value+'%';
  $('progress').querySelector('progress').value=value;
}
$('cancel').onclick=()=>{stop();$('message').textContent='Build canceled. Your files are unchanged.'};
$('build').onclick=()=>{
  if(!selection || worker)return;
  $('message').textContent='';
  $('message').className='';
  $('details').hidden=$('build').hidden=$('change').hidden=true;
  $('cancel').hidden=false;
  progress(1,'Starting builder');
  try {
    const w=worker=new Worker('worker.js');
    w.onerror=e=>fail('The build stopped. Try a recent desktop browser or a smaller export.',e.message);
    w.onmessage=({data})=>{
      if(w!==worker)return;
      if(data.error)return fail(data.error,data.detail);
      if(!data.zip)return progress(data.value,data.label);
      stop();
      selection=null;
      $('build').hidden=true;
      $('heading').textContent='Package ready';
      $('fileName').textContent='Freezeria-PSP.zip';
      $('fileInfo').textContent='EBOOT.PBP · shop.dat · intro.dat';
      $('message').textContent='Your game files are ready to download.';
      downloadURL=URL.createObjectURL(new Blob([data.zip],{type:'application/zip'}));
      $('download').href=downloadURL;
      $('download').hidden=false;
      $('download').focus();
    };
    w.postMessage(selection);
  } catch(e) {
    fail('Could not start the builder. Try a desktop browser.',String(e));
  }
};
