/* Mockup round 3 (designer B): a frame that sits over another screen loads that screen itself in <iframe class="g-under">.
 * _stage.js fits a frame once, before it has read its state from the hash, and again on resize; a 4:3 screen (#r43) inside
 * an iframe therefore needs one resize after it has loaded to take its 1440u canvas. This nudges the iframe's height by 1u
 * and back. It reads and changes nothing inside the screen underneath. */
(function () {
  Array.prototype.forEach.call(document.querySelectorAll('iframe.g-under'), function (el) {
    el.addEventListener('load', function () {
      el.style.height = '1081px';
      setTimeout(function () { el.style.height = ''; }, 30);
    });
  });
})();
