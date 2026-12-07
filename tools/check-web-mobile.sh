#!/usr/bin/env bash
# Opens the web build in an emulated phone and checks that the workbench runs there, with the
# official Playwright image: nothing to install but Docker. Build the page first with
# tools/build-web.sh. Not part of ctest: it needs Docker and the network once.
#
#   tools/check-web-mobile.sh           check the pages in build/emscripten/web/
#   tools/check-web-mobile.sh --help    all options
#
# Screenshots and the state each check read land in build/emscripten/mobile-check/.
set -euo pipefail

# The browsers the check runs, pinned by digest (the multi-platform index): a tag can be pushed
# again, a digest cannot. The Playwright package that drives them must be the same release.
readonly DEFAULT_IMAGE="mcr.microsoft.com/playwright:v1.65.2-noble@sha256:d25b33f3d4d72b7cdc149823ebe8ced8df5d9cd2ceb543cfc92e1bfac071d2e5"
readonly PLAYWRIGHT_VERSION="1.65.2"

image="${DSB_PLAYWRIGHT_IMAGE:-$DEFAULT_IMAGE}"
memory="${DSB_MOBILE_CHECK_MEMORY:-3g}"

usage() {
  cat <<USAGE
Usage: tools/check-web-mobile.sh [--help]

Serves build/emscripten/web/ inside the Playwright Docker image, opens its first page in
Chromium emulating a Pixel 7 (412 x 915 CSS pixels, device pixel ratio 2.625, touch), and
checks that the workbench starts, fills the screen and answers a finger: it scrolls, zooms,
copies and types as on a phone. Writes screenshots and the page's state into
build/emscripten/mobile-check/ and exits with 1 when a check fails.

Environment:
  DSB_PLAYWRIGHT_IMAGE     the Docker image (default: $DEFAULT_IMAGE)
  DSB_MOBILE_CHECK_MEMORY  memory limit of the container (default: 3g)
USAGE
}

fail() {
  echo "check-web-mobile: $*" >&2
  exit 1
}

while (($# > 0)); do
  case "$1" in
    -h | --help)
      usage
      exit 0
      ;;
    *)
      echo "check-web-mobile: unknown argument: $1" >&2
      usage >&2
      exit 2
      ;;
  esac
done

command -v docker >/dev/null 2>&1 ||
  fail "Docker is not installed; see https://docs.docker.com/get-docker/"
docker info >/dev/null 2>&1 ||
  fail "Docker is not running, or this user may not use it (on Linux: add it to the 'docker' group)"

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
web_dir="$root/build/emscripten/web"
out_dir="$root/build/emscripten/mobile-check"
# The Playwright package, installed once per release next to Emscripten's cache.
package_dir="$root/build/emscripten-cache/playwright-$PLAYWRIGHT_VERSION"

shopt -s nullglob
pages=("$web_dir"/*.html)
((${#pages[@]} > 0)) || fail "no page in ${web_dir#"$root"/}/: build it with tools/build-web.sh"
rm -rf "$out_dir"
mkdir -p "$out_dir" "$package_dir"

echo "check-web-mobile: checking ${web_dir#"$root"/}/ with $image"
# As the calling user, so that the screenshots belong to them. The page is read-only.
docker run --rm --init --ipc=host \
  --memory="$memory" --memory-swap="$memory" \
  --user "$(id -u):$(id -g)" \
  --env HOME=/tmp \
  --env NPM_CONFIG_UPDATE_NOTIFIER=false \
  --volume "$web_dir:/srv:ro" \
  --volume "$root/tests/web:/check:ro" \
  --volume "$package_dir:/playwright" \
  --volume "$out_dir:/out" \
  "$image" \
  bash -c '
    set -euo pipefail
    if [[ ! -e /playwright/node_modules/playwright-core/package.json ]]; then
      echo "check-web-mobile: installing playwright-core $1 (once per release)"
      # Installed beside it and moved into place whole: an install cut short (Ctrl-C, the
      # memory limit) would otherwise leave a package.json that passes the check above, without
      # the rest.
      rm -rf /playwright/partial /playwright/node_modules
      npm install --prefix /playwright/partial --no-save --no-audit --no-fund --loglevel=error \
        "playwright-core@$1"
      mv /playwright/partial/node_modules /playwright/node_modules
      rm -rf /playwright/partial
    fi
    node /check/mobile_check.mjs /srv /out /playwright/node_modules/playwright-core/index.mjs
  ' check-web-mobile "$PLAYWRIGHT_VERSION"
