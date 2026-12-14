/* timer.js: standalone focus timer. FocusTimer.mount(element, {speed})
   Events on document (detail in braces):
   focustimer:start {mode}   focustimer:tick {focusSeconds, phase, mode}
   focustimer:phase {phase}  focustimer:hour {hour}  (each completed hour of focus, 1 to 12)
   focustimer:pause / focustimer:resume   focustimer:stop {focusSeconds, hoursCompleted, mode}
   Pomodoro plan: pick a pattern (50/10 = 50 min study, 10 min break) and a total
   (for example 2 h): the rounds repeat and the timer stops by itself when the total is reached.
   Tip: add ?speed=600 to the page URL to run the clock 600x faster while testing. */
window.FocusTimer=(()=>{
const MSG={
  short:["Every small start counts, and you showed up.","Be gentle with yourself, beginning is the hardest part.","Even a few minutes is a step forward.","You tried today, and that is enough for now.","Rest easy, tomorrow’s garden is waiting."],
  mid:["Nice work, you’re growing something real.","Steady effort looks good on you.","You did that, and it matters.","Take a breath, you’ve earned it.","Every minute you gave today is blooming."],
  long:["What a focus, your garden is proud of you.","You showed up fully today, rest well.","Look how far you’ve grown, be proud.","That kind of dedication changes everything.","You’re doing beautifully, now rest gently."]};
const pick=a=>a[Math.floor(Math.random()*a.length)];
const pad=n=>String(n).padStart(2,"0");
const fmt=s=>{s=Math.max(0,Math.floor(s));const h=Math.floor(s/3600),m=Math.floor(s%3600/60);return(h?h+":"+pad(m):pad(m))+":"+pad(s%60)};
const dur=s=>{const h=Math.floor(s/3600),m=Math.floor(s%3600/60);return h?h+"h "+pad(m)+"m":m+" min"};
const emit=(n,d)=>document.dispatchEvent(new CustomEvent("focustimer:"+n,{detail:d}));
function mount(el,opts={}){
  const speed=opts.speed||+(new URLSearchParams(location.search).get("speed"))||1;
  const cfg={study:25,rest:5,total:0};   /* total: seconds of the whole Pomodoro plan, 0 = until Stop */
  let mode="focus",status="idle",phase="focus",phaseSec=0,focusSec=0,allSec=0,planDone=false,done=0,cycle=1,last=0,iv=null;
  el.innerHTML=`<div class="ft">
  <div class="ft-modes"><button type="button" data-mode="focus" class="on">Focus</button><button type="button" data-mode="pomodoro">Pomodoro</button></div>
  <div class="ft-set" hidden><label>Study <input class="ft-s" type="number" min="1" max="180" step="1" value="25"> min</label><label>Rest <input class="ft-r" type="number" min="1" max="180" step="1" value="5"> min</label></div>
  <div class="ft-plan-set" hidden><label>Pattern <select class="ft-pat"><option value="25/5">25 / 5</option><option value="50/10">50 / 10</option><option value="45/15">45 / 15</option><option value="90/20">90 / 20</option><option value="custom">Custom</option></select></label><label>Total <select class="ft-tot"><option value="0">Until I stop</option><option value="60">1 hour</option><option value="90">1.5 hours</option><option value="120">2 hours</option><option value="180">3 hours</option><option value="240">4 hours</option></select></label></div>
  <p class="ft-err" role="alert"></p>
  <div class="ft-phase">Focus</div><div class="ft-time">00:00</div><p class="ft-plan"></p>
  <div class="ft-btns"><button type="button" class="ft-start">Start</button><button type="button" class="ft-pause" hidden>Pause</button><button type="button" class="ft-stop" hidden>Stop</button></div>
  <p class="ft-sum"></p><p class="ft-msg" aria-live="polite"></p></div>`;
  const q=s=>el.querySelector(s),planSet=q(".ft-plan-set"),inPat=q(".ft-pat"),inTot=q(".ft-tot"),planEl=q(".ft-plan"),root=q(".ft"),tabs=[...el.querySelectorAll(".ft-modes button")],setBox=q(".ft-set"),inS=q(".ft-s"),inR=q(".ft-r"),errEl=q(".ft-err"),phaseEl=q(".ft-phase"),timeEl=q(".ft-time"),bStart=q(".ft-start"),bPause=q(".ft-pause"),bStop=q(".ft-stop"),sumEl=q(".ft-sum"),msgEl=q(".ft-msg");
  function validate(){
    const s=+inS.value,rr=+inR.value;let err="";
    if(!(Number.isInteger(s)&&s>=1&&s<=180))err="Study time must be 1 to 180 minutes.";
    else if(!(Number.isInteger(rr)&&rr>=1))err="Rest time must be at least 1 minute.";
    else if(rr>s)err="Rest time can’t be longer than study time.";
    if(!err){cfg.study=s;cfg.rest=rr;cfg.total=(+inTot.value||0)*60}
    if(!err&&cfg.total&&cfg.total<s*60)err="The total must be at least one study block.";
    errEl.textContent=mode==="pomodoro"?err:"";
    bStart.disabled=mode==="pomodoro"&&!!err;
  }
  function render(){
    const run=status!=="idle";
    root.classList.toggle("rest",run&&phase==="rest");
    tabs.forEach(b=>{b.classList.toggle("on",b.dataset.mode===mode);b.disabled=run});
    setBox.hidden=planSet.hidden=mode!=="pomodoro";inS.disabled=inR.disabled=inPat.disabled=inTot.disabled=run;
    bStart.hidden=run;bPause.hidden=!run;bStop.hidden=!run;
    bPause.textContent=status==="paused"?"Resume":"Pause";
    let t,lab;
    if(mode==="focus"){t=run?focusSec:0;lab=status==="paused"?"Paused":"Focus"}
    else{const len=(phase==="rest"?cfg.rest:cfg.study)*60;t=Math.ceil(run?len-phaseSec:cfg.study*60);lab=(phase==="rest"?"Rest":"Study")+(run?" · round "+cycle+(cfg.total?" of "+rounds():""):"")+(status==="paused"?" · paused":"")}
    timeEl.textContent=fmt(t);phaseEl.textContent=lab;
    let plan="";
    if(mode==="pomodoro"&&cfg.total){
      plan=run?fmt(Math.ceil(cfg.total-allSec))+" left of your "+dur(cfg.total)+" plan"
              :"Plan: "+rounds()+" round"+(rounds()>1?"s":"")+" of "+cfg.study+" min study + "+cfg.rest+" min break, "+dur(cfg.total)+" in total";
    }
    planEl.textContent=plan;
  }
  function rounds(){return Math.ceil(cfg.total/((cfg.study+cfg.rest)*60))}
  function advance(dt){
    while(dt>0){
      if(mode==="focus"){focusSec+=dt;phaseSec+=dt;dt=0}
      else{
        const len=(phase==="study"?cfg.study:cfg.rest)*60;let use=Math.min(dt,len-phaseSec);
        if(cfg.total){const left=cfg.total-allSec;if(left<=1e-6){dt=0;break}use=Math.min(use,left)}
        phaseSec+=use;allSec+=use;if(phase==="study")focusSec+=use;dt-=use;
        if(phaseSec>=len-1e-6){phase=phase==="study"?"rest":"study";phaseSec=0;if(phase==="study")cycle++;emit("phase",{phase})}
      }
    }
    while(done<12&&Math.floor(focusSec/3600)>done){done++;emit("hour",{hour:done})}
    render();emit("tick",{focusSeconds:focusSec,phase,mode});
    if(mode==="pomodoro"&&cfg.total&&allSec>=cfg.total-1e-6&&status==="running"){planDone=true;stop()}   /* plan finished */
  }
  function tick(){const now=Date.now(),dt=(now-last)/1000*speed;last=now;advance(dt)}
  function start(){
    focusSec=0;phaseSec=0;allSec=0;planDone=false;done=0;cycle=1;phase=mode==="focus"?"focus":"study";
    msgEl.textContent="";sumEl.textContent="";msgEl.classList.remove("show");
    status="running";last=Date.now();iv=setInterval(tick,250);
    render();emit("start",{mode});emit("tick",{focusSeconds:0,phase,mode});
  }
  function pause(){
    if(status==="running"){tick();clearInterval(iv);status="paused";emit("pause",{})}
    else if(status==="paused"){status="running";last=Date.now();iv=setInterval(tick,250);emit("resume",{})}
    render();
  }
  function stop(){
    if(status==="idle"||status==="ending")return;
    const wasRunning=status==="running";
    clearInterval(iv);status="ending";
    if(wasRunning)tick();
    status="idle";
    const fs=focusSec,hours=Math.min(12,Math.floor(fs/3600));
    sumEl.textContent=(planDone?"Plan complete! ":"")+"Focused for "+dur(fs);
    msgEl.textContent=pick(fs<600?MSG.short:fs<3600?MSG.mid:MSG.long);msgEl.classList.add("show");
    render();emit("stop",{focusSeconds:fs,hoursCompleted:hours,mode});
  }
  tabs.forEach(b=>b.onclick=()=>{if(status==="idle"){mode=b.dataset.mode;validate();render()}});
  const syncPat=()=>{const v=inS.value+"/"+inR.value;inPat.value=[...inPat.options].some(o=>o.value===v)?v:"custom"};
  inS.oninput=inR.oninput=()=>{syncPat();validate();render()};
  inPat.onchange=()=>{if(inPat.value!=="custom"){const [a,b]=inPat.value.split("/");inS.value=a;inR.value=b}validate();render()};
  inTot.onchange=()=>{validate();render()};
  bStart.onclick=start;bPause.onclick=pause;bStop.onclick=stop;
  validate();render();
  return {start,pause,stop};
}
return {mount};
})();
