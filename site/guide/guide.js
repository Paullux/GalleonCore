// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later
// Help centre: local search, enlarged screenshots, menu, links of the older guide. Everything works without it,
// except the search. No network request leaves the site; the search index is a file of the site.
(function () {
  "use strict";
  var languages = ["en", "fr", "de", "es"];

  // Older guide.html#section-lang links: go to the page of that section, in that language.
  var legacy = document.getElementById("guide-legacy-anchors");
  if (legacy && location.hash.length > 1) {
    try {
      var table = JSON.parse(legacy.textContent);
      var name = decodeURIComponent(location.hash.slice(1));
      if (Object.prototype.hasOwnProperty.call(table, name)) {
        var lang = name.split("-").pop();
        if (languages.indexOf(lang) >= 0) {
          try { localStorage.setItem("galleoncore-lang", lang); } catch (error) {}
        }
        location.replace(table[name]);
      }
    } catch (error) {}
  }

  // The menu is open on a wide screen, folded on a phone.
  var wide = window.matchMedia("(min-width: 801px)");
  function openMenus() {
    document.querySelectorAll("[data-guide-nav]").forEach(function (menu) { menu.open = wide.matches; });
  }
  openMenus();
  if (wide.addEventListener) wide.addEventListener("change", openMenus);

  // Search: the visible article's language decides which texts are read.
  var index = null;
  function currentLanguage() {
    var value = document.documentElement.getAttribute("lang");
    return languages.indexOf(value) >= 0 ? value : "en";
  }
  function fold(text) {
    return text.toLowerCase().normalize("NFD").replace(/[̀-ͯ]/g, "");
  }
  function snippet(text, words) {
    var folded = fold(text), at = -1;
    for (var i = 0; i < words.length && at < 0; i++) at = folded.indexOf(words[i]);
    if (at < 0) return "";
    var start = Math.max(0, at - 40);
    return (start ? "… " : "") + text.slice(start, at + 90) + " …";
  }
  function search(form, query) {
    var lang = currentLanguage();
    var words = fold(query).split(/\s+/).filter(Boolean);
    var list = form.querySelector(".guide-results");
    list.textContent = "";
    if (!words.length) return;
    var hits = index.filter(function (entry) {
      var haystack = fold(entry.title[lang] + " " + entry.text[lang]);
      return words.every(function (word) { return haystack.indexOf(word) >= 0; });
    });
    if (!hits.length) {
      var none = document.createElement("li");
      none.textContent = form.getAttribute("data-none");
      list.appendChild(none);
      return;
    }
    hits.forEach(function (entry) {
      var item = document.createElement("li"), link = document.createElement("a"), small = document.createElement("small");
      link.href = (form.getAttribute("data-index").replace(/guide\/search-index\.json$/, "")) + entry.url;
      link.textContent = entry.title[lang];
      small.textContent = entry.parcours[lang] + " · " + snippet(entry.text[lang], words);
      item.appendChild(link);
      item.appendChild(small);
      list.appendChild(item);
    });
  }
  document.querySelectorAll("[data-guide-search]").forEach(function (form) {
    var input = form.querySelector("input");
    form.hidden = false;
    form.addEventListener("submit", function (event) { event.preventDefault(); });
    input.addEventListener("input", function () {
      if (index) { search(form, input.value); return; }
      fetch(form.getAttribute("data-index"), { credentials: "omit" })
        .then(function (response) { return response.json(); })
        .then(function (data) { index = data; search(form, input.value); })
        .catch(function () { form.hidden = true; });
    });
  });

  // Enlarged screenshots: the link to the picture opens it in a dialog (focus is kept by the dialog itself).
  var box = document.querySelector(".guide-lightbox");
  if (box && typeof box.showModal === "function") {
    document.addEventListener("click", function (event) {
      var link = event.target.closest && event.target.closest("a.guide-zoom");
      if (!link) return;
      event.preventDefault();
      var picture = link.querySelector("img");
      var big = box.querySelector("img");
      big.src = link.getAttribute("href");
      big.alt = picture ? picture.alt : "";
      box.showModal();
    });
    box.addEventListener("click", function (event) { if (event.target === box) box.close(); });
  }
})();
