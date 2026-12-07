#!/usr/bin/env bash
set -euo pipefail

log="$(mktemp)"
trap 'rm -f "$log"' EXIT
for attempt in 1 2 3; do
  if npx gulp buildAndroid 2>&1 | tee "$log"; then
    exit 0
  else
    status=$?
  fi
  if [[ "$attempt" == 3 ]] || ! grep -Eq 'https://repo\.maven\.apache\.org/.*Received status code 429' "$log"; then
    exit "$status"
  fi

  delay=$((30 * attempt))
  echo "Maven Central rate-limited the Android build (HTTP 429); retrying in ${delay}s." >&2
  sleep "$delay"
done
