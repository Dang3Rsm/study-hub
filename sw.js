/* Offline support: every page is fetched from the network when online (so you always see the newest
   version) and served from this cache when offline. Generated list of files: see publish.sh. */
var CACHE = "study-hub-8b0d52fca42a";
var FILES = ["./", "index.html", "microsoft-ful/index.html", "microsoft-ful/interview/behavioral_and_resume.html", "microsoft-ful/interview/coding_round_playbook.html", "microsoft-ful/interview/cs_fundamentals_questions.html", "microsoft-ful/interview/index.html", "microsoft-ful/interview/system_design_questions.html", "microsoft-ful/progress.html", "microsoft-ful/progress.js", "microsoft-ful/progress_data.js", "microsoft-ful/wiki/cloud_azure.html", "microsoft-ful/wiki/dbms.html", "microsoft-ful/wiki/dsa.html", "microsoft-ful/wiki/engineering_practices.html", "microsoft-ful/wiki/explained/00_big_picture.html", "microsoft-ful/wiki/explained/01_complexity_big_o.html", "microsoft-ful/wiki/explained/02_recursion_and_trees.html", "microsoft-ful/wiki/explained/03_dsa_patterns_how_to_recognise.html", "microsoft-ful/wiki/explained/04_graphs.html", "microsoft-ful/wiki/explained/05_dynamic_programming.html", "microsoft-ful/wiki/explained/06_oop_and_design.html", "microsoft-ful/wiki/explained/07_operating_systems.html", "microsoft-ful/wiki/explained/08_databases.html", "microsoft-ful/wiki/explained/09_networking_what_happens_url.html", "microsoft-ful/wiki/explained/10_system_design_one_to_millions.html", "microsoft-ful/wiki/explained/11_distributed_systems.html", "microsoft-ful/wiki/explained/index.html", "microsoft-ful/wiki/glossary.html", "microsoft-ful/wiki/index.html", "microsoft-ful/wiki/languages.html", "microsoft-ful/wiki/microsoft_process.html", "microsoft-ful/wiki/networks.html", "microsoft-ful/wiki/oop_lld.html", "microsoft-ful/wiki/os.html", "microsoft-ful/wiki/resources.html", "microsoft-ful/wiki/roadmap.html", "microsoft-ful/wiki/system_design.html", "quant-ful/index.html", "quant-ful/interview/cpp_questions.html", "quant-ful/interview/index.html", "quant-ful/interview/os_networking_questions.html", "quant-ful/interview/probability_brainteasers.html", "quant-ful/interview/process_resume_behavioral.html", "quant-ful/progress.html", "quant-ful/progress.js", "quant-ful/progress_data.js", "quant-ful/wiki/computer_architecture.html", "quant-ful/wiki/concurrency.html", "quant-ful/wiki/cpp.html", "quant-ful/wiki/derivatives.html", "quant-ful/wiki/dsa.html", "quant-ful/wiki/explained/00_big_picture.html", "quant-ful/wiki/explained/01_markets_and_order_books.html", "quant-ful/wiki/explained/02_how_computers_really_run_code.html", "quant-ful/wiki/explained/03_cpp_why_and_how.html", "quant-ful/wiki/explained/04_concurrency_from_scratch.html", "quant-ful/wiki/explained/05_os_and_networking_for_trading.html", "quant-ful/wiki/explained/06_low_latency_tick_to_trade.html", "quant-ful/wiki/explained/07_probability_and_statistics_intuition.html", "quant-ful/wiki/explained/08_options_from_insurance_to_black_scholes.html", "quant-ful/wiki/explained/09_market_making_and_strategies.html", "quant-ful/wiki/explained/10_backtesting_why_it_lies.html", "quant-ful/wiki/explained/index.html", "quant-ful/wiki/glossary.html", "quant-ful/wiki/index.html", "quant-ful/wiki/low_latency.html", "quant-ful/wiki/markets_and_trading.html", "quant-ful/wiki/math_probability_stats.html", "quant-ful/wiki/microstructure_and_strategies.html", "quant-ful/wiki/networking.html", "quant-ful/wiki/os.html", "quant-ful/wiki/research_backtesting.html", "quant-ful/wiki/resources.html", "quant-ful/wiki/roadmap.html", "quant-ful/wiki/system_design.html", "quant-ful/wiki/tools_linux_git.html"];
self.addEventListener("install", function (e) {
  e.waitUntil(caches.open(CACHE).then(function (c) {
    return Promise.all(FILES.map(function (f) { return c.add(f).catch(function () {}); }));
  }).then(function () { return self.skipWaiting(); }));
});
self.addEventListener("activate", function (e) {
  e.waitUntil(caches.keys().then(function (keys) {
    return Promise.all(keys.filter(function (k) { return k !== CACHE; }).map(function (k) { return caches.delete(k); }));
  }).then(function () { return self.clients.claim(); }));
});
self.addEventListener("fetch", function (e) {
  var req = e.request;
  if (req.method !== "GET" || new URL(req.url).origin !== location.origin) return;
  e.respondWith(fetch(req).then(function (res) {
    if (res.ok) { var copy = res.clone(); caches.open(CACHE).then(function (c) { c.put(req, copy); }); }
    return res;
  }).catch(function () {
    return caches.match(req, { ignoreSearch: true }).then(function (r) { return r || caches.match(req.url.split("#")[0] + "index.html"); });
  }));
});
