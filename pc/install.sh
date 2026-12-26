#!/bin/bash
# Richtet die Statuszeile für die Claude-Nutzungsanzeige ein (macOS, Linux, Git Bash).
# Das Board liefert dieses Skript selbst aus und trägt dabei seine Adresse ein:
#   curl -fsSL http://claude-usage.local/install.sh | bash
# Wieder entfernen (die alte Statuszeile kommt zurück):
#   curl -fsSL http://claude-usage.local/install.sh | bash -s -- --remove
set -euo pipefail
BOARD="@@BOARD@@"                      # vom Board eingesetzt, z. B. http://claude-usage.local
DIR="$HOME/.claude"
SCRIPT="$DIR/claude-usage-statusline.sh"
SETTINGS="$DIR/settings.json"
MODE="${1:-install}"

if [ "$MODE" != "--remove" ]; then
  mkdir -p "$DIR"
  curl -fsS -m 10 "$BOARD/pc/statusline.sh" -o "$SCRIPT.tmp"
  mv "$SCRIPT.tmp" "$SCRIPT"
  chmod +x "$SCRIPT"
fi
# Sicherung nur beim ersten Mal, damit sie den Stand vor der Anzeige behält
BACKUP="$SETTINGS.vor-claude-usage"
[ -f "$SETTINGS" ] && [ ! -f "$BACKUP" ] && cp "$SETTINGS" "$BACKUP"

# settings.json ändern: Statuszeile setzen, eine vorhandene als CLAUDE_USAGE_NEXT weiterlaufen lassen
if command -v python3 >/dev/null; then
  python3 - "$SETTINGS" "$MODE" "bash $SCRIPT" "$BOARD/update" <<'PY'
import json, os, sys
path, mode, cmd, url = sys.argv[1:]
s = json.load(open(path, encoding="utf-8")) if os.path.exists(path) and os.path.getsize(path) else {}
env = s.get("env") if isinstance(s.get("env"), dict) else {}
sl = s.get("statusLine") if isinstance(s.get("statusLine"), dict) else {}
old = sl.get("command", "")
ours = "claude-usage-statusline" in old
if mode == "--remove":
    nxt = env.pop("CLAUDE_USAGE_NEXT", "")
    env.pop("CLAUDE_USAGE_URL", None)
    if ours:
        if nxt: sl["command"] = nxt; s["statusLine"] = sl
        else: s.pop("statusLine", None)
else:
    if old and not ours: env["CLAUDE_USAGE_NEXT"] = old
    env["CLAUDE_USAGE_URL"] = url
    sl.update({"type": "command", "command": cmd})
    s["statusLine"] = sl
if env: s["env"] = env
else: s.pop("env", None)
tmp = path + ".tmp"
with open(tmp, "w", encoding="utf-8") as f: json.dump(s, f, indent=2, ensure_ascii=False); f.write("\n")
os.replace(tmp, path)
PY
elif command -v jq >/dev/null; then
  [ -s "$SETTINGS" ] || echo '{}' > "$SETTINGS"
  if [ "$MODE" = "--remove" ]; then
    jq '(.statusLine.command // "" | test("claude-usage-statusline")) as $ours
      | (.env.CLAUDE_USAGE_NEXT // "") as $n
      | del(.env.CLAUDE_USAGE_NEXT, .env.CLAUDE_USAGE_URL)
      | if $ours then (if $n != "" then .statusLine.command = $n else del(.statusLine) end) else . end
      | if (.env // {}) == {} then del(.env) else . end' "$SETTINGS" > "$SETTINGS.tmp"
  else
    jq --arg cmd "bash $SCRIPT" --arg url "$BOARD/update" '
      (.statusLine.command // "") as $old
      | (if $old != "" and ($old | test("claude-usage-statusline") | not) then .env.CLAUDE_USAGE_NEXT = $old else . end)
      | .env.CLAUDE_USAGE_URL = $url
      | .statusLine = ((.statusLine // {}) + {type:"command", command:$cmd})' "$SETTINGS" > "$SETTINGS.tmp"
  fi
  mv "$SETTINGS.tmp" "$SETTINGS"
else
  echo "Bitte python3 oder jq installieren, dann noch einmal." >&2
  exit 1
fi

if [ "$MODE" = "--remove" ]; then
  rm -f "$SCRIPT"
  echo "Statuszeile der Claude-Nutzungsanzeige entfernt."
else
  echo "Fertig: Ab der nächsten Antwort von Claude Code gehen die Werte an $BOARD"
fi
[ -f "$BACKUP" ] && echo "Einstellungen vor der ersten Installation: $BACKUP"
exit 0
