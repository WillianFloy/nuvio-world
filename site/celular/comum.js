// Fundos do site Nuvio World: a grade que acende (inspiração 1) e o halo que respira (inspiração 2).
// Sem dependências; respeitam "reduzir movimento" e param quando a aba some.
var NV=window.NV||{};
NV.reduz=window.matchMedia&&matchMedia('(prefers-reduced-motion: reduce)').matches;
// GRADE: células acendem onde o dedo ou o ponteiro passa e algumas sozinhas.
// pal = {topo, faixa} em graus de matiz (de cima para baixo), tons = luminosidades.
NV.grade=function(box,o){
 o=o||{};var cel=o.cel||26,alc=o.alcance||2.6,amb=o.amb==null?3:o.amb,max=o.max||200,pal=o.pal||{topo:60,faixa:270},tons=o.tons||[72,65,58,51,44];
 box.style.setProperty('--cel',cel+'px');var cv=document.createElement('canvas');box.appendChild(cv);var cx=cv.getContext('2d');
 var W=0,H=0,cols=1,rows=1,lim=[],cel_=new Map(),fr=0,vis=true,pend=0,at=null;
 function medir(){W=box.clientWidth;H=box.clientHeight;cols=Math.ceil(W/cel)||1;rows=Math.ceil(H/cel)||1;var d=Math.min(devicePixelRatio||1,2);cv.width=W*d;cv.height=H*d;cx.setTransform(d,0,0,d,0,0);texto();acorda()}
 function texto(){var b=box.getBoundingClientRect();lim=[];document.querySelectorAll('[data-evita]').forEach(function(n){var r=document.createRange();r.selectNodeContents(n);var ls=[].slice.call(r.getClientRects()).filter(function(x){return x.width>0});if(!ls.length)ls=[n.getBoundingClientRect()];ls.forEach(function(x){lim.push({l:x.left-b.left-6,t:x.top-b.top-6,r:x.right-b.left+6,b:x.bottom-b.top+6})})})}
 function brilho(c,r){var x=c*cel+cel/2,y=r*cel+cel/2,m=1e9;for(var i=0;i<lim.length;i++){var q=lim[i],dx=Math.max(q.l-x,0,x-q.r),dy=Math.max(q.t-y,0,y-q.b);m=Math.min(m,Math.hypot(dx,dy));if(!m)break}return m>=1e9?1:.1+.9*Math.min(1,m/(2.2*cel))}
 function tinta(r){var t=rows>1?Math.min(1,r/(rows-1)):0,h=((pal.topo-t*pal.faixa)%360+360)%360;return'hsl('+Math.round(h)+' 92% '+tons[Math.floor(Math.random()*tons.length)]+'%)'}
 function desenha(now){fr=0;cx.clearRect(0,0,W,H);cel_.forEach(function(c,k){var a;if(now<c.ate)a=1-Math.pow(1-Math.min(1,(now-c.nasce)/160),2);else{var t=(now-c.ate)/750;if(t>=1){cel_.delete(k);return}a=1-t*t}cx.globalAlpha=a*c.dim*(o.forca||.85);cx.fillStyle=c.cor;cx.fillRect(c.c*cel+1,c.r*cel+1,cel-1,cel-1)});cx.globalAlpha=1;if(cel_.size)fr=requestAnimationFrame(desenha)}
 function acorda(){if(!fr&&!NV.reduz)fr=requestAnimationFrame(desenha)}
 function acende(c,r,seg){if(c<0||r<0||c>=cols||r>=rows||cel_.size>=max)return;var k=c+','+r,now=performance.now(),l=cel_.get(k);if(l&&now<l.ate)return;cel_.set(k,{c:c,r:r,cor:l?l.cor:tinta(r),dim:brilho(c,r),nasce:now,ate:now+seg});acorda()}
 function pinta(){pend=0;if(!at)return;var x0=Math.floor(at.x/cel),y0=Math.floor(at.y/cel),s=Math.ceil(alc);for(var dy=-s;dy<=s;dy++)for(var dx=-s;dx<=s;dx++){var d=Math.hypot(dx,dy);if(d>alc||Math.random()>1-d/(alc+.6))continue;acende(x0+dx,y0+dy,260+Math.random()*900)}}
 function move(e){var b=box.getBoundingClientRect(),p=e.touches?e.touches[0]:e;at={x:p.clientX-b.left,y:p.clientY-b.top};if(!pend)pend=requestAnimationFrame(pinta)}
 function sozinha(){setTimeout(sozinha,1100+Math.random()*1500);if(!vis||document.hidden||NV.reduz)return;for(var i=0;i<amb;i++)acende(Math.floor(Math.random()*cols),Math.floor(Math.random()*rows),900+Math.random()*1600)}
 setTimeout(sozinha,300);addEventListener('pointermove',move,{passive:true});addEventListener('touchmove',move,{passive:true});
 if(window.ResizeObserver)new ResizeObserver(medir).observe(box);else addEventListener('resize',medir);
 if(document.fonts&&document.fonts.ready)document.fonts.ready.then(texto);medir();
 return{paleta:function(p,t){pal=p;if(t)tons=t},ambiente:function(n){amb=n},texto:texto,
  rajada:function(n){for(var i=0;i<n;i++)acende(Math.floor(Math.random()*cols),Math.floor(Math.random()*rows),500+Math.random()*900)}}};
// HALO: gradiente radial que entra crescendo e respira devagar.
NV.halo=function(box,o){var d=document.createElement('div');box.appendChild(d);var cores=o.cores,pas=o.paradas,w=o.abre||125,dir=1,f=0,
 cy=o.y||20,amp=o.amp==null?6:o.amp,vel=o.vel||.025;
 function q(){var s=cores.map(function(c,i){return c+' '+pas[i]+'%'}).join(', ');d.style.background='radial-gradient('+w+'% '+(w+(o.alto||0))+'% at 50% '+cy+'%, '+s+')'}
 function loop(){if(!NV.reduz&&amp){if(w>=(o.abre||125)+amp)dir=-1;if(w<=(o.abre||125)-amp)dir=1;w+=dir*vel}q();f=requestAnimationFrame(loop)}
 q();box.classList.add('on');loop();return{cores:function(c){cores=c;q()}}};
