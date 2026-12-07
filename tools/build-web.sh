#!/usr/bin/env bash
# Builds the web version of the demo storybook (and any storybook added to this build) with the
# official Emscripten Docker image: nothing to install but Docker.
#
#   tools/build-web.sh             configure and build the `emscripten` preset
#   tools/build-web.sh --serve     build, then serve the page on http://localhost:8080
#   tools/build-web.sh --serve --lan   ... and to phones and computers on the local network
#   tools/build-web.sh --help      all options
#
# The page lands in build/emscripten/web/. Browsers do not run WebAssembly from file:// pages,
# so serve that directory over HTTP: --serve does, with the same image, or any static server.
set -euo pipefail

# The Emscripten release the web build is made and tested with, pinned by digest: a tag can be
# pushed again, a digest cannot. The digest is the multi-platform index (amd64 and arm64).
readonly DEFAULT_IMAGE="emscripten/emsdk:7.0.2@sha256:9f78217316c4aab1c0aaf1f610d179a3a8da739f0afc17869f832bd53e57a392"

image="${DSB_EMSDK_IMAGE:-$DEFAULT_IMAGE}"
memory="${DSB_WEB_MEMORY:-6g}"
jobs="${DSB_WEB_JOBS:-4}"
serve=false
lan=false
port=8080
fresh=false

usage() {
  cat <<EOF
Usage: tools/build-web.sh [--serve [PORT] [--lan]] [--fresh] [--help]

Builds the 'emscripten' CMake preset inside the emscripten/emsdk Docker image and writes the
page to build/emscripten/web/.

Options:
  --serve [PORT]  after the build, serve the page on http://localhost:PORT (default 8080)
                  until Ctrl+C
  --lan           with --serve: serve it to the local network as well, so that a phone
                  can open it; prints the addresses to open. Anyone on the network can
                  then read the page.
  --fresh         configure from scratch (deletes build/emscripten first)
  -h, --help      show this help

Environment:
  DSB_EMSDK_IMAGE  the Docker image (default: $DEFAULT_IMAGE)
  DSB_WEB_MEMORY   memory limit of the build container (default: 6g)
  DSB_WEB_JOBS     parallel compile jobs (default: 4)
EOF
}

fail() {
  echo "build-web: $*" >&2
  exit 1
}

while (($# > 0)); do
  case "$1" in
    --serve)
      serve=true
      if [[ $# -gt 1 && "$2" =~ ^[0-9]+$ ]]; then
        port="$2"
        shift
      fi
      ;;
    --lan) lan=true ;;
    --fresh) fresh=true ;;
    -h | --help)
      usage
      exit 0
      ;;
    *)
      echo "build-web: unknown argument: $1" >&2
      usage >&2
      exit 2
      ;;
  esac
  shift
done

[[ "$lan" == false || "$serve" == true ]] || fail "--lan only works with --serve"

# The addresses other devices on the network reach this machine at: the global IPv4 addresses
# of real interfaces, not those of Docker's, libvirt's or containers' bridges.
lan_addresses() {
  if command -v ip >/dev/null 2>&1; then
    ip -4 -o addr show scope global |
      awk '$2 !~ /^(docker|br-|veth|virbr|lxc|cni|flannel)/ { split($4, a, "/"); print a[1] }'
  elif command -v ipconfig >/dev/null 2>&1; then # macOS
    ipconfig getifaddr en0 2>/dev/null || true
  fi
}

command -v docker >/dev/null 2>&1 ||
  fail "Docker is not installed; see https://docs.docker.com/get-docker/"
docker info >/dev/null 2>&1 ||
  fail "Docker is not running, or this user may not use it (on Linux: add it to the 'docker' group)"

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="$root/build/emscripten"
web_dir="$build_dir/web"
# Emscripten writes the system libraries it builds into its cache, which the image owns as root.
# The build runs as the calling user (so that every file it writes belongs to them), with a
# writable copy of that cache, one per image.
cache_key="$(printf '%s' "$image" | tr -c 'A-Za-z0-9._-' '_')"
cache_dir="$root/build/emscripten-cache/$cache_key"

if [[ "$fresh" == true ]]; then
  rm -rf "$build_dir"
fi
mkdir -p "$build_dir" "$cache_dir"

echo "build-web: building with $image"
# The source is mounted at its own path, so that paths in messages and in the build tree are the
# ones on this machine.
docker run --rm \
  --memory="$memory" --memory-swap="$memory" \
  --user "$(id -u):$(id -g)" \
  --env HOME=/tmp \
  --env DSB_EM_CACHE="$cache_dir" \
  --volume "$root:$root" \
  --workdir "$root" \
  "$image" \
  bash -c '
    set -euo pipefail
    # Set here: the image'"'"'s entrypoint clears an EM_CACHE given to the container.
    export EM_CACHE="$DSB_EM_CACHE"
    if [[ ! -e "$EM_CACHE/sysroot" ]]; then
      echo "build-web: seeding the Emscripten cache (once per image)"
      # Copied beside it and moved into place whole: a copy cut short (Ctrl-C, the memory
      # limit) would otherwise leave a sysroot that passes the check above, and stays broken.
      rm -rf "$EM_CACHE.partial"
      cp -R /emsdk/upstream/emscripten/cache "$EM_CACHE.partial"
      rm -rf "$EM_CACHE"
      mv "$EM_CACHE.partial" "$EM_CACHE"
    fi
    cmake --preset emscripten
    cmake --build --preset emscripten --parallel "$1"
  ' build-web "$jobs"

shopt -s nullglob
pages=("$web_dir"/*.html)
((${#pages[@]} > 0)) || fail "the build wrote no page into ${web_dir#"$root"/}/"
echo "build-web: done; the page is in ${web_dir#"$root"/}/"
for page in "${pages[@]}"; do
  echo "build-web:   $(basename "$page")"
done

if [[ "$serve" == true ]]; then
  page="$(basename "${pages[0]}")"
  if [[ "$lan" == true ]]; then
    # Every interface: phones and computers on the local network can connect.
    publish="$port:8080"
    echo "build-web: serving to this machine and the local network (Ctrl+C stops):"
    echo "build-web:   http://localhost:$port/$page"
    addresses="$(lan_addresses)"
    for address in $addresses; do
      echo "build-web:   http://$address:$port/$page"
    done
    [[ -n "$addresses" ]] ||
      echo "build-web:   (no network address found: open this machine's address, port $port)"
    echo "build-web: anyone on this network can read the page while it is served"
  else
    # Only this machine can connect: the port is bound to the loopback interface.
    publish="127.0.0.1:$port:8080"
    echo "build-web: serving on http://localhost:$port/$page (Ctrl+C stops)"
  fi
  exec docker run --rm --init \
    --publish "$publish" \
    --volume "$web_dir:/srv:ro" \
    "$image" \
    python3 -m http.server --directory /srv 8080
else
  echo "build-web: serve it with: tools/build-web.sh --serve"
fi
