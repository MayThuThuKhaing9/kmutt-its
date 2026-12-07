/* collection.js: the flower collection. FlowerCollection.mount(element)
   Needs flowers.js (artwork) and garden.css.
   KMUTT ITS version: the collection is worked out by the C server from data/focus.txt
   (Formula 14: flower n = a focus session with n full hours) and arrives in the
   element's data-flowers attribute, e.g. {"1":{"count":2},"2":{"count":1}}.
   It still listens for "focustimer:hour" {hour} so a new flower shows up straight away;
   the server saves it when the session is saved. */
window.FlowerCollection=(()=>{
const NAMES=FlowerArt.NAMES;
let data={};
const nice=s=>{s=s.replace("cherry-blossom","cherry blossom");return s.charAt(0).toUpperCase()+s.slice(1)};
let root=null;
function render(){
  if(!root)return;
  const d=data,n=Object.keys(d).length;
  root.innerHTML=`<div class="fc"><div class="fc-head"><h2>My flower collection</h2><span>${n} / 12 collected</span></div><p class="fc-hint">Complete hour 1, 2, 3… of focus in one session to earn each flower.</p><div class="fc-grid">`+
  NAMES.map((nm,i)=>{const e=d[i+1],h=i+1;return `<div class="fc-card${e?"":" locked"}"><div class="fc-icon">${FlowerArt.icon(i)}</div><b>${e?nice(nm):"???"}</b><small>${e?"Collected ×"+e.count:"Focus "+h+(h===1?" hour":" hours")}</small></div>`}).join("")+`</div></div>`;
}
function toast(h){
  const t=document.createElement("div");t.className="fc-toast";t.setAttribute("role","status");t.textContent="New flower: "+nice(NAMES[h-1])+" 🌼";
  document.body.appendChild(t);setTimeout(()=>t.classList.add("out"),2600);setTimeout(()=>t.remove(),3300);
}
function add(hour){
  if(!(hour>=1&&hour<=12))return;
  const k=String(hour),isNew=!data[k];
  data[k]=data[k]||{count:0};data[k].count++;
  render();if(isNew)toast(hour);
}
function mount(el){
  root=el;
  try{data=JSON.parse(el.dataset.flowers||"{}")||{}}catch(e){data={}}
  FlowerArt.ensureDefs();render();
  document.addEventListener("focustimer:hour",e=>add(e.detail.hour));
}
return {mount,add};
})();
