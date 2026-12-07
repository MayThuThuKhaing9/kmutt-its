/* garden.js: the meadow scene. Garden.mount(svgElement); Garden.setProgress(focusedSeconds)
   Flower n grows during hour n of focused time and stays once that hour is done. */
window.Garden=(()=>{
const {r,tuft,dot,ring,bfl,G,P,ensureDefs}=FlowerArt;
const cloud=(x,y,k,i)=>`<g class="cl" style="animation-delay:${-i*12}s" opacity=".75" transform="translate(${x} ${y}) scale(${k})"><ellipse cx="0" cy="0" rx="60" ry="16" fill="#fff"/><ellipse cx="-20" cy="-12" rx="30" ry="18" fill="#fff"/><ellipse cx="22" cy="-8" rx="26" ry="15" fill="#fff"/></g>`;
const btree=(x,y,k,c)=>`<rect x="${x-2*k}" y="${y}" width="${4*k}" height="${18*k}" fill="#8a6a46" opacity=".6"/>`+dot(x,y,13*k,c,.85)+dot(x-8*k,y+6*k,10*k,c,.85)+dot(x+8*k,y+6*k,10*k,c,.85);
let bg=`<circle cx="840" cy="30" r="320" fill="url(#gSun)"/>`+cloud(180,40,1.1,0)+cloud(560,10,.8,1)+cloud(900,100,.9,2)+cloud(-250,60,1,3)+cloud(1250,50,1,4)+
`<path d="M-600 520Q-300 400 0 455T380 440T760 425T1200 455T1600 490V720H-600z" fill="#bfe5a4" opacity=".75"/>`+
[[60,440],[110,452],[330,432],[390,440],[700,414],[780,420],[910,440],[-200,450],[1120,445]].map(([x,y],i)=>btree(x,y,.9+r(i)*.5,"#8fd074")).join("")+
`<path d="M-600 545Q-200 460 200 500T700 480T1200 500T1600 530V720H-600z" fill="#9fd685"/>`+
[[20,480],[250,490],[610,472],[850,478],[980,485],[-300,480],[1250,478]].map(([x,y],i)=>btree(x,y,1.2+r(i+9)*.5,"#6fb85a")).join("");
bg+=`<rect x="-700" y="490" width="2400" height="430" fill="url(#gMead)"/><path d="M-700 520Q-200 485 150 508T700 498T1200 508T1700 520V900H-700z" fill="#8fd06a" opacity=".7"/><path d="M-700 565Q-100 535 300 555T800 550T1700 570V900H-700z" fill="#6fbc55" opacity=".75"/><path d="M-700 615Q-200 595 250 610T800 605T1700 625V900H-700z" fill="#58a845" opacity=".8"/>`;
bg+=Array.from({length:90},(_,i)=>dot(-450+r(i+300)*1900,510+r(i+301)*180,2,["#fff","#ffe27a","#ffc4dc"][i%3],.85)).join("");
bg+=Array.from({length:76},(_,i)=>tuft(-450+i*26+r(i)*12,505+r(i+8)*70,16+r(i+2)*16,i)).join("");
let fg=Array.from({length:70},(_,i)=>tuft(-450+i*27+r(i+90)*12,600+r(i+11)*50,14+r(i+4)*14,i+100)).join("");
fg+=Array.from({length:90},(_,i)=>tuft(-450+i*21+r(i+30)*10,705,40+r(i+7)*45,i+200)).join("");
fg+=Array.from({length:30},(_,i)=>{const x=-420+i*64+r(i+50)*30,h=40+r(i+51)*40;return `<g class="sw" style="animation-delay:${-i*.6}s;--a:3deg"><path d="M${x} 705Q${x+4} ${705-h/2} ${x+2} ${705-h}" stroke="#4c9a3f" stroke-width="1.6" fill="none"/>${i%2?ring(x+2,705-h,6,6,2.8,"#fff")+dot(x+2,705-h,2.3,"#f5b72e"):ring(x+2,705-h,5,6,3,"#ffd9ec")+dot(x+2,705-h,2,"#e8508c")}</g>`}).join("");
fg+=bfl(330,330,"#f6a53a",0)+bfl(560,260,"#7fb4f5",1)+bfl(120,400,"#f58ab4",2);
fg+=Array.from({length:14},(_,i)=>`<circle class="pl" style="animation-delay:${-i*.7}s" cx="${40+r(i+70)*920}" cy="${300+r(i+71)*250}" r="2.2" fill="#fff6b0"/>`).join("");

let groups=[];
function mount(svg){
  ensureDefs();
  svg.innerHTML=bg+[9,10,11,0,1,2,3,4,5,6,7,8].map(i=>`<g class="p" id="p${i}">${P[i]()}</g>`).join("")+fg;
  groups=Array.from({length:12},(_,i)=>svg.querySelector("#p"+i));
  setProgress(0);
}
function setProgress(sec){
  const h=sec/3600;
  groups.forEach((g,n)=>{const p=Math.max(0,Math.min(1,h-n));g.style.opacity=p>0?1:0;g.style.transform="scale("+(.4+.6*p).toFixed(3)+")"});
}
return {mount,setProgress};
})();
