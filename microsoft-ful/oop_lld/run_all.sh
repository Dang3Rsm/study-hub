#!/usr/bin/env bash
# Compile and run every Java lesson with assertions enabled (-ea). Needs JDK 17+.
set -euo pipefail
cd "$(dirname "$0")/java"
out=$(mktemp -d)
javac -d "$out" *.java
for f in *.java; do java -ea -cp "$out" "${f%.java}"; done
rm -rf "$out"
