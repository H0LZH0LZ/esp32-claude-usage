#!/bin/bash
# Schickt Beispielwerte ans Display, ohne Claude Code.
URL="${CLAUDE_USAGE_URL:-http://claude-usage.local/update}"
now=$(date +%s)
curl -s -H 'Content-Type: application/json' "$URL" --data-binary @- <<JSON
{"model":{"display_name":"Opus 5.5"},
 "context_window":{"used_percentage":42},
 "cost":{"total_cost_usd":0.73},
 "rate_limits":{"five_hour":{"used_percentage":${1:-22},"resets_at":$((now+9900))},
                "seven_day":{"used_percentage":${2:-58},"resets_at":$((now+421200))}}}
JSON
echo
