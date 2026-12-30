#!/usr/bin/env bash
set -Eeuo pipefail

binary=$(realpath "$1")
ctl=$(realpath "$2")
screenshots=${3:-}
work=$(mktemp -d)
app_pid=
feed_pid=
wm_pid=
cleanup() {
    if [[ -n "$feed_pid" ]]; then
        kill "$feed_pid" 2>/dev/null || true
        wait "$feed_pid" 2>/dev/null || true
    fi
    if [[ -n "$app_pid" ]]; then
        kill "$app_pid" 2>/dev/null || true
        wait "$app_pid" 2>/dev/null || true
    fi
    if [[ -n "$wm_pid" ]]; then
        kill "$wm_pid" 2>/dev/null || true
        wait "$wm_pid" 2>/dev/null || true
    fi
}

report_failure() {
    echo "Desktop smoke test failed at line $1." >&2
    for log in "$work"/{headless,feed,window-manager,desktop}.log "$work/data/config/logs/"*.log; do
        if [[ -f "$log" ]]; then
            printf '\n--- %s ---\n' "${log##*/}" >&2
            tail -30 "$log" >&2
        fi
    done
    if [[ -n "$wm_pid" ]]; then xwininfo -root -tree >&2 || true; fi
}
trap 'report_failure "$LINENO"' ERR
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
python3 - "$work" > "$work/feed.log" 2>&1 <<'PYTHON' &
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import sys

work = Path(sys.argv[1])


class Feed(BaseHTTPRequestHandler):
    def do_GET(self):
        if (work / "fail-feed").exists():
            status, body = 503, b"secret-error-body-marker"
        else:
            status, body = 200, b"socks5://192.0.2.21:1080#Subscription%20Proxy"
        self.send_response(status)
        self.send_header("Content-Type", "text/plain")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)


with HTTPServer(("127.0.0.1", 0), Feed) as server:
    (work / "feed-port").write_text(str(server.server_port))
    server.serve_forever()
PYTHON
feed_pid=$!
for ((i = 0; i < 40; i++)); do
    if [[ -s "$work/feed-port" ]]; then break; fi
    sleep 0.1
done
"$ctl" -json sub add "http://127.0.0.1:$(cat "$work/feed-port")/feed" --name "Demo Feed" --no-auto-update > /dev/null
feed_group=$("$ctl" -json groups | jq -er '.groups[] | select(.name == "Demo Feed" and .profile_count == 1 and .updated_at > 0) | .id')
before=$("$ctl" -json groups | jq -cer --argjson id "$feed_group" '.groups[] | select(.id == $id)')
touch "$work/fail-feed"
if "$ctl" sub update "$feed_group" > "$work/failed-update.log" 2>&1; then
    echo "Expected the subscription update to fail." >&2
    exit 1
fi
after=$("$ctl" -json groups | jq -cer --argjson id "$feed_group" '.groups[] | select(.id == $id)')
[[ "$before" == "$after" ]]
"$ctl" logs -n 100 > "$work/user-log.txt"
grep -q 'HTTP 503' "$work/user-log.txt"
if grep -q 'secret-error-body-marker' "$work/user-log.txt"; then
    echo "A provider error body was written to the subscription log." >&2
    exit 1
fi
preset=$(realpath "$(dirname "$0")/../res/routes/russia-direct.json")
route_id=$("$ctl" -json call POST /v1/routes --body "$(cat "$preset")" | jq -er '
    .route | select(.name == "Russia Direct" and .default_outbound == -1)
    | select([.rules[].attributes.outbound] == [-2, -2, -1, -2])
    | .id')
"$ctl" route "$route_id" >/dev/null
"$ctl" -json routes | jq -e --argjson id "$route_id" '.routes[] | select(.id == $id and .active) | .active'
"$ctl" shutdown --yes >/dev/null
wait "$app_pid"
app_pid=

if [[ -z "$screenshots" ]]; then exit 0; fi
screenshots=$(realpath -m "$screenshots")
mkdir -p "$screenshots"
openbox > "$work/window-manager.log" 2>&1 &
wm_pid=$!
QT_QPA_PLATFORM=xcb "$binary" -appdata "$work/data" > "$work/desktop.log" 2>&1 &
app_pid=$!
window=$(timeout 45s xdotool search --sync --onlyvisible --all --limit 1 --pid "$app_pid" --class '^[Tt]hrone$')
timeout 8s xdotool windowactivate --sync "$window"
xdotool windowsize "$window" 1160 720 windowmove "$window" 40 40
sleep 1
import -window "$window" "$screenshots/profiles.png"

xdotool key ctrl+n
for ((i = 0; i < 20; i++)); do
    dialog=$(xdotool getactivewindow)
    if [[ "$dialog" != "$window" ]] && [[ $(xdotool getwindowpid "$dialog") == "$app_pid" ]]; then break; fi
    sleep 0.2
done
[[ "$dialog" != "$window" && $(xdotool getwindowpid "$dialog") == "$app_pid" ]]
import -window "$dialog" "$screenshots/profile-editor.png"
