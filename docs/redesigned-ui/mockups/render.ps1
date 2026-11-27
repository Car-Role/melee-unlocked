# Renders the Main Stage style frames to PNG, hands-off, with headless Edge (or Chrome).
# Usage:  powershell -File docs\redesigned-ui\mockups\render.ps1 [-Only title,main-menu] [-Out <dir>]
# Output: captures\rui\mockups\<frame>.png  (1920x1080; character-select-43 is 1440x1080)
param(
  [string[]]$Only = @(),
  [string]$Out = ''
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$root = (Resolve-Path (Join-Path $here '..\..\..')).Path
if (-not $Out) { $Out = Join-Path $root 'captures\rui\mockups' }
New-Item -ItemType Directory -Force $Out | Out-Null

$browser = @(
  'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe',
  'C:\Program Files\Microsoft\Edge\Application\msedge.exe',
  'C:\Program Files\Google\Chrome\Application\chrome.exe'
) | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $browser) { throw 'No Edge or Chrome found.' }

# frame name -> width (height is always 1080)
$frames = [ordered]@{
  'title'                  = 1920
  'main-menu'              = 1920
  'online'                 = 1920
  'character-select'       = 1920
  'character-select-ready' = 1920
  'stage-select'           = 1920
  'loading'                = 1920
  'character-select-43'    = 1440
}
$profile = Join-Path $env:TEMP 'rui-mockup-render-profile'
foreach ($name in $frames.Keys) {
  if ($Only.Count -and ($Only -notcontains $name)) { continue }
  $w = $frames[$name]
  $png = Join-Path $Out "$name.png"
  $url = 'file:///' + ((Join-Path $here "$name.html") -replace '\\', '/' -replace ' ', '%20') + '?shot'
  if (Test-Path $png) { Remove-Item $png -Force }
  $args = @(
    '--headless=new', '--disable-gpu', '--hide-scrollbars', '--force-device-scale-factor=1',
    "--window-size=$w,1080", '--virtual-time-budget=3000', '--run-all-compositor-stages-before-draw',
    "--user-data-dir=`"$profile`"", "--screenshot=`"$png`"", "`"$url`""
  )
  Start-Process -FilePath $browser -ArgumentList $args -Wait -WindowStyle Hidden | Out-Null
  if (Test-Path $png) { "{0,-26} {1}" -f $name, $png } else { "{0,-26} FAILED" -f $name }
}
