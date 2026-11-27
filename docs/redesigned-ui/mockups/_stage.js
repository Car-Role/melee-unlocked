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
    var strip = (!shot && document.querySelector('.note')) ? 28 : 0;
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
  addEventListener('hashchange', state);
  if (shot) {
    document.documentElement.classList.add('shot');
    var d = document.querySelector('.dev'); if (d) d.style.display = 'none';
  }
  fit();
  state();
})();
