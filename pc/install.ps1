# Richtet die Statuszeile für die Claude-Nutzungsanzeige unter Windows ein (PowerShell).
# Das Board liefert dieses Skript selbst aus und trägt dabei seine Adresse ein:
#   irm http://claude-usage.local/install.ps1 | iex
# Wieder entfernen (die alte Statuszeile kommt zurück):
#   $env:CLAUDE_USAGE_REMOVE=1; irm http://claude-usage.local/install.ps1 | iex
$ErrorActionPreference = 'Stop'
$board    = '@@BOARD@@'                 # vom Board eingesetzt
$dir      = Join-Path $HOME '.claude'
$script   = Join-Path $dir 'claude-usage-statusline.ps1'
$settings = Join-Path $dir 'settings.json'
$remove   = [bool]$env:CLAUDE_USAGE_REMOVE
$utf8     = New-Object Text.UTF8Encoding $false

if (-not $remove) {
  New-Item -ItemType Directory -Force -Path $dir | Out-Null
  $text = Invoke-RestMethod -Uri "$board/pc/statusline.ps1" -TimeoutSec 10
  # Mit BOM speichern, sonst liest Windows PowerShell Umlaute falsch
  [IO.File]::WriteAllText($script, $text, (New-Object Text.UTF8Encoding $true))
}
# Sicherung nur beim ersten Mal, damit sie den Stand vor der Anzeige behält
$backup = "$settings.vor-claude-usage"
if ((Test-Path $settings) -and -not (Test-Path $backup)) { Copy-Item $settings $backup }

$s = if ((Test-Path $settings) -and (Get-Item $settings).Length) { Get-Content $settings -Raw -Encoding UTF8 | ConvertFrom-Json } else { New-Object PSObject }
function Set-Prop($o, $name, $value) {
  if ($o.PSObject.Properties[$name]) { $o.$name = $value } else { $o | Add-Member -NotePropertyName $name -NotePropertyValue $value }
}
if (-not $s.env) { Set-Prop $s 'env' (New-Object PSObject) }
$old  = if ($s.statusLine) { [string]$s.statusLine.command } else { '' }
$ours = $old -like '*claude-usage-statusline*'
$cmd  = 'powershell -NoProfile -ExecutionPolicy Bypass -File "' + ($script -replace '\\', '/') + '"'

if ($remove) {
  $next = [string]$s.env.CLAUDE_USAGE_NEXT
  $s.env.PSObject.Properties.Remove('CLAUDE_USAGE_NEXT')
  $s.env.PSObject.Properties.Remove('CLAUDE_USAGE_URL')
  if ($ours) {
    if ($next) { Set-Prop $s.statusLine 'command' $next }
    else { $s.PSObject.Properties.Remove('statusLine') }
  }
} else {
  if ($old -and -not $ours) { Set-Prop $s.env 'CLAUDE_USAGE_NEXT' $old }
  Set-Prop $s.env 'CLAUDE_USAGE_URL' "$board/update"
  if (-not $s.statusLine) { Set-Prop $s 'statusLine' (New-Object PSObject) }
  Set-Prop $s.statusLine 'type' 'command'
  Set-Prop $s.statusLine 'command' $cmd
}
if (-not @($s.env.PSObject.Properties).Count) { $s.PSObject.Properties.Remove('env') }
[IO.File]::WriteAllText($settings, ($s | ConvertTo-Json -Depth 20), $utf8)

if ($remove) {
  Remove-Item $script -ErrorAction SilentlyContinue
  Write-Output "Statuszeile der Claude-Nutzungsanzeige entfernt."
} else {
  Write-Output "Fertig: Ab der nächsten Antwort von Claude Code gehen die Werte an $board"
}
if (Test-Path $backup) { Write-Output "Einstellungen vor der ersten Installation: $backup" }
