#!/bin/bash
# Fetches the source of SDL 3 into android/SDL3, where the build looks for it. Needed once.
set -e
cd "$(dirname "$0")"
version=3.4.18
sum=9c75cf16330322c217dedd2e0609f1124f1b54b8633e763467b4684d0f4334a3
[ -f SDL3/VERSION-$version ] && { echo "SDL $version is here already"; exit 0; }
new=$(mktemp -d ./SDL3.XXXXXX)
trap 'rm -rf "$new"' EXIT
curl -fL --retry 3 -o "$new/sdl.tar.gz" "https://github.com/libsdl-org/SDL/releases/download/release-$version/SDL3-$version.tar.gz"
if command -v sha256sum >/dev/null; then got=$(sha256sum "$new/sdl.tar.gz"); else got=$(shasum -a 256 "$new/sdl.tar.gz"); fi
[ "${got%% *}" = "$sum" ] || { echo "the file from the network is not the one expected" >&2; exit 1; }
tar -xzf "$new/sdl.tar.gz" -C "$new"
touch "$new/SDL3-$version/VERSION-$version"
rm -rf SDL3
mv "$new/SDL3-$version" SDL3
echo "SDL $version is in android/SDL3"
