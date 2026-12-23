#!/bin/sh
# Print the path of Ghidra's analyzeHeadless: $GHIDRA_HEADLESS if set, else one on the PATH, else the newest one in the usual places.
for g in "$GHIDRA_HEADLESS" $(command -v analyzeHeadless) $(ls -d /opt/homebrew/Cellar/ghidra/*/libexec/support/analyzeHeadless /usr/local/Cellar/ghidra/*/libexec/support/analyzeHeadless \
    /opt/ghidra*/support/analyzeHeadless "$HOME"/ghidra*/support/analyzeHeadless 2>/dev/null | sort -rV); do
    [ -x "$g" ] && { echo "$g"; exit 0; }
done
echo "ghidra_headless: no Ghidra found (ghidra-sre.org, or on a Mac: brew install ghidra; or set GHIDRA_HEADLESS)" >&2; exit 1
