/* SPDX-FileCopyrightText: 2026 Paul Woisard */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Home hero: shows the description of the Stream Deck key under the pointer or the keyboard focus, to the left of that key. */
(function () {
  "use strict";
  var hot = document.querySelector(".hx-hot");
  var tip = document.querySelector(".hx-tip");
  if (!hot || !tip) return;
  var hero = hot.parentNode;
  function show(key) {
    tip.querySelectorAll(".hx-tipbody").forEach(function (body) { body.classList.toggle("on", body.dataset.k === key.dataset.k); });
    tip.hidden = false;
    var k = key.getBoundingClientRect(), h = hero.getBoundingClientRect();
    tip.style.left = Math.max(k.left - h.left - 14, tip.offsetWidth + 8) + "px";
    tip.style.top = (k.top + k.height / 2 - h.top) + "px";
  }
  function hide() { tip.hidden = true; }
  hot.querySelectorAll(".hx-key").forEach(function (key) {
    key.addEventListener("mouseenter", function () { show(key); });
    key.addEventListener("focus", function () { show(key); });
    key.addEventListener("mouseleave", hide);
    key.addEventListener("blur", hide);
  });
})();
