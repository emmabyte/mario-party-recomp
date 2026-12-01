#!/usr/bin/env bash
# Builds the netplay server's release (src/netplay/server, dist/server): for Linux on x86-64 and on arm64 (a Raspberry
# Pi, an ARM VPS), each a .tar.gz beside the game's in out/, named as the game's release is with -server. tools/release.sh
# publish puts them in the game's GitHub release beside its Windows and Linux archives.
#
# The server needs no ROM and holds nothing of the game, so it builds anywhere, CI included (.github/workflows/ci.yml's
# server job builds the same archives on every PR): a static binary, which runs on any Linux of its CPU with nothing to
# install. It is named after the game's release it ships with (src/main/main.cpp's version_string); a game whose relay
# protocol (relay_protocol.h's VERSION) differs from the server's is turned away.
#
#     tools/release_server.sh            # both
#     tools/release_server.sh x64        # out/MarioPartyRecompiled-v<version>-server-linux-x64.tar.gz, with g++ ($CXX)
#     tools/release_server.sh arm64      # out/...-server-linux-arm64.tar.gz, with aarch64-linux-gnu-g++ ($CXX_ARM64)
#
# Each holds netplay-server, SERVER.txt (how to run it: in a terminal, as a service, in Docker; its admin commands),
# netplay-server.service (systemd), Dockerfile and compose.yaml (an image of the binary beside them) and LICENSE.
#
# Each build is tried before it is packed, as tools/release.sh boot tries the game's: the binary starts on a free port,
# answers `ctl players` and `ctl stop` and stops. A build for another CPU than the computer's runs under qemu-user
# (qemu-aarch64 or qemu-aarch64-static, the qemu-user-static package), and fails without it. Beside each archive,
# <archive>.commit records the commit it was built from, which publish checks.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"

version=$(sed -n 's/^const std::string version_string = "\(.*\)";$/\1/p' src/main/main.cpp)
[ -n "$version" ] || { echo "no version_string in src/main/main.cpp" >&2; exit 1; }
mkdir -p out

# Starts the server, asks it who's on and stops it, through the binary itself as an admin would.
try() {
    local bin=$1 dir run=() port pid i
    local cpu=x86_64
    [ "$2" = arm64 ] && cpu=aarch64
    if [ "$(uname -m)" != "$cpu" ]; then
        local qemu
        qemu=$(command -v "qemu-$cpu" || command -v "qemu-$cpu-static") ||
            { echo "$2: no qemu-$cpu to try the build with (qemu-user-static)" >&2; return 1; }
        run=("$qemu")
    fi
    dir=$(mktemp -d)
    port=$((20000 + RANDOM % 20000))
    "${run[@]}" "$bin" --port "$port" --control "$dir/ctl.sock" > "$dir/log" 2>&1 < /dev/null &
    pid=$!
    for i in $(seq 50); do [ -S "$dir/ctl.sock" ] && break; sleep 0.1; done
    if "${run[@]}" "$bin" --control "$dir/ctl.sock" ctl players > "$dir/players" 2>&1 &&
        "${run[@]}" "$bin" --control "$dir/ctl.sock" ctl stop > /dev/null 2>&1 && wait "$pid"; then
        grep -q "on UDP port $port" "$dir/log" && rm -rf "$dir" && return 0
    fi
    kill "$pid" 2> /dev/null || true
    echo "$2: the server didn't start, answer and stop:" >&2
    cat "$dir/log" "$dir/players" >&2
    rm -rf "$dir"
    return 1
}

build() {
    local arch=$1 cxx=$2
    command -v "$cxx" > /dev/null || { echo "$arch: no $cxx" >&2; return 1; }
    local name="MarioPartyRecompiled-v$version-server-linux-$arch"
    local stage
    stage=$(mktemp -d)
    "$cxx" -std=c++17 -O2 -Wall -Wextra -static -s -DNETPLAY_SERVER_VERSION="\"$version\"" \
        -o "$stage/netplay-server" src/netplay/server/server.cpp
    try "$stage/netplay-server" "$arch" || { rm -rf "$stage"; return 1; }
    cp dist/server/SERVER.txt dist/server/netplay-server.service dist/server/Dockerfile dist/server/compose.yaml \
        LICENSE "$stage/"
    tar -C "$stage" -czf "out/$name.tar.gz" --owner=0 --group=0 \
        netplay-server SERVER.txt netplay-server.service Dockerfile compose.yaml LICENSE
    git rev-parse HEAD > "out/$name.tar.gz.commit"
    rm -rf "$stage"
    echo "out/$name.tar.gz"
}

case "${1:-all}" in
    x64) build x64 "${CXX:-g++}" ;;
    arm64) build arm64 "${CXX_ARM64:-aarch64-linux-gnu-g++}" ;;
    all) build x64 "${CXX:-g++}"; build arm64 "${CXX_ARM64:-aarch64-linux-gnu-g++}" ;;
    *) echo "usage: $0 [x64|arm64|all]" >&2; exit 2 ;;
esac
