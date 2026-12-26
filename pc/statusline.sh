#!/bin/bash
# Statuszeile für Claude Code (macOS, Linux, Git Bash unter Windows).
# Zeigt Modell, Kontext, Limits und Kosten im Terminal und schickt die Daten an das Display.
#
# Adresse des Boards, falls claude-usage.local nicht klappt, z. B. in ~/.bashrc:
#   export CLAUDE_USAGE_URL=http://192.168.178.57/update
# Eine schon vorhandene Statuszeile läuft weiter, wenn ihr Befehl hier steht; dann zeigt
# das Terminal deren Ausgabe statt der eigenen:
#   export CLAUDE_USAGE_NEXT="bash ~/.claude/meine-statuszeile.sh"
URL="${CLAUDE_USAGE_URL:-http://claude-usage.local/update}"

d=$(cat)

# Im Hintergrund senden, damit die Statuszeile nie wartet
printf '%s' "$d" | curl -s -m 2 -H 'Content-Type: application/json' --data-binary @- "$URL" >/dev/null 2>&1 &

if [ -n "$CLAUDE_USAGE_NEXT" ]; then
  printf '%s' "$d" | bash -c "$CLAUDE_USAGE_NEXT"
  exit 0
fi

if ! command -v jq >/dev/null; then
  echo "Claude Usage (jq fehlt für die Anzeige hier)"
  exit 0
fi
echo "$d" | jq -r '
  def p: if . == null then empty else (. | floor | tostring) + "%" end;
  [ .model.display_name,
    ("Kontext " + (.context_window.used_percentage // 0 | floor | tostring) + "%"),
    (.rate_limits.five_hour.used_percentage | p | "5h " + .),
    (.rate_limits.seven_day.used_percentage | p | "Woche " + .),
    ("$" + ((.cost.total_cost_usd // 0) * 100 | round / 100 | tostring))
  ] | join(" · ")'
