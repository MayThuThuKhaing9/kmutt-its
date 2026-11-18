/*
 * live.js — refreshes the live request log on the Behind the scenes page (Owner: Yuri)
 * Every 2 seconds it asks the C server for /admin/live (a piece of HTML) and
 * swaps it in, keeping open any request you had clicked on.
 */
(function () {
  var box = document.getElementById('live');
  if (!box) return;
  function refresh() {
    if (document.hidden) return;
    var open = {};
    box.querySelectorAll('details[open]').forEach(function (d) { open[d.dataset.id] = true; });
    fetch('/admin/live', { cache: 'no-store' })
      .then(function (r) { return r.ok ? r.text() : Promise.reject(r.status); })
      .then(function (html) {
        box.innerHTML = html;
        box.querySelectorAll('details').forEach(function (d) { if (open[d.dataset.id]) d.open = true; });
      })
      .catch(function () { /* server restarting: try again next time */ });
  }
  setInterval(refresh, 2000);
})();
