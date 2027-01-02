// La hauteur vraiment entendue de chaque voix, preset par preset : la note de Compost, et ou le son de Humus met son energie.
//   node outils/hauteurs.js <dossier avec banc.js> <part/parts, ex. 0/1> [basse,melodie,...] [preset,preset]
// Rendu, separe par des tabulations : preset, voix, note la plus grave, mediane, la plus aigue (MIDI), octave la plus grave qui porte du son
// (a 15 dB pres), note entendue, puis l'energie en dB a -24, -12, 0, +12 et +24 demi-tons. Un son bref s'etale : lire aussi les energies.
const {Banc,fft}=require('./sonder.js');
const CAN={basse:1,accords:2,arpege:3,melodie:4,nappe:5,contrechant:6};const FS=48000,N=16384;
const H=Float64Array.from({length:N},(_,i)=>.5-.5*Math.cos(2*Math.PI*i/N));
(async()=>{
 const b=await Banc.ouvrir(process.argv[2]); const [p,q]=process.argv[3].split('/').map(Number);
 const vs=(process.argv[4]||'basse,accords,arpege,melodie,contrechant,nappe').split(','); const only=process.argv[5]?.split(',');
 const ids=b.cat.presets.map(x=>x.id.replace('banque-','')).filter(x=>!only||only.includes(x));
 for(let i=p;i<ids.length;i+=q){ b.poser(ids[i]);
  for(const v of vs){ const iv=b.voix.indexOf(v); if(iv<0){console.log('??',v,b.voix);return}
   b.c('banc_journal','string',1); const x=b.jouer(v,{},6); const j=b.c('banc_journal','string',0).split('\n');
   const ns=[]; for(const l of j){const m=l.match(/^(\S+) c(\d+) Note on (\S+) /); if(m&&+m[2]===CAN[v]){const k=m[3].match(/^([A-G]#?)(-?\d+)$/); ns.push(['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'].indexOf(k[1])+12*(+k[2]+2));}}
   if(!ns.length){console.log([ids[i],v,'-'].join('\t'));continue}
   ns.sort((a,c)=>a-c); const P=new Float64Array(N/2);
   for(let d=0;d+N<=x.length;d+=N/2){const r=new Float64Array(N),m=new Float64Array(N);for(let t=0;t<N;t++)r[t]=x[d+t]*H[t];fft(r,m);for(let t=0;t<N/2;t++)P[t]+=r[t]*r[t]+m[t]*m[t];}
   const u=[...new Set(ns)],e=k=>{let s=0;for(const n of u){const f=440*2**((n+k-69)/12),c=f*N/FS;let w=0;for(let t=Math.floor(c-2);t<=Math.ceil(c+2);t++)w+=P[t]||0;s+=w}return s};
   const E=[-24,-12,0,12,24].map(e),M=Math.max(...E),D=E.map(z=>Math.round(10*Math.log10(z/M+1e-9)));
   const o=[-24,-12,0,12,24][D.findIndex(z=>z>-15)];
   console.log([ids[i],v,ns[0],ns[ns.length>>1],ns[ns.length-1],o,ns[ns.length>>1]+o,D.join(' ')].join('\t'));
  }}
 process.exit(0)})();
