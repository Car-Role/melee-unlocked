/* Fits the fixed 1920x1080 style frame to the window and mirrors location.hash onto <body class> with an
 * "s-" prefix (hud.html#bright -> body.s-bright), so states can be linked and captured headlessly. No other behaviour. */
(function () {
  var s = document.querySelector('.stage');
  function fit() {
    var k = Math.min(innerWidth / 1920, innerHeight / 1080);
    s.style.transform = 'scale(' + k + ')';
    s.style.left = ((innerWidth - 1920 * k) / 2) + 'px';
    s.style.top = ((innerHeight - 1080 * k) / 2) + 'px';
  }
  function state() {
    var t = decodeURIComponent(location.hash.slice(1)).replace(/[^a-z0-9 -]/gi, '').split(' ');
    document.body.className = t.filter(Boolean).map(function (x) { return 's-' + x; }).join(' ');
  }
  addEventListener('resize', fit);
  addEventListener('hashchange', state);
  // ?shot = deterministic capture: hide the dev toolbar and jump every animation to its resting state
  if (/[?&]shot/.test(location.search)) {
    document.documentElement.classList.add('shot');
    var d = document.querySelector('.dev'); if (d) d.style.display = 'none';
  }
  fit();
  state();
})();
