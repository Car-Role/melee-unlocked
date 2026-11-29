/* Mockup round 3: item stand-ins for the item switch (rules.html). Original flat solids, no game art.
 *   #i-a .. #i-f   six plain solids, 40 x 40, drawn in currentColor.
 * An element with data-item="a" gets the svg written for it. Series emblems and stock icons are not here: they are
 * designer A's stand-ins (_emblems.js and .stock.k1 to .k4 in _system.css), so the set has one of each. */
(function () {
  var I = {
    a: '<path d="M20 5L33 13V27L20 35L7 27V13Z" fill="currentColor"/><path d="M20 5L33 13L20 21L7 13Z" fill="#05060F" fill-opacity="0.28"/>',
    b: '<circle cx="20" cy="20" r="14" fill="currentColor"/><circle cx="20" cy="20" r="6" fill="#05060F" fill-opacity="0.35"/>',
    c: '<path d="M8 30L26 6L32 10L16 34Z" fill="currentColor"/><path d="M8 30L16 34L12 36L6 34Z" fill="#05060F" fill-opacity="0.35"/>',
    d: '<path d="M6 14H34V30H6Z" fill="currentColor"/><path d="M6 14L12 8H28L34 14Z" fill="#05060F" fill-opacity="0.28"/>',
    e: '<path d="M20 4L24 15L36 16L27 24L30 36L20 29L10 36L13 24L4 16L16 15Z" fill="currentColor"/>',
    f: '<path d="M20 6C28 6 34 12 34 19H6C6 12 12 6 20 6Z" fill="currentColor"/><path d="M15 21H25V34H15Z" fill="currentColor" fill-opacity="0.6"/>'
  };
  var out = '', k;
  for (k in I) out += '<symbol id="i-' + k + '" viewBox="0 0 40 40">' + I[k] + '</symbol>';
  var svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('width', '0'); svg.setAttribute('height', '0'); svg.setAttribute('aria-hidden', 'true');
  svg.style.position = 'absolute';
  svg.innerHTML = out;
  document.body.insertBefore(svg, document.body.firstChild);
  function fill(attr, pre, vb) {
    Array.prototype.forEach.call(document.querySelectorAll('[' + attr + ']'), function (el) {
      el.innerHTML = '<svg viewBox="0 0 ' + vb + ' ' + vb + '"><use href="#' + pre + el.getAttribute(attr) + '"/></svg>';
    });
  }
  window.ruiMarks = function () { fill('data-item', 'i-', 40); };
  window.ruiMarks();
})();
