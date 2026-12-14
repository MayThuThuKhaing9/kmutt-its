/* garden.js: the meadow scene. Garden.mount(svgElement); Garden.setProgress(focusedSeconds)
   The same grassy meadow with bees and butterflies is shown on the start screen and while
   the timer runs. As you focus:
   - a small wildflower pops up every 5 minutes (up to 36), so you can watch it grow, and
   - collection flower n grows during hour n of focused time and stays once that hour is done. */
window.Garden=(()=>{
const {r,P,ensureDefs}=FlowerArt;
const SPROUT_EVERY=300, SPROUTS=36;            /* one small flower per 5 minutes of focus */

/* grass, bees and butterflies (same art as the start screen) */
const blade=(x,y,h,i,anim)=>{const lean=(r(i)-.5)*18,c=["#3f8f34","#4ea33f","#5cb548","#367f2d"][i%4];
  return `<path${anim?` class="fs-sway" style="animation-delay:${(-r(i+3)*4).toFixed(2)}s"`:""} d="M${x.toFixed(1)} ${y.toFixed(1)}q${lean/2} ${-h/2} ${lean} ${-h}q${3-lean/2} ${h/2} ${6-lean} ${h}z" fill="${c}"/>`};
const bee=(x,y,k,i)=>`<g class="fs-bee" style="animation-delay:${-i*2.3}s"><g transform="translate(${x} ${y}) scale(${k})">`+
  `<ellipse class="fs-wing" cx="-3" cy="-11" rx="8" ry="5" fill="#fff" fill-opacity=".85" stroke="#9cc3d8" stroke-width="1"/>`+
  `<ellipse class="fs-wing" cx="6" cy="-11" rx="7" ry="4.5" fill="#fff" fill-opacity=".85" stroke="#9cc3d8" stroke-width="1"/>`+
  `<ellipse cx="0" cy="0" rx="14" ry="10" fill="#ffcf33" stroke="#3a2a12" stroke-width="1.5"/><path d="M-4 -9.5v19M4 -9v18" stroke="#3a2a12" stroke-width="3.2"/>`+
  `<circle cx="13" cy="-2" r="5.5" fill="#3a2a12"/><circle cx="15" cy="-3.5" r="1.4" fill="#fff"/><path d="M-14 0l-5 0" stroke="#3a2a12" stroke-width="2"/></g></g>`;
const butterfly=(x,y,k,c1,c2,i)=>`<g class="fs-fly" style="animation-delay:${-i*3.1}s"><g transform="translate(${x} ${y}) scale(${k})"><g class="fs-flap">`+
  `<path d="M0 0C-8 -22 -30 -24 -28 -6C-27 4 -12 6 0 0z" fill="${c1}"/><path d="M0 0C-6 10 -22 22 -24 10C-25 3 -12 1 0 0z" fill="${c2}"/>`+
  `<path d="M0 0C8 -22 30 -24 28 -6C27 4 12 6 0 0z" fill="${c1}"/><path d="M0 0C6 10 22 22 24 10C25 3 12 1 0 0z" fill="${c2}"/></g>`+
  `<ellipse cx="0" cy="0" rx="2.4" ry="10" fill="#3a2a12"/><path d="M0 -9q-4 -8 -8 -10M0 -9q4 -8 8 -10" stroke="#3a2a12" stroke-width="1.2" fill="none"/></g></g>`;

/* sky and hills (wide, so the meadow fills any screen) */
let bg=`<defs><linearGradient id="fsSky" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#d4effc"/><stop offset="1" stop-color="#f2fbe3"/></linearGradient></defs>`+
`<rect x="-700" y="-170" width="2400" height="870" fill="url(#fsSky)"/>`+
`<path d="M-700 340Q-350 280 0 330T660 290T1300 300T1700 320V700H-700z" fill="#2f6b34" opacity=".55"/>`+
`<path d="M-700 390Q-300 330 0 380T800 345T1400 360T1700 370V700H-700z" fill="#3c8a3c" opacity=".75"/>`+
`<path d="M-700 445Q-200 405 260 430T1000 420T1700 440V700H-700z" fill="#58a845"/>`+
`<path d="M-700 520Q-100 490 300 510T1000 505T1700 520V700H-700z" fill="#6fbc55"/>`;
for(let i=0;i<100;i++)bg+=blade(-700+i*24+r(i)*10,445+r(i+1)*40,22+r(i+2)*22,i,false);
for(let i=0;i<140;i++)bg+=blade(-700+i*17.2+r(i+50)*8,560+r(i+51)*40,30+r(i+52)*28,i+50,false);

/* small wildflowers, one per 5 minutes of focus */
const PETALS=["#ffffff","#ffd9ec","#fff3a8","#d9c8ff","#ffc4a8"];
let sprouts="";
for(let k=0;k<SPROUTS;k++){
  const x=60+((k*263)%880)+r(k+400)*20, y=672+r(k+401)*26, h=62+r(k+402)*34, c=PETALS[k%5];
  let petals="";for(let p=0;p<5;p++){const a=p*72*Math.PI/180;petals+=`<circle cx="${(x+Math.sin(a)*7.5).toFixed(1)}" cy="${(y-h-Math.cos(a)*7.5).toFixed(1)}" r="6" fill="${c}" stroke="rgba(0,0,0,.1)" stroke-width=".7"/>`}
  sprouts+=`<g class="sp" id="s${k}"><path d="M${x.toFixed(1)} ${y.toFixed(1)}Q${(x+3).toFixed(1)} ${(y-h/2).toFixed(1)} ${x.toFixed(1)} ${(y-h).toFixed(1)}" stroke="#4c9a3f" stroke-width="2.5" fill="none"/>`+
    `<ellipse cx="${(x+5).toFixed(1)}" cy="${(y-h/2).toFixed(1)}" rx="5" ry="2.4" fill="#5cb548" transform="rotate(-30 ${(x+5).toFixed(1)} ${(y-h/2).toFixed(1)})"/>`+
    petals+`<circle cx="${x.toFixed(1)}" cy="${(y-h).toFixed(1)}" r="4.5" fill="#f5b72e"/></g>`;
}

/* front grass, bees and butterflies */
let fg="";
for(let i=0;i<180;i++)fg+=blade(-700+i*13.4+r(i+200)*6,704,48+r(i+201)*52,i+200,i%2===0);
fg+=bee(220,250,1.1,0)+bee(700,200,.9,1)+bee(470,330,.8,2)+bee(860,300,1,3);
fg+=butterfly(140,360,1.1,"#f6a53a","#f8c66d",0)+butterfly(600,260,1,"#7fb4f5","#b5d5fb",1)+butterfly(820,400,1.2,"#f58ab4","#f9bdd6",2)+butterfly(360,180,.8,"#b48ef0","#d4c0f8",3);

let groups=[],sp=[];
function mount(svg){
  ensureDefs();
  svg.innerHTML=bg+[9,10,11,0,1,2,3,4,5,6,7,8].map(i=>`<g class="p" id="p${i}">${P[i]()}</g>`).join("")+sprouts+fg;
  groups=Array.from({length:12},(_,i)=>svg.querySelector("#p"+i));
  sp=Array.from({length:SPROUTS},(_,k)=>svg.querySelector("#s"+k));
  setProgress(0);
}
function setProgress(sec){
  const h=sec/3600;
  groups.forEach((g,n)=>{const p=Math.max(0,Math.min(1,h-n));g.style.opacity=p>0?1:0;g.style.transform="scale("+(.4+.6*p).toFixed(3)+")"});
  sp.forEach((g,k)=>g.classList.toggle("on",sec>=(k+1)*SPROUT_EVERY));
}
return {mount,setProgress};
})();
