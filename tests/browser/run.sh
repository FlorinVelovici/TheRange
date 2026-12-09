#!/bin/sh
# Runs the browser tests on a built game, in Playwright's own container
# (Ubuntu with both browsers: WebKit needs libraries some systems lack).
#   tests/browser/run.sh <site folder> [pytest arguments]
set -e
site=$(realpath "$1"); shift
here=$(realpath "$(dirname "$0")")
exec podman run --rm --network host -v "$here:/tests:Z" -v "$site:/site:Z,ro" -w /tests \
    mcr.microsoft.com/playwright/python:v1.65.3-noble \
    sh -c "pip install -q --root-user-action=ignore pytest playwright==1.65.3 && python3 -m pytest -q -p no:cacheprovider /tests --site=/site $*"
