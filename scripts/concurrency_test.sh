#!/usr/bin/env bash
# 20 clients each deposit 1.00 fifty times into the same account at the same time.
# With correct locking the final balance is the opening balance + 1000.00 exactly.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'kill "${server_pid:-}" 2>/dev/null || true; rm -rf "$tmp"' EXIT

(cd "$tmp" && exec "$root/server") > "$tmp/server.log" 2>&1 &
server_pid=$!
sleep 1

id=$(printf 'OPEN Ada Lovelace 1000\nQUIT\n' | "$root/client" | grep -o '> OK [0-9]*' | awk '{print $3}')
pids=()
for _ in $(seq 20); do
  { for _ in $(seq 50); do echo "DEPOSIT $id 1"; done; echo QUIT; } | "$root/client" > /dev/null &
  pids+=($!)
done
wait "${pids[@]}"

balance=$(printf 'BALANCE %s\nQUIT\n' "$id" | "$root/client" | grep -o 'balance=[0-9.]*')
if [ "$balance" != "balance=2000.00" ]; then
  echo "FAIL: expected balance=2000.00, got $balance" >&2
  exit 1
fi
echo "ok: 1000 concurrent deposits from 20 clients, $balance"
