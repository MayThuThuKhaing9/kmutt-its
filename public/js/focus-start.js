/*
 * focus-start.js — the Focus Mode start screen (Owner: Zen)
 * A grassy meadow with bees and butterflies and a Start button. It covers the
 * garden when the page opens; Start fades it away and shows the timer.
 * Everything else (timer, saving) is unchanged: see timer.js and focus.js.
 */
(function () {
  var box = document.getElementById('focus');
  if (!box) return;

  /* Same "random" numbers every time, so the picture never jumps around. */
  function r(i) { var x = Math.sin(i * 127.1 + 311.7) * 43758.5453; return x - Math.floor(x); }

  function blade(x, y, h, i) {
    var lean = (r(i) - 0.5) * 18, c = ['#3f8f34', '#4ea33f', '#5cb548', '#367f2d'][i % 4];
    return '<path class="fs-sway" style="animation-delay:' + (-r(i + 3) * 4).toFixed(2) + 's" d="M' + x + ' ' + y +
      ' q' + (lean / 2) + ' ' + (-h / 2) + ' ' + lean + ' ' + (-h) + ' q' + (3 - lean / 2) + ' ' + (h / 2) + ' ' + (6 - lean) + ' ' + h + 'z" fill="' + c + '"/>';
  }
  function bee(x, y, k, i) {
    return '<g class="fs-bee" style="animation-delay:' + (-i * 2.3) + 's"><g transform="translate(' + x + ' ' + y + ') scale(' + k + ')">' +
      '<ellipse class="fs-wing" cx="-3" cy="-11" rx="8" ry="5" fill="#ffffff" fill-opacity=".85" stroke="#9cc3d8" stroke-width="1"/>' +
      '<ellipse class="fs-wing" cx="6" cy="-11" rx="7" ry="4.5" fill="#ffffff" fill-opacity=".85" stroke="#9cc3d8" stroke-width="1"/>' +
      '<ellipse cx="0" cy="0" rx="14" ry="10" fill="#ffcf33" stroke="#3a2a12" stroke-width="1.5"/>' +
      '<path d="M-4 -9.5v19M4 -9v18" stroke="#3a2a12" stroke-width="3.2"/>' +
      '<circle cx="13" cy="-2" r="5.5" fill="#3a2a12"/><circle cx="15" cy="-3.5" r="1.4" fill="#fff"/>' +
      '<path d="M-14 0l-5 0" stroke="#3a2a12" stroke-width="2"/></g></g>';
  }
  function butterfly(x, y, k, c1, c2, i) {
    return '<g class="fs-fly" style="animation-delay:' + (-i * 3.1) + 's"><g transform="translate(' + x + ' ' + y + ') scale(' + k + ')">' +
      '<g class="fs-flap"><path d="M0 0C-8 -22 -30 -24 -28 -6C-27 4 -12 6 0 0z" fill="' + c1 + '"/>' +
      '<path d="M0 0C-6 10 -22 22 -24 10C-25 3 -12 1 0 0z" fill="' + c2 + '"/>' +
      '<path d="M0 0C8 -22 30 -24 28 -6C27 4 12 6 0 0z" fill="' + c1 + '"/>' +
      '<path d="M0 0C6 10 22 22 24 10C25 3 12 1 0 0z" fill="' + c2 + '"/></g>' +
      '<ellipse cx="0" cy="0" rx="2.4" ry="10" fill="#3a2a12"/>' +
      '<path d="M0 -9q-4 -8 -8 -10M0 -9q4 -8 8 -10" stroke="#3a2a12" stroke-width="1.2" fill="none"/></g></g>';
  }

  var svg = '<svg class="fs-bg" viewBox="0 0 1000 700" preserveAspectRatio="xMidYMax slice" aria-hidden="true">' +
    '<defs><linearGradient id="fsSky" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#d4effc"/><stop offset="1" stop-color="#f2fbe3"/></linearGradient></defs>' +
    '<rect width="1000" height="700" fill="url(#fsSky)"/>' +
    '<path d="M0 330Q160 270 330 305T660 290T1000 300V700H0z" fill="#2f6b34" opacity=".55"/>' +
    '<path d="M0 380Q200 320 420 360T800 345T1000 365V700H0z" fill="#3c8a3c" opacity=".75"/>' +
    '<path d="M0 440Q260 395 520 425T1000 420V700H0z" fill="#58a845"/>' +
    '<path d="M0 520Q300 490 600 510T1000 505V700H0z" fill="#6fbc55"/>';
  for (var i = 0; i < 70; i++) svg += blade(-10 + i * 14.6 + r(i) * 8, 440 + r(i + 1) * 40, 22 + r(i + 2) * 22, i);
  for (i = 0; i < 90; i++) svg += blade(-10 + i * 11.3 + r(i + 50) * 6, 600 + r(i + 51) * 30, 34 + r(i + 52) * 30, i + 50);
  for (i = 0; i < 110; i++) svg += blade(-10 + i * 9.3 + r(i + 200) * 5, 704, 60 + r(i + 201) * 60, i + 200);
  svg += bee(220, 250, 1.1, 0) + bee(700, 200, 0.9, 1) + bee(470, 330, 0.8, 2) + bee(860, 300, 1, 3);
  svg += butterfly(140, 360, 1.1, '#f6a53a', '#f8c66d', 0) + butterfly(600, 260, 1, '#7fb4f5', '#b5d5fb', 1) +
         butterfly(820, 400, 1.2, '#f58ab4', '#f9bdd6', 2) + butterfly(360, 180, 0.8, '#b48ef0', '#d4c0f8', 3);
  svg += '</svg>';

  var start = document.createElement('div');
  start.className = 'fs-start';
  start.innerHTML = svg +
    '<div class="fs-card"><h2>Ready to focus?</h2>' +
    '<p>Choose Focus or Pomodoro, then study while your garden grows.</p>' +
    '<button type="button" class="fs-go">Start</button></div>';
  box.appendChild(start);

  start.querySelector('.fs-go').addEventListener('click', function () {
    start.classList.add('out');
    setTimeout(function () { start.remove(); }, 500);
    var first = box.querySelector('.ft-modes button.on') || box.querySelector('.ft-start');
    if (first) first.focus();
  });
})();
