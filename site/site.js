// The sign for the system you are on gets its yellow strip; the districts change the picture above them.
(function () {
  var ua = navigator.userAgent, os = /Android/.test(ua) ? 'android' : /Windows/.test(ua) ? 'windows' : /Linux|X11/.test(ua) ? 'linux' : '';
  var mine = os && document.querySelector('.get[data-os="' + os + '"]'); if (mine) mine.classList.add('yours');
  var img = document.getElementById('dimg'), name = document.getElementById('dname'), text = document.getElementById('dtext'), all = document.querySelectorAll('.route button');
  all.forEach(function (b) {
    b.addEventListener('click', function () {
      all.forEach(function (o) { o.setAttribute('aria-pressed', o === b); });
      img.src = 'img/' + b.dataset.img + '.webp'; img.alt = b.dataset.name + ', in the game'; name.textContent = b.dataset.name; text.textContent = b.dataset.text;
    });
  });
})();
