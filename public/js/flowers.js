/* flowers.js: shared flower artwork. Used by the garden scene and the collection page.
   Exposes window.FlowerArt. */
window.FlowerArt=(()=>{
const NAMES=["sunflower","rose","lilies","daisy","carnation","hyacinth","forget-me-not","orchid","hibiscus","cherry-blossom","magnolia","jacaranda"];
const G=560;
const r=i=>{const x=Math.sin(i*127.1+311.7)*43758.5453;return x-Math.floor(x)};
const pol=(a,R)=>[Math.sin(a*Math.PI/180)*R,-Math.cos(a*Math.PI/180)*R];
const pt=(x,y,a,L,W,f,s="rgba(0,0,0,.08)")=>`<path d="M0 0C${W} ${-L*.3} ${W*.95} ${-L*.85} 0 ${-L}C${-W*.95} ${-L*.85} ${-W} ${-L*.3} 0 0z" fill="${f}" stroke="${s}" stroke-width=".6" transform="translate(${x} ${y}) rotate(${a})"/>`;
const ring=(x,y,n,L,W,f,a0=0)=>Array.from({length:n},(_,i)=>pt(x,y,a0+i*360/n,L,W,f)).join("");
const dot=(x,y,R,c,o=1)=>`<circle cx="${(+x).toFixed(1)}" cy="${(+y).toFixed(1)}" r="${R}" fill="${c}" opacity="${o}"/>`;
const leaf=(x,y,a,L,c="url(#gLeaf)")=>{const W=L*.3;return `<g transform="translate(${x} ${y}) rotate(${a})"><path d="M0 0C${L*.2} ${-W} ${L*.7} ${-W} ${L} 0C${L*.7} ${W*.85} ${L*.2} ${W*.85} 0 0z" fill="${c}"/><path d="M2 0Q${L*.5} ${-W*.12} ${L*.94} 0" stroke="#2f7a34" stroke-width="1" fill="none" opacity=".5"/></g>`};
const stem=(x1,y1,x2,y2,b=0,w=5,c="#4f9e45")=>`<path d="M${x1} ${y1}Q${(x1+x2)/2+b} ${(y1+y2)/2} ${x2} ${y2}" stroke="${c}" stroke-width="${w}" fill="none" stroke-linecap="round"/>`;
const sw=(inner,i,amp=1.4)=>`<g class="sw" style="animation-delay:${-i*.9}s;--a:${amp}deg">${inner}</g>`;
const tuft=(x,y,h,i)=>{const cols=["#4c9a3f","#63b04a","#7cc65a"];let d="";const n=5+Math.floor(r(i)*3);for(let k=0;k<n;k++){const dx=(k-n/2)*3.4,hh=h*(.55+r(i+k)*.45),b=(r(i*3+k)-.5)*h*.7;d+=`<path d="M${x+dx} ${y}Q${x+dx+b*.2} ${y-hh*.6} ${x+dx+b} ${y-hh}Q${x+dx+b*.2+3} ${y-hh*.5} ${x+dx+4} ${y}z" fill="${cols[k%3]}"/>`}return `<g class="sw" style="animation-delay:${-r(i+4)*4}s;--a:2.5deg">${d}</g>`};
const mk=(loc,x,y,k,i)=>`<g transform="translate(${x} ${y}) scale(${k})">${sw(loc,i)}</g>`;
const many=(list,f)=>list.slice().sort((a,b)=>a[1]-b[1]).map(([x,y,k,v],i)=>mk(f(v,i),x,y,k,i+x/7)).join("");
/* flower parts */
const seeds=H=>Array.from({length:55},(_,i)=>{const a=i*2.399,R=3.5*Math.sqrt(i);return dot(Math.cos(a)*R,-H+Math.sin(a)*R,1.8,i%3?"#2a1507":"#c58a44",.85)}).join("");
const sunf=()=>{const H=330;return stem(0,0,0,-H,10,11,"#4a9640")+leaf(0,-100,-28,95)+leaf(0,-160,208,95)+leaf(0,-45,-152,62)+leaf(0,-225,-32,60)+ring(0,-H,26,52,12.5,"url(#gOr)")+ring(0,-H,26,46,11.5,"url(#gYel)",6.9)+dot(0,-H,37,"#b5560f")+dot(0,-H,34,"url(#gCtr)")+seeds(H)+`<path d="M-24 ${-H-10}A28 28 0 0 1 5 ${-H-30}" stroke="#fff" stroke-width="3" opacity=".18" fill="none" stroke-linecap="round"/>`};
const rose=(x,y,k,L,D)=>`<g transform="translate(${x} ${y}) scale(${k})"><path d="M-12 14Q0 24 12 14l-4-6h-8z" fill="#4a9a3f"/>`+dot(0,0,20,D)+ring(0,0,5,18,11,L)+dot(0,0,10,L)+`<path d="M-8 -2A8 8 0 0 1 7 -4M-6 3A6 6 0 0 0 5 1M-2 -5A4 4 0 0 1 3 -1" stroke="${D}" fill="none" stroke-width="2" stroke-linecap="round"/><ellipse cx="-8" cy="-10" rx="6" ry="3" fill="#fff" opacity=".28" transform="rotate(-30 -8 -10)"/></g>`;
const RC={pink:["#f6789f","#c92a62"],orange:["#ff9a3c","#e0601a"],red:["#ff5252","#bb1428"],yellow:["#ffe14d","#e3a20c"]};
const rbush=v=>{const[L,D]=RC[v];return Array.from({length:18},(_,i)=>leaf(-50+i*6+(r(i)-.5)*8,-8-(i%4)*14,(i%2?-40:-140)+(r(i+3)-.5)*30,30)).join("")+[[-34,-60,.8],[0,-86,1],[34,-62,.85],[-12,-44,.7],[22,-36,.7]].map(([x,y,k])=>rose(x,y,k,L,D)).join("")};
const lily=(x,y,k)=>{let s=`<g transform="translate(${x} ${y}) scale(${k})">`+ring(0,0,6,28,8.5,"url(#gLily)",15);for(let i=0;i<6;i++){const a=15+i*60;[9,14,19].forEach((R,j)=>{const[px,py]=pol(a,R);s+=dot(px+(j%2?1.4:-1.4),py,1.1,"#b8204f",.85)})}for(let i=0;i<6;i++){const[px,py]=pol(i*60+30,20);s+=`<path d="M0 0L${px/1.2} ${py/1.2}" stroke="#d9c06a" stroke-width="1"/>`+dot(px/1.2,py/1.2,2,"#e07a1f")}return s+dot(0,0,2.5,"#7a9a3a")+"</g>"};
const lilyP=()=>stem(0,0,0,-205,6,5,"#4f9e45")+stem(0,-165,24,-150,6,3,"#4f9e45")+stem(0,-130,-22,-118,-6,3,"#4f9e45")+leaf(0,-60,-52,42)+leaf(0,-100,232,40)+leaf(0,-140,-48,36)+lily(0,-205,1.1)+lily(24,-150,.85)+lily(-22,-118,.75)+`<ellipse cx="-10" cy="-232" rx="4" ry="9" fill="#f1a1c0" transform="rotate(-20 -10 -232)"/>`;
const dpatch=i0=>tuft(0,0,22,i0+7)+Array.from({length:7},(_,i)=>{const x=-48+i*16+(r(i+i0)-.5)*10,h=30+r(i+i0+4)*26,b=(r(i+i0+8)-.5)*14;return stem(x,0,x+b,-h,b/2,2,"#7fb061")+`<g transform="translate(${x+b} ${-h}) scale(${.75+r(i+i0)*.35})">`+ring(0,0,9,17,5.2,"url(#gWh)")+dot(0,0,6,"url(#gCtrY)")+dot(0,0,2.5,"#e08a1c",.7)+"</g>"}).join("");
const carn=(x,y)=>`<g transform="translate(${x} ${y})"><path d="M-8 7Q0 28 8 7z" fill="#5aa04a"/>`+ring(0,0,10,21,10,"#a50f26")+ring(0,0,10,18,9,"#d71c2c",18)+ring(0,0,9,13,7,"#f0343c",10)+ring(0,0,7,8,4.5,"#ff6a63",25)+dot(0,0,2.5,"#b01028")+"</g>";
const carnP=()=>leaf(0,0,-105,70,"#6cae8f")+leaf(0,0,-78,66,"#6cae8f")+leaf(0,0,-125,56,"#6cae8f")+stem(0,0,0,-126,4,3,"#5aa88a")+leaf(0,-50,-55,34,"#6cae8f")+leaf(0,-80,235,34,"#6cae8f")+stem(0,-80,16,-100,4,2,"#5aa88a")+`<ellipse cx="16" cy="-104" rx="4" ry="6" fill="#76b35a"/>`+carn(0,-138);
const flor=(x,y,k,C)=>ring(x,y,5,8*k,3.8*k,C)+dot(x,y,1.5*k,"#fff",.85);
const HC={pink:"url(#gHpk)",lav:"url(#gHlv)",deep:"url(#gHdp)"};
const hyac=v=>{const C=HC[v],n=17;let s=leaf(0,0,-112,76)+leaf(0,0,-68,76)+leaf(0,0,-90,86,"url(#gLeafD)")+stem(0,0,0,-30,0,8,"#7fb55a");for(let j=0;j<n;j++){const y=-22-j*5.6,w=Math.min(15,6+j*3,3+(n-j)*2.6),k=.8+(j<n-3?.25:0);s+=flor(-w*.8,y,k,C)+flor(w*.8,y+2,k,C)+flor((r(j+3)-.5)*w,y,k,C)+(j<n-3?flor((r(j+9)-.5)*w*1.5,y-2,k,C):"")}return s};
const fnm=(x,y,k,C)=>ring(x,y,5,6.2*k,3.4*k,C)+dot(x,y,1.6*k,"#ffcf5a");
const fpatch=i0=>Array.from({length:16},(_,i)=>{const x=-62+i*8+(r(i+i0)-.5)*8,h=12+r(i+i0+2)*16,b=(r(i+i0+4)-.5)*12,c=r(i+i0)>.78?"url(#gLav)":"url(#gBlue)";return stem(x,0,x+b,-h,b/2,1.6,"#5a9e4a")+leaf(x,-2,-45,9)+leaf(x,-2,225,9)+fnm(x+b,-h,1.15,c)+fnm(x+b+6,-h*.6,.95,c)+fnm(x+b-6,-h*.8,.9,c)}).join("");
const orch=(x,y,k,a=0)=>{const E=(cx,cy,rx,ry,rot=0)=>`<ellipse cx="${cx}" cy="${cy}" rx="${rx}" ry="${ry}" transform="rotate(${rot} ${cx} ${cy})" fill="url(#gOrchM)" stroke="rgba(120,20,90,.25)" stroke-width=".6"/>`;return `<g transform="translate(${x} ${y}) rotate(${a}) scale(${k})">${E(0,-14,7,13)}${E(-9,12,6,11,25)}${E(9,12,6,11,-25)}${E(-15,-2,14,12,-20)}${E(15,-2,14,12,20)}<ellipse cx="0" cy="7" rx="5.5" ry="8" fill="#fff"/>${dot(0,4,2.4,"#d9604a")}${dot(0,-1,1.7,"#ffd36b")}</g>`};
const orchP=()=>leaf(-8,0,-150,60,"url(#gLeafD)")+leaf(0,0,-30,64,"url(#gLeafD)")+leaf(-2,0,-100,52,"url(#gLeafD)")+`<path d="M0 0C-8 -50 8 -100 62 -118" stroke="#6a8f4a" stroke-width="4" fill="none" stroke-linecap="round"/>`+orch(-4,-70,1,-12)+orch(14,-94,.92,-2)+orch(36,-110,.82,10)+orch(58,-118,.64,22)+dot(70,-118,4,"#c4309e")+dot(77,-120,3,"#d96bbd");
const hib=(x,y,k)=>`<g transform="translate(${x} ${y}) scale(${k})">`+ring(0,0,5,36,23,"url(#gHib)",10)+ring(0,0,5,17,9,"#7e0a24",10).replace(/stroke="[^"]*"/g,'opacity=".6"')+dot(0,0,6,"#6e0824")+`<path d="M0 0Q16 -14 24 -34" stroke="#ffa63a" stroke-width="3" fill="none" stroke-linecap="round"/>`+[0,1,2,3,4].map(i=>dot(18+i*1.2,-26-i*1.6+(i%2)*3,2.2,"#ffcc33")).join("")+dot(24,-35,3,"#e0224e")+"</g>";
const hibP=()=>Array.from({length:22},(_,i)=>leaf(-50+i*4.6+(r(i)-.5)*6,-6-(i%4)*18,(i%2?-35:-145)+(r(i+3)-.5)*30,34,"url(#gLeafD)")).join("")+hib(0,-92,1)+hib(-40,-60,.65)+hib(38,-66,.6)+`<ellipse cx="22" cy="-30" rx="6" ry="11" fill="#ff7a3a"/>`;
const mag=(x,y,k,a=0)=>`<g transform="translate(${x} ${y}) rotate(${a}) scale(${k})">`+pt(0,0,-42,25,8,"url(#gMag)")+pt(0,0,42,25,8,"url(#gMag)")+pt(0,0,-20,29,9.5,"#f5c4d6")+pt(0,0,20,29,9.5,"#f5c4d6")+pt(0,0,0,32,10.5,"url(#gMag)")+"</g>";
const trunk=(cx,top,w,brs)=>`<path d="M${cx} ${G+16}Q${cx+12} ${(G+top)/2} ${cx-4} ${top}" stroke="#7a4a2c" stroke-width="${w}" fill="none" stroke-linecap="round"/><path d="M${cx-w*.2} ${G}Q${cx+6} ${(G+top)/2} ${cx-6} ${top+20}" stroke="#a06a42" stroke-width="${w*.22}" fill="none" opacity=".5" stroke-linecap="round"/>`+brs.map(([x1,y1,x2,y2,w2])=>`<path d="M${x1} ${y1}Q${(x1+x2)/2} ${y2+20} ${x2} ${y2}" stroke="#7a4a2c" stroke-width="${w2}" fill="none" stroke-linecap="round"/>`).join("");
const bfl=(x,y,c,i)=>`<g class="bf" style="animation-delay:${-i*5}s"><g transform="translate(${x} ${y})"><g class="wg"><ellipse cx="-7" cy="-4" rx="8" ry="6" fill="${c}"/><ellipse cx="7" cy="-4" rx="8" ry="6" fill="${c}"/><ellipse cx="-5" cy="4" rx="5" ry="4" fill="${c}" opacity=".85"/><ellipse cx="5" cy="4" rx="5" ry="4" fill="${c}" opacity=".85"/></g><path d="M0 -7V8" stroke="#3a2a1a" stroke-width="2" stroke-linecap="round"/></g></g>`;
/* plants: one entry per hour; field instances as [x, baseY, scale, variant] */
const P=[
()=>many([[500,574,1],[345,548,.62],[655,550,.6],[225,538,.5],[780,540,.5],[110,534,.42],[905,532,.42],[420,546,.45]],()=>sunf()),
()=>many([[60,590,1,"pink"],[150,596,.95,"orange"],[240,590,1,"red"],[325,598,.9,"yellow"]],v=>rbush(v)),
()=>many([[640,578,.95],[722,584,1.05],[805,576,1],[885,584,.95],[950,580,.85]],()=>lilyP()),
()=>many([[100,646,1],[330,648,.95],[470,652,1],[615,652,1],[760,648,1],[935,650,.95]],(v,i)=>dpatch(i*11)),
()=>many([[385,602,1],[440,612,.95],[575,606,1.05],[630,600,1],[690,610,.95]],()=>carnP()),
()=>many([[300,628,1,"deep"],[362,634,.95,"pink"],[470,636,1,"lav"],[535,640,.95,"pink"],[705,634,1,"lav"]],v=>hyac(v)),
()=>many([[30,654,1],[250,660,1],[395,662,1],[535,664,1],[690,662,1],[870,660,1]],(v,i)=>fpatch(i*13)),
()=>many([[790,614,1],[870,620,1.05],[950,624,.95]],()=>orchP()),
()=>many([[105,640,1],[200,644,.95],[285,640,.9]],()=>hibP()),
()=>trunk(135,190,20,[[132,340,70,240,8],[132,300,200,220,8],[130,250,100,150,6],[130,230,170,130,6]])+sw(Array.from({length:56},(_,i)=>dot(35+r(i)*200,50+r(i+60)*170,18+r(i+9)*14,"url(#gCan)")).join("")+Array.from({length:80},(_,i)=>{const x=40+r(i+5)*190,y=55+r(i+99)*160;return ring(x,y,5,6.5,3.6,i%4?"#fff7fa":"#ffc4d6")+dot(x,y,1.4,"#e8608e")}).join(""),9,.6)+Array.from({length:6},(_,i)=>`<ellipse class="fp" style="animation-delay:${-i*1.2}s" cx="${60+i*35}" cy="${230+r(i)*30}" rx="4" ry="2.5" fill="#ffc4d6"/>`).join(""),
()=>trunk(880,200,17,[[878,330,820,240,7],[878,300,940,230,7],[878,260,850,150,5],[878,250,920,140,5]])+sw(Array.from({length:26},(_,i)=>leaf(812+r(i)*140,90+r(i+30)*150,r(i+7)*360,46,"url(#gLeafD)")).join("")+[[830,150,1.05,-20],[860,112,1.1,10],[900,102,1.1,-8],[935,140,1.05,18],[950,200,1,25],[848,200,1,-15],[895,180,1.1,5],[828,238,.95,-25],[930,240,.95,15],[880,145,1.1,0],[870,225,1,-5]].map(([x,y,k,a])=>mag(x,y,k,a)).join("")+`<ellipse cx="840" cy="120" rx="6" ry="12" fill="#f5c4d6"/><ellipse cx="925" cy="105" rx="5" ry="10" fill="#fff3f6"/>`,10,.8),
()=>trunk(670,210,18,[[668,330,590,230,8],[668,300,745,220,8],[668,260,620,140,6],[668,250,730,130,6]])+sw(Array.from({length:42},(_,i)=>dot(555+r(i)*230,62+r(i+30)*140,17+r(i+7)*12,"#5fae52",.95)).join("")+Array.from({length:70},(_,i)=>{const x=555+r(i+3)*230,y=60+r(i+70)*150;return `<ellipse cx="${x}" cy="${y}" rx="9" ry="3" transform="rotate(${r(i)*180} ${x} ${y})" fill="${i%2?"#7cc65a":"#4a9a3f"}"/>`}).join("")+Array.from({length:14},(_,i)=>dot(565+r(i+40)*210,70+r(i+41)*90,16+r(i+42)*9,"#b79cf2",.55)).join("")+Array.from({length:18},(_,i)=>{const x=570+i*12+r(i)*8,y=155+r(i+20)*45,n=8+Math.floor(r(i+40)*6);let s="";for(let j=0;j<n;j++){const t=j/n;s+=pt(x+(j%2?4:-4)+(r(j+i)-.5)*4,y+j*9,180,11-t*4,4.6-t*1.5,j%3?"url(#gBell)":"#c9b3ff")}return s+stem(x,y-6,x,y+n*9,0,1.2,"#6a8f4a")}).join(""),11,1)
];
const defs=`<defs>
<linearGradient id="gLeaf" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#3f8f3f"/><stop offset="1" stop-color="#8ccc62"/></linearGradient>
<linearGradient id="gLeafD" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#2f6f3a"/><stop offset="1" stop-color="#5fa655"/></linearGradient>
${[["gLily","#ee6a9c","#fff0f6"],["gWh","#dcdccb","#ffffff"],["gBlue","#5b8cf0","#b3d0ff"],["gLav","#8f78e0","#d6c8ff"],["gYel","#f5b01c","#ffe570"],["gOr","#e5870f","#ffc63a"],["gMag","#eea0be","#fff7fa"],["gHib","#b8102c","#ff8a3a"],["gBell","#6c46c8","#c9b0ff"],["gHpk","#f06fa0","#ffe0ee"],["gHlv","#8c6fd8","#d7c8ff"],["gHdp","#3b1f8f","#7a52d8"]].map(([id,a,b])=>`<linearGradient id="${id}" x1="0" y1="1" x2="0" y2="0"><stop offset="0" stop-color="${a}"/><stop offset="1" stop-color="${b}"/></linearGradient>`).join("")}
<linearGradient id="gMead" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#a4da78"/><stop offset=".3" stop-color="#78c257"/><stop offset="1" stop-color="#3f8f45"/></linearGradient>
<radialGradient id="gCtr"><stop offset="0" stop-color="#9a6a2c"/><stop offset="1" stop-color="#3d210c"/></radialGradient>
<radialGradient id="gCtrY"><stop offset="0" stop-color="#ffe066"/><stop offset="1" stop-color="#f0a010"/></radialGradient>
<radialGradient id="gOrchM"><stop offset="0" stop-color="#f59bdc"/><stop offset=".7" stop-color="#d54bb0"/><stop offset="1" stop-color="#b22c90"/></radialGradient>
<radialGradient id="gCan"><stop offset="0" stop-color="#ffdce8"/><stop offset="1" stop-color="#ffb3cb"/></radialGradient>
<radialGradient id="gSun"><stop offset="0" stop-color="#fffbe0" stop-opacity=".95"/><stop offset="1" stop-color="#fffbe0" stop-opacity="0"/></radialGradient>
</defs>`;
function ensureDefs(){if(document.getElementById("gLeaf"))return;const d=document.createElement("div");d.style.cssText="position:absolute;width:0;height:0;overflow:hidden";d.setAttribute("aria-hidden","true");d.innerHTML='<svg width="0" height="0">'+defs+'</svg>';document.body.appendChild(d)}
const ICON=[()=>sunf(),()=>rbush("pink"),lilyP,()=>dpatch(0),carnP,()=>hyac("pink"),()=>fpatch(0),orchP,hibP,P[9],P[10],P[11]];
const VB=["-75 -395 150 140","-65 -115 130 125","-60 -255 120 165","-65 -85 130 95","-60 -175 120 180","-50 -125 100 135","-75 -55 150 65","-30 -150 125 160","-70 -150 140 155","20 40 230 195","795 60 200 200","545 40 250 280"];
const icon=i=>'<svg viewBox="'+VB[i]+'" role="img" aria-label="'+NAMES[i]+'">'+ICON[i]()+'</svg>';
return {NAMES,G,P,r,tuft,dot,ring,bfl,ensureDefs,icon};
})();
