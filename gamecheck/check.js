// Judges the output of check.cpp. In a browser it is a part of check.html, with node: node check.js folder-of-the-build game.nds...
'use strict';
const FLAGS={CHEATS:2,RESET:4,STATES:1<<16};
const LAYOUT=['low','itcm','high'];

function runLoader(module,size,readAt,flags,cardId)
{
  // one memory for all runs: a new one each time is too much for browsers
  const memory=runLoader.memory=runLoader.memory||new WebAssembly.Memory({initial:3072});
  // only what the loader uses: itcm, main memory, arm7, video memory, and the program itself
  const all=new Uint8Array(memory.buffer);
  for(const [from,to] of [[0x1000000,0x1010000],[0x2000000,0x3000000],[0x37f8000,0x3810000],[0x6000000,0x68a4000],[0xa000000,0xa800000]]) all.fill(0,from,to);
  const api={env:{memory,
    romSize:()=>size>>>0,
    romRead:(pos,target,n)=>{pos>>>=0;n=Math.min(n>>>0,Math.max(0,size-pos));if(n) new Uint8Array(memory.buffer).set(readAt(pos,n),target>>>0);return n;}
  }};
  const i=new WebAssembly.Instance(module,api);
  let p=i.exports.check(flags,cardId)>>>0,s='';
  const b=new Uint8Array(memory.buffer);
  while(b[p]) s+=String.fromCharCode(b[p++]);
  return JSON.parse(s);
}

// Problems of one start of the game
function judge(r,flags)
{
  const bad=[],note=[];
  if(r.error) return {bad:['not a DS game'],note};
  if(r.encrypted) {bad.push('encrypted dump, can not be checked');return {bad,note};}
  const low=r.dma4===0x2001000,itcm=r.dma4<0x2000000,states=flags&FLAGS.STATES;
  const X=v=>'0x'+v.toString(16);
  if(r.message) bad.push('loader stops with a message, code of arm7 is unknown');
  // parts in memory: [name, start, end]
  const parts=[['card driver',r.dma4,r.dma4end]];
  const moved=low&&r.end7>r.dma4end; //list is after the driver
  const top=r.entry7>=0x23ff000,movedUp=top&&r.end7>0x23ff880; //list has its own place
  if(movedUp) parts.push(['cheats',r.entry7,r.states?0x23ff7c0:0x23ff800],['list of changes',0x23ff880,r.end7]);
  else parts.push(moved?['list of changes',r.dma4end,r.end7]:['cheats and list of changes',r.entry7,r.end7]);
  if(top) parts.push(['system data',0x23ff800,0x23ff870]);
  if(itcm) parts.push(['itcm of the game',0x1000000,0x1000000+(r.itcm&0xffff)]);
  if(itcm&&r.states) parts.push(['save states of arm7',top?0x23ff7c0:0x23fefc0,top?0x23ff800:0x23ff000]);
  if(r.dma4<0x2000000&&!low) parts.push(['code of reset',0x1007c00,0x1008000]);
  if(r.states) parts.push(['save states',r.states,r.states+r.statesSize]);
  if(low) parts.push(['protection fix',0x2003c00,0x2003e00]);
  parts.push(['game',r.arm9,r.arm9end]);
  for(let a=0;a<parts.length;++a) for(let b=a+1;b<parts.length;++b)
    if(parts[a][1]<parts[b][2]&&parts[b][1]<parts[a][2]) bad.push(parts[a][0]+' and '+parts[b][0]+' overlap ('+X(Math.max(parts[a][1],parts[b][1]))+')');
  const limit=low?0x2004000:(top?0x23ffa80:0x23ff000);
  if(r.end7>limit) bad.push('list of changes is '+(r.end7-limit)+' bytes too long');
  if(r.n7>=r.max7||r.own9>=r.max9) bad.push('too many changes for the list');
  if(states&&!r.states) note.push(r.dma4?(r.hook&&r.hookISR&&r.hookId&&r.hookReset?'NO STATES: no place, list has '+(r.n7+r.n9)+' changes':'no states: code of the game is unknown'):'no states: no driver');
  if((flags&FLAGS.RESET)&&!r.list) note.push('changes are not put back after a reset of the game');
  if(r.id===0xfc2&&!r.hookId) bad.push('id of the card is different for arm9 and arm7');
  if(!r.reads) bad.push('reading of the card was not found');
  if(r.ready&&(r.id&0x20000000)) bad.push('waits for the card to be ready (Ace3DS+)');
  return {bad,note};
}

const RUNS=[['plain',0],['states',FLAGS.RESET|FLAGS.STATES],['cheats',FLAGS.RESET|FLAGS.CHEATS],['states+cheats',FLAGS.RESET|FLAGS.CHEATS|FLAGS.STATES]];
const CARDS=[['ace3dsp',0xffff00c2],['dstt',0xfc2]];

function checkGame(modules,size,readAt)
{
  const h=readAt(0,512),res={code:String.fromCharCode(...h.subarray(12,16)),rev:h[30],unit:h[18],bad:{},note:{},raw:{}};
  for(const [card,id] of CARDS) for(const [run,flags] of RUNS)
  {
    let r,j;
    try {r=runLoader(modules[card],size,readAt,flags,id);j=judge(r,flags);}
    catch(e) {r={};j={bad:['loader crashed: '+e.message],note:[]};}
    res.raw[card+' '+run]=r;
    for(const k of ['bad','note']) for(const t of j[k]) (res[k][t]=res[k][t]||[]).push(card+' '+run);
  }
  return res;
}

if(typeof module!=='undefined'&&typeof require!=='undefined'&&require.main===module)
{
  const fs=require('fs'),path=require('path'),[,,dir,...games]=process.argv,modules={};
  for(const [c] of CARDS) modules[c]=new WebAssembly.Module(fs.readFileSync(path.join(dir,c+'.wasm')));
  for(const g of games)
  {
    const f=fs.openSync(g,'r'),size=fs.fstatSync(f).size;
    // CODES="ABCD EFGH": other game codes for this game, to run code of the loader which is for one game only
    for(const code of (process.env.CODES||'').split(' '))
    {
    const r=checkGame(modules,size,(p,n)=>{const b=Buffer.alloc(n);fs.readSync(f,b,0,n,p);if(code&&p===0) b.write(code,12,'latin1');return b;});
    if(code&&!Object.keys(r.bad).length&&!Object.keys(r.note).length) continue;
    console.log(path.basename(g),r.code,'rev',r.rev,'unit',r.unit);
    for(const k of ['bad','note']) for(const t in r[k]) console.log('  '+(k==='bad'?'BAD ':'note'),t,'['+r[k][t].join(', ')+']');
    if(process.env.RAW) for(const k in r.raw) console.log('  ',k,JSON.stringify(r.raw[k],(a,b)=>typeof b==='number'&&b>4096?'0x'+b.toString(16):b));
    }
    fs.closeSync(f);
  }
}
