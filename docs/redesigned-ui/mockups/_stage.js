/* Fits the fixed style frame (1920x1080, or 1440x1080 for 4:3 frames) to the window and mirrors location.hash onto
 * <body class> with an "s-" prefix (hud.html#bright -> body.s-bright), so states can be linked and captured headlessly.
 * Classes already written on <body> in the file are kept. ?shot = deterministic capture: no caption strip, no dev
 * toolbar, every animation at its resting state. No other behaviour. */
(function () {
  var s = document.querySelector('.stage');
  var shot = /[?&]shot/.test(location.search);
  var base = document.body.className;
  function fit() {
    var w = s.offsetWidth, h = s.offsetHeight;
    var strip = (!shot && !/[?&]at=/.test(location.search) && document.querySelector('.note')) ? 28 : 0;
    var k = Math.min(innerWidth / w, (innerHeight - strip) / h);
    s.style.transform = 'scale(' + k + ')';
    s.style.left = ((innerWidth - w * k) / 2) + 'px';
    s.style.top = ((innerHeight - strip - h * k) / 2) + 'px';
  }
  function state() {
    var t = decodeURIComponent(location.hash.slice(1)).replace(/[^a-z0-9 -]/gi, '').split(' ');
    document.body.className = (base + ' ' + t.filter(Boolean).map(function (x) { return 's-' + x; }).join(' ')).trim();
  }
  addEventListener('resize', fit);
  addEventListener('hashchange', function () { state(); fit(); });
  if (shot) {
    document.documentElement.classList.add('shot');
    var d = document.querySelector('.dev'); if (d) d.style.display = 'none';
  }
  /* ?at=<ms>: every CSS animation is paused at that many milliseconds after the page's frame 0 (delays included), so a
     frame can be captured in the middle of its own entrance. No caption strip, no dev toolbar. Used by motion.html. */
  var at = /[?&]at=(-?\d+)/.exec(location.search);
  if (at) {
    document.documentElement.classList.add('at');
    var n = document.querySelector('.note'); if (n) n.style.display = 'none';
    var d2 = document.querySelector('.dev'); if (d2) d2.style.display = 'none';
    var freeze = function () { document.getAnimations().forEach(function (a) { a.pause(); a.currentTime = +at[1]; }); };
    addEventListener('load', function () { freeze(); setTimeout(freeze, 0); setTimeout(freeze, 60); });
    addEventListener('hashchange', function () { setTimeout(freeze, 0); });
  }
  state();
  fit();
})();
