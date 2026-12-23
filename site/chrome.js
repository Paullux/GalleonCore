// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: GPL-3.0-or-later
(function () {
  var root = document.documentElement;
  root.classList.add("js");
  var bar = document.querySelector(".site-bar"), dock = document.querySelector(".site-dock");
  function measure() {
    if (dock) root.style.setProperty("--dock-h", dock.offsetHeight + "px");
    if (bar) root.style.setProperty("--bar-h", bar.offsetHeight + "px");
  }
  addEventListener("load", measure); addEventListener("resize", measure);
  if (window.ResizeObserver) { if (dock) new ResizeObserver(measure).observe(dock); if (bar) new ResizeObserver(measure).observe(bar); }
  measure();
  var burger = document.querySelector(".sc-burger"), nav = document.querySelector(".sc-nav");
  if (burger && nav) burger.addEventListener("click", function () { var o = nav.classList.toggle("open"); burger.setAttribute("aria-expanded", String(o)); });
  document.querySelectorAll(".sc-drop").forEach(function (d) {
    var b = d.querySelector(".sc-drop-button");
    b.addEventListener("click", function () { var o = d.classList.toggle("open"); b.setAttribute("aria-expanded", String(o)); });
  });
  document.addEventListener("keydown", function (e) { if (e.key === "Escape") document.querySelectorAll(".sc-drop.open").forEach(function (d) { d.classList.remove("open"); d.querySelector(".sc-drop-button").setAttribute("aria-expanded", "false"); }); });
  document.addEventListener("click", function (e) { document.querySelectorAll(".sc-drop.open").forEach(function (d) { if (!d.contains(e.target)) d.classList.remove("open"); }); });
  var cur = document.querySelector('.dock-tabs a[aria-current="page"]');
  if (cur && cur.scrollIntoView) cur.scrollIntoView({ block: "nearest", inline: "center" });
})();
