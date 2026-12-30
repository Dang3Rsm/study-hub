#!/usr/bin/env python3
"""Build the study-progress tracker for this folder.

Run from anywhere:  python3 progress_build.py

It (1) scans the folder for study material and writes progress_data.js (the list of items the
dashboard tracks), (2) writes progress.html (the dashboard), and (3) adds the two tracker
<script> tags to every .html page. Safe to re-run after adding or renaming files.
"""
import glob
import html
import json
import os
import re

ROOT = os.path.dirname(os.path.abspath(__file__))
SITE = os.path.basename(ROOT)

# (group name, glob patterns relative to ROOT, ordering). Groups with no matching files are skipped.
GROUPS = [
    ("Explained: intuition-first guides", ["wiki/explained/*.html"], "name"),
    ("Wiki reference pages", ["wiki/*.html"], "wiki/index.html"),
    ("Interview preparation", ["interview/*.html", "interview/*.py"], "interview/index.html"),
    ("Data structures and algorithms", ["dsa/README.md", "dsa/*.cpp"], "name"),
    ("C++ lessons", ["cpp/README.md", "cpp/*/*.cpp", "cpp/*/README.md"], "name"),
    ("OOP and low-level design", ["oop_lld/README.md", "oop_lld/java/*.java"], "name"),
    ("Operating systems", ["os/README.md", "os/experiments/*.c", "os/*.py"], "name"),
    ("DBMS and SQL", ["dbms_sql/README.md", "dbms_sql/*.sql", "dbms_sql/*.py"], "name"),
    ("Python notebooks", ["python/README.md", "python/notebooks/*.ipynb"], "name"),
    ("Projects", ["projects/README.md", "projects/*/README.md", "projects/*/DESIGN.md"], "name"),
    ("Experiment log", ["experiments/README.md"], "name"),
]
SKIP = {"index.html", "progress.html"}


def rel(p):
    return os.path.relpath(p, ROOT).replace(os.sep, "/")


def title_of(path):
    r = rel(path)
    try:
        text = open(path, encoding="utf-8").read()
    except (OSError, UnicodeDecodeError):
        return r
    if path.endswith(".html"):
        m = re.search(r"<title>(.*?)</title>", text, re.S)
        if m:
            return html.unescape(" ".join(m.group(1).split()))
    if path.endswith(".md"):
        for line in text.splitlines():
            if line.startswith("# "):
                return line[2:].strip().strip("*") + "  (" + r + ")"
    if path.endswith(".ipynb"):
        try:
            for cell in json.loads(text)["cells"]:
                src = "".join(cell["source"]).strip()
                if cell["cell_type"] == "markdown" and src.startswith("#"):
                    return src.splitlines()[0].lstrip("#").strip() + "  (" + os.path.basename(path) + ")"
        except (ValueError, KeyError):
            pass
    return r


def order_from_index(index_file, files):
    """Order files by where they're first linked in an index page; unlinked files go last by name."""
    pos = {}
    idx = os.path.join(ROOT, index_file)
    if os.path.exists(idx):
        base = os.path.dirname(idx)
        for i, h in enumerate(re.findall(r'href="([^"#]+)', open(idx, encoding="utf-8").read())):
            p = os.path.normpath(os.path.join(base, h))
            pos.setdefault(p, i)
    return sorted(files, key=lambda f: (pos.get(os.path.normpath(f), 10**6), f))


def collect():
    items, seen = [], set()
    for group, patterns, order in GROUPS:
        files = []
        for pat in patterns:
            for f in sorted(glob.glob(os.path.join(ROOT, pat))):
                if os.path.basename(f) in SKIP or f in seen:
                    continue
                seen.add(f)
                files.append(f)
        if order != "name":
            files = order_from_index(order, files)
        for f in files:
            items.append({"k": rel(f), "t": title_of(f), "g": group, "h": f.endswith(".html")})
    return items


DASHBOARD = """<!DOCTYPE html>
<html lang="en">
<head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>My progress: {site}</title></head>
<body>
<p><a href="index.html">Root index</a> | <a href="wiki/index.html">Wiki home</a> | <a href="wiki/explained/index.html">Explained guides</a></p>
<hr>
<h1>My progress: {site}</h1>
<p>Every page, notebook, code lesson and project in this folder, with what you've read and what you've marked to review.
Tick boxes here for things that aren't web pages (notebooks, .cpp files, READMEs). Web pages also have the boxes at their top.
Section-level review marks (the "review this section" button beside headings) appear in the review queue with a direct link to that section.</p>
<div id="pt-dashboard"><p>This dashboard needs JavaScript. If you can read this line, JavaScript is turned off in your browser.</p></div>
</body>
</html>
"""

BLOCK_RE = re.compile(r"\n?<!-- progress-tracker -->.*?<!-- /progress-tracker -->\n?", re.S)


def inject(path):
    text = open(path, encoding="utf-8").read()
    text = BLOCK_RE.sub("\n", text)
    if 'name="viewport"' not in text:  # phones: render at device width instead of a zoomed-out desktop view
        text = text.replace('<meta charset="utf-8">',
                            '<meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">', 1)
    up = os.path.relpath(ROOT, os.path.dirname(path)).replace(os.sep, "/")
    up = "" if up == "." else up + "/"
    block = ("<!-- progress-tracker -->\n"
             f'<script src="{up}progress_data.js"></script>\n'
             f'<script src="{up}progress.js"></script>\n'
             "<!-- /progress-tracker -->\n")
    i = text.rfind("</body>")
    if i < 0:
        return False
    text = text[:i].rstrip("\n") + "\n" + block + text[i:]
    open(path, "w", encoding="utf-8").write(text)
    return True


def main():
    items = collect()
    with open(os.path.join(ROOT, "progress_data.js"), "w", encoding="utf-8") as f:
        f.write("/* Generated by progress_build.py: the items tracked by progress.js. Re-run it after adding files. */\n")
        f.write("window.PROGRESS_DATA = ")
        json.dump({"site": SITE, "items": items}, f, indent=0, ensure_ascii=False)
        f.write(";\n")
    with open(os.path.join(ROOT, "progress.html"), "w", encoding="utf-8") as f:
        f.write(DASHBOARD.format(site=SITE))
    pages = [p for p in glob.glob(os.path.join(ROOT, "**/*.html"), recursive=True)]
    done = sum(inject(p) for p in pages)
    groups = {}
    for it in items:
        groups[it["g"]] = groups.get(it["g"], 0) + 1
    print(f"{SITE}: {len(items)} items tracked, tracker added to {done}/{len(pages)} html pages")
    for g, n in groups.items():
        print(f"  {n:3}  {g}")


if __name__ == "__main__":
    main()
