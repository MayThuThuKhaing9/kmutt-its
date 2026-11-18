/*
 * focus.js — the Focus Mode countdown (Owner: Zen)
 * This is one of only two small JavaScript files. All the saving and checking
 * happens in C on the server: this file only counts down and grows the tree.
 *   1. Start  → POST /focus/start     (C notes the start time, gives a ticket)
 *   2. Time up → POST /focus/complete (C checks the time and saves the session)
 */
(function () {
  var card = document.getElementById('focus');
  if (!card) return;
  var minutes = Number(card.dataset.minutes);
  var demo = card.dataset.demo === '1';
  var total = minutes * (demo ? 1 : 60);          // seconds on the clock
  var startBtn = document.getElementById('start');
  var giveUp = document.getElementById('giveup');
  var timeEl = document.getElementById('time');
  var status = document.getElementById('status');
  var ring = document.getElementById('ring');
  var stages = card.querySelectorAll('.tree-stage');
  var timer = null, startedAt = 0;

  function show(stage) {
    stages.forEach(function (s) { s.classList.toggle('on', Number(s.dataset.stage) === stage); });
  }
  function draw(left) {
    var shown = demo ? left * 60 : left;            // presentation mode shows real minutes
    var m = Math.floor(shown / 60), s = Math.floor(shown % 60);
    timeEl.textContent = String(m).padStart(2, '0') + ':' + String(s).padStart(2, '0');
    var done = 1 - left / total;
    ring.style.strokeDashoffset = String(578 * (1 - done));
    show(done >= 1 ? 4 : done >= 0.75 ? 3 : done >= 0.4 ? 2 : done >= 0.1 ? 1 : 0);
  }
  function tick() {
    var left = Math.max(0, total - (Date.now() - startedAt) / 1000);
    draw(left);
    if (left <= 0) {
      clearInterval(timer);
      status.textContent = 'Done! Saving your session…';
      giveUp.hidden = true;
      document.getElementById('done-form').submit();
    }
  }

  startBtn.addEventListener('click', function () {
    startBtn.disabled = true;
    status.textContent = 'Starting…';
    var body = 'minutes=' + minutes + (demo ? '&demo=1' : '');
    fetch('/focus/start', { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' }, body: body })
      .then(function (r) { return r.json(); })
      .then(function (data) {
        if (!data.ticket) throw new Error(data.error || 'Could not start');
        document.getElementById('ticket').value = data.ticket;
        startedAt = Date.now();
        startBtn.hidden = true;
        giveUp.hidden = false;
        status.textContent = 'Focusing… keep this tab open.';
        card.querySelectorAll('.preset').forEach(function (p) { p.setAttribute('aria-disabled', 'true'); p.style.pointerEvents = 'none'; p.style.opacity = '.5'; });
        tick();
        timer = setInterval(tick, 250);
      })
      .catch(function (e) { startBtn.disabled = false; status.textContent = e.message + '. Try again.'; });
  });

  giveUp.addEventListener('click', function () {
    clearInterval(timer);
    show(5);
    timer = null;
    giveUp.hidden = true;
    status.innerHTML = 'The tree wilted. This session was not saved. <a href="">Try again</a>';
  });

  window.addEventListener('beforeunload', function (e) {
    if (timer && !giveUp.hidden) { e.preventDefault(); e.returnValue = ''; }
  });
})();
