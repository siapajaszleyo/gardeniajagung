#!/bin/bash
# Rebuilds calc4phyx.html from src/. Order matters: engine and data load before app.js.
set -e
cd "$(dirname "$0")"

cat src/head.html \
    src/engine.js \
    src/data-formulas-a.js \
    src/data-formulas-b.js \
    src/data-notes.js \
    src/data-questions.js \
    src/app.js \
    src/tail.html > calc4phyx.html

# Syntax-check the concatenated script (the only <script> block in the file).
sed -n '/^<script>$/,/^<\/script>$/p' calc4phyx.html | sed '1d;$d' > /tmp/calc4phyx-check.js
node --check /tmp/calc4phyx-check.js
rm -f /tmp/calc4phyx-check.js

echo "built calc4phyx.html ($(wc -c < calc4phyx.html) bytes)"
