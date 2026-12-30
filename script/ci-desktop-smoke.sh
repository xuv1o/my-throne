#!/usr/bin/env bash
set -euo pipefail

binary=$(realpath "$1")
ctl=$(realpath "$2")
screenshots=$(realpath -m "$3")
work=$(mktemp -d)
app_pid=
cleanup() {
    if [[ -n "$app_pid" ]]; then
        kill "$app_pid" 2>/dev/null || true
        wait "$app_pid" 2>/dev/null || true
    fi
}
trap cleanup EXIT

export XDG_CONFIG_HOME="$work/xdg-config"
export XDG_DATA_HOME="$work/xdg-data"
export XDG_CACHE_HOME="$work/xdg-cache"
export THRONE_ADDR=127.0.0.1:19095
export THRONE_KEY_FILE="$work/data/config/api.key"

"$binary" --headless --data-dir "$work/data" --no-resume --api-listen "$THRONE_ADDR" > "$work/headless.log" 2>&1 &
app_pid=$!
for ((i = 0; i < 80; i++)); do
    if "$ctl" -timeout 1s status >/dev/null 2>&1; then break; fi
    if ! kill -0 "$app_pid" 2>/dev/null; then cat "$work/headless.log"; exit 1; fi
    sleep 0.25
done
"$ctl" -timeout 3s status >/dev/null

python3 - "$work/sample.yaml" <<'PY'
from base64 import b64encode
from pathlib import Path
import sys

private = b64encode(bytes([1]) * 32).decode()
public = b64encode(bytes([2]) * 32).decode()
Path(sys.argv[1]).write_text(f"""proxies:
  - {{name: HTTP Proxy, type: http, server: 192.0.2.10, port: 8080}}
  - {{name: SOCKS4a Proxy, type: socks4a, server: 192.0.2.11, port: 1080}}
  - {{name: WireGuard Lab, type: wireguard, server: 192.0.2.12, port: 51820, ip: 198.51.100.2, private-key: {private}, public-key: {public}}}
  - name: AmneziaWG Lab
    type: awg
    server: 192.0.2.13
    port: 51820
    ip: 198.51.100.3
    private-key: {private}
    public-key: {public}
    amnezia-wg-option:
      jc: 4
      jmin: 40
      jmax: 70
      h1: 101
      h2: 102
      h3: 103
      h4: 104
""")
PY
"$ctl" -json import "$work/sample.yaml" | jq -e '.imported == 4 and .failed == 0'
printf '%s\n' 'socks5h://192.0.2.20:1080#SOCKS5%20Proxy' | "$ctl" -json import - | jq -e '.imported == 1 and .failed == 0'
"$ctl" shutdown >/dev/null
wait "$app_pid"
app_pid=

mkdir -p "$screenshots"
openbox > "$work/window-manager.log" 2>&1 &
"$binary" -appdata "$work/data" > "$work/desktop.log" 2>&1 &
app_pid=$!
for ((i = 0; i < 80; i++)); do
    if window=$(xdotool search --onlyvisible --pid "$app_pid" --name '^Throne [0-9]' | head -n1) && [[ -n "$window" ]]; then break; fi
    if ! kill -0 "$app_pid" 2>/dev/null; then cat "$work/desktop.log"; exit 1; fi
    sleep 0.25
done
[[ -n "${window:-}" ]] || { cat "$work/desktop.log"; exit 1; }
xdotool windowactivate --sync "$window"
xdotool windowsize "$window" 1160 720 windowmove "$window" 40 40
sleep 1
import -window "$window" "$screenshots/profiles.png"
