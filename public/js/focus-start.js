/*
 * focus-start.js — the Focus Mode start screen (Owner: Zen)
 * When the page opens, the timer card sits in the middle of the meadow with
 * "Ready to focus?": choose Focus or Pomodoro (pattern and total time), then press
 * Start. The card moves to the top and the meadow keeps growing while you study.
 * Runs after focus.js has drawn the timer (see the script order in pages_focus.c).
 */
(function () {
  var box = document.getElementById('focus');
  if (!box) return;
  box.classList.add('is-idle');

  function addTitle() {
    var card = box.querySelector('.ft');
    if (!card || card.querySelector('.fs-title')) return;
    var t = document.createElement('div');
    t.className = 'fs-title';
    t.innerHTML = '<h2>Ready to focus?</h2><p>Choose Focus or Pomodoro, then press Start.</p>';
    card.insertBefore(t, card.firstChild);
  }
  /* focus.js draws the timer right after this file loads */
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', addTitle);
  else setTimeout(addTitle, 0);

  document.addEventListener('focustimer:start', function () {
    box.classList.remove('is-idle');
    var t = box.querySelector('.fs-title');
    if (t) t.remove();
  });
})();
