/* Study progress tracker: plain JavaScript, no CSS.
 *
 * What it does on every page of this folder:
 *   - content pages get "Read" and "Mark for review" checkboxes, an optional review note,
 *     a "review this section" button on every section heading, and a "next page" link at the bottom;
 *   - every page shows an overall progress bar and a link to progress.html (the dashboard);
 *   - links to pages you've read get a check mark (read) or a star (marked for review).
 *
 * Marks are stored in this browser's localStorage. Optional sync (set up on progress.html) keeps a copy
 * in a secret GitHub Gist so the same marks show on every device; changes are merged per page/section,
 * newest wins. Back them up from progress.html (Export). After adding or renaming files, run:
 * python3 progress_build.py
 */
(function () {
  "use strict";

  var D = window.PROGRESS_DATA || { site: "site", items: [] };
  var KEY = D.site + ":progress:v1";
  var me = document.currentScript;
  var ROOT = new URL(".", me ? me.src : location.href);

  /* ---------- storage ---------- */
  var storageOK = true;
  try { localStorage.setItem(KEY + ":test", "1"); localStorage.removeItem(KEY + ":test"); }
  catch (e) { storageOK = false; }

  function norm(s) {
    if (!s || typeof s !== "object") s = {};
    ["pages", "sections", "gone", "cards", "pyq"].forEach(function (f) { if (!s[f] || typeof s[f] !== "object") s[f] = {}; });
    return s;
  }
  function load() {
    var s;
    try { s = JSON.parse(localStorage.getItem(KEY) || "{}"); } catch (e) { s = {}; }
    return norm(s);
  }
  function rawSave(s) {
    try { localStorage.setItem(KEY, JSON.stringify(s)); } catch (e) { storageOK = false; }
  }
  /* Every page/section record carries a change time (u or at) and every removal leaves a dated
     "gone" marker, so two devices' marks can be merged record by record, newest first. */
  function same(a, b) {
    var x = {}, y = {};
    Object.keys(a || {}).forEach(function (k) { if (k !== "u") x[k] = a[k]; });
    Object.keys(b || {}).forEach(function (k) { if (k !== "u") y[k] = b[k]; });
    return JSON.stringify(x, Object.keys(x).sort()) === JSON.stringify(y, Object.keys(y).sort());
  }
  function save(s) {
    s = norm(s);
    var old = load(), now = Date.now();
    KINDS.forEach(function (kp) {
      var f = kp[0], pre = kp[1];
      Object.keys(s[f]).forEach(function (k) {
        var a = s[f][k], b = old[f][k];
        if (!b || !same(a, b)) a.u = now; else if (!a.u && b.u) a.u = b.u;
        delete s.gone[pre + k];
      });
      Object.keys(old[f]).forEach(function (k) { if (!s[f][k]) s.gone[pre + k] = now; });
    });
    rawSave(s);
    Sync.changed();
  }
  /* record kinds that are merged between devices: page marks, section marks, and (gate-ful) flashcards and PYQ log */
  var KINDS = [["pages", "p:"], ["sections", "s:"], ["cards", "c:"], ["pyq", "q:"]];
  function ver(r) { return (r && (r.u || r.at || r.read || r.review || r.seen)) || 0; }
  function merge(a, b) {
    a = norm(a); b = norm(b);
    var out = norm({}), yearAgo = Date.now() - 365 * 864e5;
    [a, b].forEach(function (x) {
      Object.keys(x.gone).forEach(function (k) { if (!(out.gone[k] >= x.gone[k]) && x.gone[k] > yearAgo) out.gone[k] = x.gone[k]; });
    });
    KINDS.forEach(function (kp) {
      var f = kp[0], pre = kp[1], keys = {};
      Object.keys(a[f]).concat(Object.keys(b[f])).forEach(function (k) { keys[k] = 1; });
      Object.keys(keys).forEach(function (k) {
        var ra = a[f][k], rb = b[f][k], r = !ra ? rb : !rb ? ra : (ver(rb) > ver(ra) ? rb : ra);
        if (out.gone[pre + k] >= ver(r)) return;
        delete out.gone[pre + k];
        out[f][k] = r;
      });
    });
    var la = a.last, lb = b.last;
    out.last = !la ? lb : !lb ? la : (lb.t > la.t ? lb : la);
    if (!out.last) delete out.last;
    return out;
  }

  /* ---------- optional sync through a secret GitHub Gist ---------- */
  var Sync = (function () {
    var CFG = "ful-sync:v1", FILE = D.site + ".json", API = "https://api.github.com";
    var timer = null, busy = false, again = false, listeners = [];
    var state = { msg: "", ok: true, at: 0 };
    function cfg() { try { return JSON.parse(localStorage.getItem(CFG) || "null"); } catch (e) { return null; } }
    function setCfg(c) { if (c) localStorage.setItem(CFG, JSON.stringify(c)); else localStorage.removeItem(CFG); }
    function status(msg, ok) { state.msg = msg; state.ok = ok; if (ok) state.at = Date.now(); listeners.forEach(function (f) { f(state); }); }
    function api(path, opts) {
      var c = cfg();
      opts = opts || {};
      opts.cache = "no-store";
      opts.headers = { "Authorization": "Bearer " + (opts.token || c.token), "Accept": "application/vnd.github+json" };
      if (opts.body) opts.headers["Content-Type"] = "application/json";
      return fetch(API + path, opts).then(function (r) {
        if (!r.ok) throw new Error(r.status === 401 ? "the token was rejected (expired or wrong?)" : r.status === 404 ? "sync gist not found" : "GitHub said " + r.status);
        return r.json();
      });
    }
    function remoteOf(g) {
      var f = g.files && g.files[FILE];
      if (!f || !f.content) return norm({});
      try { return norm(JSON.parse(f.content)); } catch (e) { return norm({}); }
    }
    function body(s) { var files = {}; files[FILE] = { content: JSON.stringify(s) }; return JSON.stringify({ files: files }); }
    function run() {
      var c = cfg();
      if (!c || !c.gist) return Promise.resolve();
      if (busy) { again = true; return Promise.resolve(); }
      busy = true;
      status("syncing\u2026", true);
      return api("/gists/" + c.gist).then(function (g) {
        var remote = remoteOf(g), local = load(), m = merge(local, remote);
        rawSave(m);
        localStorage.setItem(KEY + ":remote", JSON.stringify(m));
        localStorage.removeItem(KEY + ":dirty");
        localStorage.setItem(KEY + ":pulled", String(Date.now()));
        refresh();
        if (JSON.stringify(merge(m, norm({}))) !== JSON.stringify(merge(remote, norm({}))))
          return api("/gists/" + c.gist, { method: "PATCH", body: body(m) });
      }).then(function () {
        status("synced " + new Date().toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" }), true);
      }, function (e) {
        status("sync failed: " + (e && e.message === "Failed to fetch" ? "offline? will retry" : e.message), false);
      }).then(function () {
        busy = false;
        if (again) { again = false; run(); }
      });
    }
    return {
      on: function () { return !!(cfg() && cfg().gist); },
      state: state,
      listen: function (f) { listeners.push(f); },
      run: run,
      changed: function () {
        if (!this.on()) return;
        try { localStorage.setItem(KEY + ":dirty", "1"); } catch (e) {}
        clearTimeout(timer);
        timer = setTimeout(run, 1500);
      },
      maybePull: function () {
        if (!this.on()) return;
        var last = +localStorage.getItem(KEY + ":pulled") || 0;
        if (localStorage.getItem(KEY + ":dirty") || Date.now() - last > 15000) run();
      },
      /* leaving the page with unsent changes: send them now (merged with the last copy we fetched) */
      flush: function () {
        var c = cfg();
        if (!c || !c.gist || !localStorage.getItem(KEY + ":dirty")) return;
        clearTimeout(timer);
        var cached; try { cached = JSON.parse(localStorage.getItem(KEY + ":remote") || "{}"); } catch (e) { cached = {}; }
        var m = merge(load(), cached);
        try {
          fetch(API + "/gists/" + c.gist, { method: "PATCH", keepalive: true, body: body(m),
            headers: { "Authorization": "Bearer " + c.token, "Accept": "application/vnd.github+json", "Content-Type": "application/json" } });
          localStorage.setItem(KEY + ":remote", JSON.stringify(m));
          localStorage.removeItem(KEY + ":dirty");
        } catch (e) {}
      },
      connect: function (token) {
        token = (token || "").trim();
        if (!token) return Promise.reject(new Error("paste a token first"));
        var DESC = "study-progress-sync";
        return api("/gists?per_page=100", { token: token }).then(function (list) {
          var found = list.filter(function (g) { return g.description === DESC; })[0];
          if (found) return found;
          return api("/gists", { token: token, method: "POST", body: JSON.stringify({ description: DESC, "public": false,
            files: { "README.md": { content: "Progress marks for my study notes, written by their progress tracker. Don't edit by hand." } } }) });
        }).then(function (g) { setCfg({ token: token, gist: g.id }); return run(); });
      },
      disconnect: function () { setCfg(null); localStorage.removeItem(KEY + ":dirty"); status("", true); }
    };
  })();
  function entry(s, k) { return s.pages[k] || (s.pages[k] = {}); }
  function tidy(s, k) {
    var p = s.pages[k];
    if (p && !p.read && !p.review && !p.seen && !p.note) delete s.pages[k];
  }
  function update(fn) { var s = load(); fn(s); save(s); refresh(); }

  /* ---------- paths and items ---------- */
  function keyOf(href) {
    var u;
    try { u = new URL(href, location.href); } catch (e) { return null; }
    if (u.protocol !== ROOT.protocol || u.host !== ROOT.host) return null;
    var p = decodeURIComponent(u.pathname), r = decodeURIComponent(ROOT.pathname);
    if (p.indexOf(r) !== 0) return null;
    var k = p.slice(r.length);
    if (k === "" || k.charAt(k.length - 1) === "/") k += "index.html";
    return k;
  }
  function urlOf(k) { return viewUrl(new URL(k.split("/").map(encodeURIComponent).join("/"), ROOT).href); }

  /* On GitHub Pages, files that aren't web pages (.md, .cpp, .ipynb, ...) and folders would download or 404,
     so links to them open GitHub's file viewer instead (renders Markdown and notebooks, works on phones). */
  var GH = (function () {
    var m = /^([a-z0-9-]+)\.github\.io$/i.exec(location.hostname);
    if (!m) return null;
    var repo = location.pathname.split("/")[1];
    return repo ? { owner: m[1], repo: repo } : null;
  })();
  function viewUrl(href) {
    if (!GH) return href;
    var u;
    try { u = new URL(href, location.href); } catch (e) { return href; }
    if (u.host !== location.host) return href;
    var path = decodeURIComponent(u.pathname), base = "/" + GH.repo + "/";
    if (path.indexOf(base) !== 0) return href;
    var rest = path.slice(base.length), last = rest.split("/").pop();
    var gh = "https://github.com/" + GH.owner + "/" + GH.repo;
    if (rest === "" || /\.html?$/i.test(last)) return href;
    if (last === "" || last.indexOf(".") < 0) return gh + "/tree/main/" + rest.replace(/\/$/, "");
    return gh + "/blob/main/" + rest + u.hash;
  }

  var byKey = {}, groups = [], groupItems = {};
  D.items.forEach(function (it) {
    byKey[it.k] = it;
    if (!groupItems[it.g]) { groupItems[it.g] = []; groups.push(it.g); }
    groupItems[it.g].push(it);
  });
  function count(s, list) {
    var c = { read: 0, review: 0, total: list.length };
    list.forEach(function (it) {
      var p = s.pages[it.k];
      if (p && p.read) c.read++;
      if (p && p.review) c.review++;
    });
    return c;
  }
  function sectionCount(s) { return Object.keys(s.sections).length; }
  function pct(a, b) { return b ? Math.round(100 * a / b) : 0; }
  function day(t) { return t ? new Date(t).toLocaleDateString() : ""; }
  function nextItem(it) {
    var list = groupItems[it.g], i = list.indexOf(it);
    return i >= 0 && i + 1 < list.length ? list[i + 1] : null;
  }
  function firstUnread(s, list) {
    for (var i = 0; i < list.length; i++) { var p = s.pages[list[i].k]; if (!p || !p.read) return list[i]; }
    return null;
  }

  /* small API for other tools on the page (flashcards, PYQ tracker): their records are stored
     in the same state, so they get the same backup and device sync */
  window.PT = {
    site: D.site,
    load: load,
    update: function (fn) { update(fn); },
    onChange: function (f) { refreshers.push(f); },
    sync: Sync
  };

  /* ---------- tiny DOM helper ---------- */
  function el(tag, attrs, kids) {
    var e = document.createElement(tag);
    if (attrs) Object.keys(attrs).forEach(function (a) {
      var v = attrs[a];
      if (a === "text") e.textContent = v;
      else if (a === "on") Object.keys(v).forEach(function (ev) { e.addEventListener(ev, v[ev]); });
      else if (v === true) e.setAttribute(a, "");
      else if (v !== false && v != null) e.setAttribute(a, v);
    });
    (kids || []).forEach(function (c) {
      if (c != null) e.appendChild(typeof c === "string" ? document.createTextNode(c) : c);
    });
    return e;
  }
  function link(k, text, hash) { return el("a", { href: urlOf(k) + (hash ? "#" + hash : "") }, [text]); }

  var here = keyOf(location.href);
  var item = byKey[here] || null;
  var isDashboard = here === "progress.html";
  var refreshers = [];
  function refresh() { var s = load(); refreshers.forEach(function (f) { f(s); }); }

  /* ---------- record the visit ---------- */
  if (item) {
    var s0 = load();
    var e0 = entry(s0, here);
    if (!e0.seen) e0.seen = Date.now();
    s0.last = { k: here, t: Date.now() };
    save(s0);
  }

  /* ---------- annotate links to tracked pages (check = read, star = for review) ---------- */
  var links = [];
  Array.prototype.forEach.call(document.querySelectorAll("a[href]"), function (a) {
    var k = keyOf(a.href);
    var v = viewUrl(a.href);
    if (v !== a.href) a.href = v;
    if (k && byKey[k] && k !== here) {
      var mark = el("small");
      a.parentNode.insertBefore(mark, a.nextSibling);
      links.push({ k: k, mark: mark });
    }
  });
  refreshers.push(function (s) {
    links.forEach(function (l) {
      var p = s.pages[l.k] || {};
      l.mark.textContent = (p.read ? " \u2713" : "") + (p.review ? " \u2605" : "");
      l.mark.title = (p.read ? "read " + day(p.read) : "") + (p.review ? " marked for review" : "");
    });
  });

  /* ---------- section headings: "review this section" ---------- */
  var sections = [];
  if (item) {
    var used = {};
    Array.prototype.forEach.call(document.querySelectorAll("h2, [data-mark]"), function (h) {
      var title = h.textContent.replace(/\s+/g, " ").trim();
      var id = h.id;
      if (!id) {
        id = title.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-+|-+$/g, "").slice(0, 60) || "section";
        var base = id, n = 2;
        while (used[id] || document.getElementById(id)) id = base + "-" + n++;
        h.id = id;
      }
      used[id] = true;
      var sk = here + "#" + id;
      var b = el("button", { type: "button", title: "Add or remove this section from your review queue", on: { click: function () {
        update(function (s) {
          if (s.sections[sk]) delete s.sections[sk];
          else s.sections[sk] = { t: title, at: Date.now() };
        });
      } } });
      h.appendChild(document.createTextNode(" "));
      h.appendChild(b);
      sections.push({ k: sk, b: b, what: h.hasAttribute("data-mark") ? "question" : "section" });
    });
    refreshers.push(function (s) {
      sections.forEach(function (x) {
        x.b.textContent = s.sections[x.k] ? "\u2605 in review queue (remove)" : "\u2606 review this " + x.what;
      });
    });
    if (location.hash) {
      var target = document.getElementById(decodeURIComponent(location.hash.slice(1)));
      if (target) target.scrollIntoView();
    }
  }

  /* ---------- top bar ---------- */
  function overallBits() {
    var bar = el("progress", { max: "1", value: "0" });
    var txt = el("span");
    refreshers.push(function (s) {
      var c = count(s, D.items), sc = sectionCount(s);
      bar.max = c.total || 1; bar.value = c.read;
      txt.textContent = " " + c.read + "/" + c.total + " read (" + pct(c.read, c.total) + "%) \u00b7 " +
        (c.review + sc) + " in review queue ";
    });
    return [el("b", { text: "Progress: " }), bar, txt, syncSpan()];
  }
  function syncSpan() {
    var sp = el("small");
    function show(st) { sp.textContent = Sync.on() && st.msg ? "(" + st.msg + ") " : ""; }
    Sync.listen(show); show(Sync.state);
    return sp;
  }
  var dashLink = el("a", { href: urlOf("progress.html") }, ["My progress (dashboard)"]);
  var warn = storageOK ? null : el("p", null, [el("b", { text: "Your browser is blocking local storage, so marks can't be saved. " }),
    "Try Chrome or Edge, or serve this folder: python3 -m http.server 8000 and open http://localhost:8000"]);

  if (item && !isDashboard) {
    var readBox = el("input", { type: "checkbox", on: { change: function () {
      var v = this.checked;
      update(function (s) { var e = entry(s, here); if (v) e.read = Date.now(); else delete e.read; tidy(s, here); });
    } } });
    var revBox = el("input", { type: "checkbox", on: { change: function () {
      var v = this.checked;
      update(function (s) {
        var e = entry(s, here);
        if (v) e.review = Date.now(); else { delete e.review; delete e.note; }
        tidy(s, here);
      });
    } } });
    var noteIn = el("input", { type: "text", size: "70", placeholder: "what to revisit (optional)", on: { input: function () {
      var v = this.value, s = load(), e = entry(s, here);
      if (v) e.note = v; else delete e.note;
      save(s);
    } } });
    var noteP = el("p", null, ["Review note: ", noteIn]);
    var topBar = el("p", null, [
      el("label", null, [readBox, " Read"]), " \u00a0 ",
      el("label", null, [revBox, " Mark for review"]), " \u00a0|\u00a0 "
    ].concat(overallBits(), [" | ", dashLink]));

    var nx = nextItem(item);
    var bottomBtn = el("button", { type: "button", on: { click: function () {
      var wasRead = !!(load().pages[here] || {}).read;
      update(function (s) { var e = entry(s, here); if (wasRead) delete e.read; else e.read = Date.now(); tidy(s, here); });
    } } });
    var bottom = el("p", null, [
      el("b", { text: "Finished? " }), bottomBtn, " \u00a0 ",
      nx ? el("span", null, ["Next in \u201c" + item.g + "\u201d: ", link(nx.k, nx.t + " \u2192")])
         : el("span", null, ["Last item in \u201c" + item.g + "\u201d. ", el("a", { href: urlOf("progress.html") }, ["Back to My progress"])])
    ]);
    refreshers.push(function (s) {
      var p = s.pages[here] || {};
      readBox.checked = !!p.read;
      revBox.checked = !!p.review;
      noteP.hidden = !p.review;
      if (document.activeElement !== noteIn) noteIn.value = p.note || "";
      bottomBtn.textContent = p.read ? "\u2713 Read on " + day(p.read) + " (click to unmark)" : "Mark this page as read";
    });

    var first = document.body.firstChild;
    [warn, topBar, noteP, el("hr")].forEach(function (n) { if (n) document.body.insertBefore(n, first); });
    document.body.appendChild(el("hr"));
    document.body.appendChild(bottom);
  } else if (!isDashboard) {
    var cont = el("span");
    refreshers.push(function (s) {
      cont.textContent = "";
      var l = s.last && byKey[s.last.k];
      if (l) { cont.appendChild(document.createTextNode(" | Continue: ")); cont.appendChild(link(l.k, l.t)); }
    });
    var bar2 = el("p", null, overallBits().concat([" | ", dashLink, cont]));
    var first2 = document.body.firstChild;
    [warn, bar2, el("hr")].forEach(function (n) { if (n) document.body.insertBefore(n, first2); });
  }

  /* ---------- dashboard (progress.html) ---------- */
  if (isDashboard) {
    var root = document.getElementById("pt-dashboard");
    var filter = "all";
    var backupBox = el("textarea", { rows: "6", cols: "90", placeholder: "Export fills this box; paste a backup here and click Import." });

    var renderDash = function (s) {
      root.textContent = "";
      if (warn) root.appendChild(warn);
      var c = count(s, D.items), sc = sectionCount(s);

      root.appendChild(el("h2", { text: "Overview" }));
      root.appendChild(el("p", null, [
        el("b", { text: "Overall: " }), el("progress", { max: String(c.total || 1), value: String(c.read) }),
        " " + c.read + " of " + c.total + " items read (" + pct(c.read, c.total) + "%) \u00b7 " +
        c.review + " pages and " + sc + " sections in the review queue"
      ]));
      var last = s.last && byKey[s.last.k];
      if (last) root.appendChild(el("p", null, ["Continue where you left off: ", link(last.k, last.t), " (" + day(s.last.t) + ")"]));
      var sel = el("select", { on: { change: function () { filter = this.value; refresh(); } } },
        [["all", "everything"], ["unread", "not read yet"], ["review", "marked for review"], ["read", "read"]].map(function (o) {
          return el("option", { value: o[0], selected: o[0] === filter }, [o[1]]);
        }));
      root.appendChild(el("p", null, [el("label", null, ["Show in the lists below: ", sel])]));

      /* review queue */
      root.appendChild(el("h2", { text: "Review queue" }));
      var q = el("ol");
      D.items.forEach(function (it) {
        var p = s.pages[it.k];
        if (!p || !p.review) return;
        q.appendChild(el("li", null, [link(it.k, it.t), " (" + it.g + ", marked " + day(p.review) + ")",
          p.note ? el("br") : null, p.note ? el("i", { text: "Note: " + p.note }) : null, " ",
          el("button", { type: "button", on: { click: function () {
            update(function (s) { var e = entry(s, it.k); delete e.review; delete e.note; tidy(s, it.k); });
          } } }, ["Done reviewing"])]));
      });
      Object.keys(s.sections).sort(function (a, b) { return (s.sections[a].at || 0) - (s.sections[b].at || 0); }).forEach(function (sk) {
        var parts = sk.split("#"), pk = parts[0], id = parts.slice(1).join("#"), it = byKey[pk];
        q.appendChild(el("li", null, ["Section: ", link(pk, (it ? it.t : pk) + " \u203a " + s.sections[sk].t, id),
          " (marked " + day(s.sections[sk].at) + ") ",
          el("button", { type: "button", on: { click: function () { update(function (s) { delete s.sections[sk]; }); } } }, ["Done reviewing"])]));
      });
      root.appendChild(q.childNodes.length ? q : el("p", { text:
        "Nothing here yet. On any page, tick \u201cMark for review\u201d or click \u201c\u2606 review this section\u201d next to a heading." }));

      /* groups */
      groups.forEach(function (g) {
        var list = groupItems[g], gc = count(s, list), nu = firstUnread(s, list);
        root.appendChild(el("h2", { text: g }));
        root.appendChild(el("p", null, [el("progress", { max: String(gc.total), value: String(gc.read) }),
          " " + gc.read + "/" + gc.total + " read (" + pct(gc.read, gc.total) + "%)" + (gc.review ? " \u00b7 " + gc.review + " for review" : ""),
          nu ? el("span", null, [" \u00b7 Next up: ", link(nu.k, nu.t)]) : " \u00b7 all done \u2713"]));
        var table = el("table", { border: "1", cellpadding: "4" }, [el("tr", null, [
          el("th", { text: "Read" }), el("th", { text: "Review" }), el("th", { text: "Item" }), el("th", { text: "Status" })])]);
        var shown = 0;
        list.forEach(function (it) {
          var p = s.pages[it.k] || {};
          if (filter === "unread" && p.read) return;
          if (filter === "read" && !p.read) return;
          if (filter === "review" && !p.review) return;
          shown++;
          var rb = el("input", { type: "checkbox", checked: !!p.read, title: "read", on: { change: function () {
            var v = this.checked;
            update(function (s) { var e = entry(s, it.k); if (v) e.read = Date.now(); else delete e.read; tidy(s, it.k); });
          } } });
          var vb = el("input", { type: "checkbox", checked: !!p.review, title: "marked for review", on: { change: function () {
            var v = this.checked;
            update(function (s) { var e = entry(s, it.k); if (v) e.review = Date.now(); else { delete e.review; delete e.note; } tidy(s, it.k); });
          } } });
          var status = p.read ? "read " + day(p.read) : p.seen ? "opened " + day(p.seen) : (it.h ? "not opened" : "tick when done");
          if (p.note) status += " \u00b7 note: " + p.note;
          table.appendChild(el("tr", null, [el("td", null, [rb]), el("td", null, [vb]),
            el("td", null, [link(it.k, it.t)]), el("td", { text: status })]));
        });
        root.appendChild(shown ? table : el("p", { text: "(nothing matches the current filter)" }));
      });

      /* sync */
      root.appendChild(el("h2", { text: "Sync between your devices (phone and laptop)" }));
      if (Sync.on()) {
        var st = el("span");
        var showSt = function (x) { st.textContent = x.msg || "connected"; };
        Sync.listen(showSt); showSt(Sync.state);
        root.appendChild(el("p", null, [el("b", { text: "Sync is on for this browser: " }), st, " ",
          el("button", { type: "button", on: { click: function () { Sync.run(); } } }, ["Sync now"]), " ",
          el("button", { type: "button", on: { click: function () {
            if (confirm("Stop syncing in this browser? Your marks stay here and in the cloud copy.")) { Sync.disconnect(); refresh(); }
          } } }, ["Turn off on this device"])]));
        root.appendChild(el("p", { text: "Marks you make here are sent automatically a moment later, and every page fetches the latest marks when it opens. " +
          "If two devices change the same page, the newer change wins. The same sync also covers the other study folders on this site." }));
      } else {
        var tokIn = el("input", { type: "password", size: "45", placeholder: "paste your GitHub token here", autocomplete: "off" });
        var msg = el("span");
        root.appendChild(el("p", { text: "Right now your marks are saved only in this browser. Turn on sync to see the same marks on your phone and laptop. " +
          "It keeps a copy in a secret Gist in your own GitHub account. Do this once on each device:" }));
        root.appendChild(el("ol", null, [
          el("li", null, ["Open ", el("a", { href: "https://github.com/settings/tokens/new?scopes=gist&description=study-progress-sync" }, ["this GitHub page"]),
            " (sign in if asked). It creates a classic token with only the \u201cgist\u201d box ticked."]),
          el("li", { text: "Pick an expiration (\u201cNo expiration\u201d is simplest; you can revoke it any time on that page), then click Generate token and copy it." }),
          el("li", null, ["Paste it here and click Connect: ", tokIn, " ",
            el("button", { type: "button", on: { click: function () {
              msg.textContent = " connecting\u2026";
              Sync.connect(tokIn.value).then(function () { tokIn.value = ""; refresh(); },
                function (e) { msg.textContent = " Couldn't connect: " + e.message; });
            } } }, ["Connect"]), msg])
        ]));
        root.appendChild(el("p", { text: "On your second device, generate another token the same way (or reuse the first) and connect: it finds the same Gist automatically and merges both devices' marks. " +
          "The token is stored only in this browser and can only read and write your Gists; treat it like a password." }));
      }

      /* backup */
      root.appendChild(el("h2", { text: "Backup, restore, reset" }));
      root.appendChild(el("p", { text: (Sync.on() ? "Sync keeps a cloud copy, but an export is still a good backup. " :
        "Without sync, marks live in this browser only (clearing browsing data erases them). ") +
        "Export now and then and keep the text in a file. Import replaces the current marks (and syncs the change if sync is on)." }));
      root.appendChild(el("p", null, [
        el("button", { type: "button", on: { click: function () { backupBox.value = JSON.stringify(load(), null, 1); backupBox.select(); } } }, ["Export to box"]), " ",
        el("button", { type: "button", on: { click: function () {
          var s;
          try { s = JSON.parse(backupBox.value); } catch (e) { alert("That isn't valid backup text."); return; }
          if (!s || typeof s.pages !== "object") { alert("That isn't a backup from this tracker."); return; }
          if (confirm("Replace your current marks with this backup?")) { save(s); refresh(); }
        } } }, ["Import from box"]), " ",
        el("button", { type: "button", on: { click: function () {
          if (confirm("Erase ALL read and review marks for " + D.site + "? This can't be undone (export first if unsure).")) {
            var keepLast = load(); save({ pages: {}, sections: {}, gone: keepLast.gone }); refresh();
          }
        } } }, ["Reset everything"])
      ]));
      root.appendChild(el("p", null, [backupBox]));
    };
    if (root) refreshers.push(renderDash);
  }

  /* keep every open tab in sync, including pages restored by the Back button */
  window.addEventListener("storage", function (e) { if (e.key === KEY || e.key === null) refresh(); });
  window.addEventListener("pageshow", function (e) { if (e.persisted) { refresh(); Sync.maybePull(); } });
  window.addEventListener("pagehide", function () { Sync.flush(); });
  document.addEventListener("visibilitychange", function () {
    if (document.visibilityState === "hidden") Sync.flush(); else Sync.maybePull();
  });
  refresh();
  Sync.maybePull();

  /* offline reading when published on the web: a service worker at the site root caches pages */
  if ("serviceWorker" in navigator && location.protocol === "https:" && GH) {
    navigator.serviceWorker.register("/" + GH.repo + "/sw.js").catch(function () {});
  }
})();
