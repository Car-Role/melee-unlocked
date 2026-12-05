/* Mockup round 3: stand-ins for the series emblems (DIRECTION 3.8, 6.5, 6.10). The game's own emblems are disc art and
 * are decoded from the player's disc at runtime; these four are original flat marks that resemble none of them.
 * Use: <svg class="em"><use href="#em1"/></svg>; the mark takes the text colour. */
(function () {
  var svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('width', '0'); svg.setAttribute('height', '0'); svg.setAttribute('aria-hidden', 'true');
  svg.style.position = 'absolute';
  svg.innerHTML =
    '<symbol id="em1" viewBox="0 0 32 32"><path fill-rule="evenodd" d="M16 1a15 15 0 1 0 0 30a15 15 0 0 0 0-30zm0 4.5a10.5 10.5 0 1 1 0 21a10.5 10.5 0 0 1 0-21z"/><path d="M16 8.5l7.5 7.5-7.5 7.5-7.5-7.5z"/></symbol>' +
    '<symbol id="em2" viewBox="0 0 32 32"><path d="M3 12L16 2l13 10v5L16 7 3 17zM3 20l13-10 13 10v5L16 15 3 25zM8 30l8-6 8 6z"/></symbol>' +
    '<symbol id="em3" viewBox="0 0 32 32"><path fill-rule="evenodd" d="M16 1l13 7.5v15L16 31 3 23.5v-15zm0 9a6 6 0 1 0 0 12a6 6 0 0 0 0-12z"/></symbol>' +
    '<symbol id="em4" viewBox="0 0 32 32"><path d="M16 1l6.5 6.5L16 14 9.5 7.5zM24.5 9.5L31 16l-6.500 6.5L18 16zM7.5 9.5L14 16l-6.500 6.5L1 16zM16 18l6.500 6.5L16 31l-6.500-6.5z"/></symbol>';
  document.body.insertBefore(svg, document.body.firstChild);
})();
