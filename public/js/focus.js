/*
 * focus.js — Focus Mode: connects the garden timer to our C server (Owner: Zen)
 * Replaces the garden's app.js. The garden pieces live in public/js/garden/:
 *   flowers.js (artwork) · garden.js (the meadow) · timer.js (Focus / Pomodoro timer)
 *   collection.js (My flower collection)
 * All the saving and checking happens in C:
 *   1. Start → POST /focus/start     (C notes the start time on the server, gives a ticket)
 *   2. Stop  → POST /focus/complete  (C checks the time, saves 1 line to data/focus.txt,
 *                                     adds Focus XP and works out the flower collection)
 *   Leaving the page while the timer runs also saves the session so far.
 */
(function () {
  var box = document.getElementById('focus');
  if (!box) return;
  var demo = box.dataset.demo === '1';
  var status = document.getElementById('garden-status');
  var form = document.getElementById('done-form');
  var ticket = '', ticketWait = null, running = false, pending = false, saving = false, lastSeconds = 0, lastMode = 'focus';

  Garden.mount(document.getElementById('scene'));
  FocusTimer.mount(document.getElementById('timer'), demo ? { speed: 60 } : {});   /* presentation: 1 hour in 1 minute */
  FlowerCollection.mount(document.getElementById('collection'));

  function say(text) { status.textContent = text; status.hidden = !text; }

  document.addEventListener('focustimer:start', function (e) {
    Garden.setProgress(0);
    running = true; ticket = ''; lastMode = e.detail.mode;
    say('');
    ticketWait = fetch('/focus/start', { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' }, body: demo ? 'demo=1' : '' })
      .then(function (r) { return r.json(); })
      .then(function (d) { if (!d.ticket) throw new Error(d.error || 'Could not start'); ticket = d.ticket; })
      .catch(function (err) { say(err.message + '. This session can’t be saved: reload the page and start again.'); });
  });
  document.addEventListener('focustimer:tick', function (e) {
    lastSeconds = e.detail.focusSeconds;
    Garden.setProgress(e.detail.focusSeconds);
  });
  document.addEventListener('focustimer:stop', function (e) {
    running = false; pending = true;
    lastSeconds = e.detail.focusSeconds;
    say('Saving your session…');
    Promise.resolve(ticketWait).then(function () {
      if (!ticket || saving) return;
      document.getElementById('f-ticket').value = ticket;
      document.getElementById('f-seconds').value = Math.floor(lastSeconds);
      document.getElementById('f-mode').value = lastMode;
      saving = true;
      setTimeout(function () { form.submit(); }, demo ? 1200 : 2500);   /* let the kind message show first */
    });
  });

  /* Warn before leaving mid-session; if they leave anyway, save what they did. */
  window.addEventListener('beforeunload', function (e) { if (running && !saving) { e.preventDefault(); e.returnValue = ''; } });
  window.addEventListener('pagehide', function () {
    if (!(running || pending) || saving || !ticket || !navigator.sendBeacon) return;
    var data = new URLSearchParams({ ticket: ticket, focus_seconds: String(Math.floor(lastSeconds)), mode: lastMode, left: '1' });
    navigator.sendBeacon('/focus/complete', data);
    saving = true;
  });
})();
