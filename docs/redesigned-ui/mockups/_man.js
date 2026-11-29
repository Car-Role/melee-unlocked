/* Mockup round 2: the stand-in for the live 3D fighter (live-3d.md 3.4), shared by the round-2 frames.
 * An original faceted mannequin, no game art: key light from the near side, rim light in the owner's colour
 * (.rim takes --pc from the element that uses the symbol). Two cuts of the same figure:
 *   #man       300 x 330, cut at the knee (a door's bottom bar, the splash's lower third)
 *   #man-full  300 x 470, standing whole
 * The three character-select frames of round 1 carry their own inline copy of #man; this file is the same drawing. */
(function () {
  var body =
    /* far arm */
    '<path d="M198 110L222 112L240 174L216 180Z" fill="#3b4178"/><path d="M216 180L240 174L246 234L224 238Z" fill="#23275a"/>' +
    '<path d="M224 238L246 234L251 256L230 260Z" fill="#3b4178"/>' +
    '<path class="rim" d="M222 112L229 115L247 174L253 234L258 255L251 256L246 234L240 174Z"/>' +
    /* legs */
    '<path d="M108 242L132 243L118 330L90 330Z" fill="#d9ddf2"/><path d="M132 243L153 244L142 330L118 330Z" fill="#8a91bd"/>' +
    '<path d="M155 244L196 244L214 330L170 330Z" fill="#2c3168"/><path class="rim" d="M196 244L204 246L223 330L214 330Z"/>' +
    /* pelvis */
    '<path d="M116 206L152 208L150 246L106 243Z" fill="#aab0d6"/><path d="M152 208L188 208L198 246L150 246Z" fill="#3b4178"/>' +
    /* chest */
    '<path d="M88 104L150 98L157 160L152 210L116 206L102 150Z" fill="#e6e9f8"/>' +
    '<path d="M150 98L212 108L201 156L188 208L152 210L157 160Z" fill="#4a5090"/>' +
    '<path class="rim" d="M212 108L220 112L208 158L195 210L188 208L201 156Z"/>' +
    /* neck and head */
    '<path d="M134 80L158 84L162 102L132 100Z" fill="#3b4178"/>' +
    '<path d="M116 30L148 16L151 52L140 84L122 78L110 54Z" fill="#e6e9f8"/>' +
    '<path d="M148 16L174 32L176 62L154 86L140 84L151 52Z" fill="#5a61a0"/>' +
    '<path class="rim" d="M174 32L181 35L183 63L160 88L154 86L176 62Z"/>' +
    /* near arm, guard up */
    '<circle cx="96" cy="110" r="15" fill="#c5cbea"/>' +
    '<path d="M84 112L108 118L88 176L62 166Z" fill="#d9ddf2"/>' +
    '<path d="M62 162L86 182L128 144L112 124Z" fill="#8a91bd"/>' +
    '<circle cx="75" cy="171" r="13" fill="#aab0d6"/>' +
    '<path d="M108 118L126 112L140 128L130 148L112 146L104 132Z" fill="#f4f6ff"/>';
  var shins =
    '<path d="M90 330L118 330L116 440L98 440Z" fill="#c5cbea"/><path d="M118 330L142 330L134 440L116 440Z" fill="#7a81b0"/>' +
    '<path d="M96 440L134 440L138 462L76 462Z" fill="#aab0d6"/>' +
    '<path d="M170 330L214 330L218 440L186 440Z" fill="#23275a"/><path class="rim" d="M214 330L223 330L227 440L218 440Z"/>' +
    '<path d="M184 440L220 440L228 462L164 462Z" fill="#2c3168"/>';
  var svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('width', '0'); svg.setAttribute('height', '0'); svg.setAttribute('aria-hidden', 'true');
  svg.style.position = 'absolute';
  svg.innerHTML = '<symbol id="man" viewBox="0 0 300 330">' + body + '</symbol>' +
                  '<symbol id="man-full" viewBox="0 0 300 470">' + shins + body + '</symbol>';
  document.body.insertBefore(svg, document.body.firstChild);
})();
