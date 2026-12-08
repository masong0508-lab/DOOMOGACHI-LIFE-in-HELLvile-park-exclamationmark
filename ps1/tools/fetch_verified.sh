#!/bin/sh
# Fetch an immutable emulator archive; only verified bytes enter the cache.
# Usage: sh fetch_verified.sh URL SHA256 ARCHIVE
# Exit 75 means unavailable transport after retries; hash failures retain 1.
set -eu
[ "$#" -eq 3 ] || { echo 'usage: fetch_verified.sh URL SHA256 ARCHIVE' >&2; exit 2; }
url=$1
expected=$2
archive=$3
mkdir -p "$(dirname "$archive")"
if [ -f "$archive" ]; then
    printf '%s  %s\n' "$expected" "$archive" | sha256sum -c -
    exit 0
fi
partial=$(mktemp "$archive.part.XXXXXX")
trap 'rm -f "$partial"' EXIT HUP INT TERM
# distrib.app can briefly return 404 for an existing pinned build. curl's
# ordinary --retry excludes 404, so retry errors explicitly, with a bound.
if ! curl --fail --location --retry 4 --retry-all-errors --retry-delay 2 \
    --retry-max-time 300 --connect-timeout 20 --max-time 180 \
    --output "$partial" "$url"; then
    exit 75
fi
printf '%s  %s\n' "$expected" "$partial" | sha256sum -c -
mv "$partial" "$archive"
