# Statuszeile für Claude Code unter Windows (PowerShell).
# Zeigt Modell, Kontext, Limits und Kosten im Terminal und schickt die Daten an das Display.
#
# Adresse des Boards, falls claude-usage.local nicht klappt:
#   setx CLAUDE_USAGE_URL http://192.168.178.57/update
$url = if ($env:CLAUDE_USAGE_URL) { $env:CLAUDE_USAGE_URL } else { 'http://claude-usage.local/update' }
$raw = [Console]::In.ReadToEnd()
$d = $raw | ConvertFrom-Json

# Nur die Werte fürs Display schicken, keine Pfade, Sitzungs-IDs oder Namen von Ordnern
$send = [ordered]@{
  model          = @{ display_name = $d.model.display_name }
  context_window = @{ used_percentage = $d.context_window.used_percentage }
  cost           = @{ total_cost_usd = $d.cost.total_cost_usd }
  rate_limits    = $d.rate_limits
} | ConvertTo-Json -Depth 5 -Compress
try {
  Invoke-RestMethod -Uri $url -Method Post -Body ([Text.Encoding]::UTF8.GetBytes($send)) `
    -ContentType 'application/json' -TimeoutSec 1 | Out-Null
} catch { }

# Vorhandene Statuszeile weiter nutzen: setx CLAUDE_USAGE_NEXT "powershell -File C:\\pfad\\alt.ps1"
if ($env:CLAUDE_USAGE_NEXT) {
  $raw | cmd /c $env:CLAUDE_USAGE_NEXT
  exit 0
}

$parts = @($d.model.display_name)
$ctx = if ($d.context_window.used_percentage) { [math]::Floor($d.context_window.used_percentage) } else { 0 }
$parts += "Kontext $ctx%"
if ($d.rate_limits.five_hour) { $parts += "5h $([math]::Floor($d.rate_limits.five_hour.used_percentage))%" }
if ($d.rate_limits.seven_day) { $parts += "Woche $([math]::Floor($d.rate_limits.seven_day.used_percentage))%" }
$parts += ('$' + ('{0:N2}' -f [double]$d.cost.total_cost_usd))
Write-Output ($parts -join ' · ')
