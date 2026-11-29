# Renders the Main Stage style frames to PNG, hands-off, with headless Edge (or Chrome).
# Usage:  powershell -File docs\redesigned-ui\mockups\render.ps1 [-Only title,main-menu] [-Out <dir>] [-Jpg]
# Output: captures\rui\mockups\<name>.png  (1920x1080; character-select-43 is 1440x1080)
#         -Jpg also writes renders\<render name>.jpg beside this script (the copies index.html shows).
# A name is a file, or a file and a state: "hud-four" opens hud.html#four%20bright (see the table).
param(
  [string[]]$Only = @(),
  [string]$Out = '',
  [switch]$Jpg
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

# name -> file, state (location.hash), width (height is always 1080), name of the JPEG in renders\
function F($file, $state, $w, $jpg) { @{ file = $file; state = $state; w = $w; jpg = $jpg } }
$frames = [ordered]@{
  'title'                            = F 'title' '' 1920 'title'
  'main-menu'                        = F 'main-menu' '' 1920 'main-menu'
  'online'                           = F 'online' '' 1920 'online'
  'character-select'                 = F 'character-select' '' 1920 'css-choosing'
  'character-select-ready'           = F 'character-select-ready' '' 1920 'css-ready'
  'stage-select'                     = F 'stage-select' '' 1920 'sss'
  'loading'                          = F 'loading' '' 1920 'loading'
  'character-select-43'              = F 'character-select-43' '' 1440 'css-43'
  'results'                          = F 'results' '' 1920 'results'
  # mockup round 2
  'online-character-select'          = F 'online-character-select' '' 1920 'online-css-found'
  'online-character-select-searching'= F 'online-character-select' 'searching' 1920 'online-css-searching'
  'ranked-set'                       = F 'ranked-set' '' 1920 'ranked-set'
  'vs-splash'                        = F 'vs-splash' '' 1920 'vs-splash'
  'rank-reveal'                      = F 'rank-reveal' '' 1920 'rank-reveal'
  'name-entry'                       = F 'name-entry' '' 1920 'name-entry'
  'name-entry-code'                  = F 'name-entry' 'code' 1920 'name-entry-code'
  'settings'                         = F 'settings' '' 1920 'settings'
  'toasts'                           = F 'toasts' '' 1920 'toasts'
  'toasts-match'                     = F 'toasts' 'match' 1920 'toasts-match'
  'toasts-sheet'                     = F 'toasts' 'sheet' 1920 'toasts-sheet'
  'training'                         = F 'training' '' 1920 'training'
  'training-bright'                  = F 'training' 'bright' 1920 'training-bright'
  'hud'                              = F 'hud' '' 1920 'hud-1v1-dark'
  'hud-bright'                       = F 'hud' 'bright' 1920 'hud-1v1-bright'
  'hud-four'                         = F 'hud' 'four bright' 1920 'hud-4p-teams'
  'hud-ready'                        = F 'hud' 'ready' 1920 'hud-ready'
  'hud-go'                           = F 'hud' 'go' 1920 'hud-go'
  'hud-game'                         = F 'hud' 'game' 1920 'hud-game'
  'pause'                            = F 'pause' '' 1920 'pause'
  'pause-training'                   = F 'pause' 'training' 1920 'pause-training'
  # mockup round 3 (designer A): the states round 2 left in the text
  'hud-emblems'                      = F 'hud' 'emblems' 1920 'hud-emblems'
  'hud-ffa'                          = F 'hud' 'ffa' 1920 'hud-ffa'
  'hud-ffa-bright'                   = F 'hud' 'ffa bright' 1920 'hud-ffa-bright'
  'hud-time'                         = F 'hud' 'time' 1920 'hud-time'
  'hud-coin'                         = F 'hud' 'coin bright' 1920 'hud-coin'
  'hud-stamina'                      = F 'hud' 'stamina' 1920 'hud-stamina'
  'hud-classic'                      = F 'hud' 'classic' 1920 'hud-classic'
  'hud-strip'                        = F 'hud' 'strip' 1920 'hud-stock-loss'
  'hud-ready-four'                   = F 'hud' 'four ready' 1920 'hud-ready-4p'
  'hud-game-team'                    = F 'hud' 'four game bright' 1920 'hud-game-team'
  'hud-timeup'                       = F 'hud' 'time timeup' 1920 'hud-time-up'
  'hud-sudden'                       = F 'hud' 'sudden' 1920 'hud-sudden-death'
  'hud-complete'                     = F 'hud' 'complete' 1920 'hud-complete'
  'hud-failure'                      = F 'hud' 'failure bright' 1920 'hud-failure'
  'pause-none'                       = F 'pause' 'none' 1920 'pause-no-pauser'
  'pause-p3'                         = F 'pause' 'p3 four' 1920 'pause-p3-four'
  'pause-camera'                     = F 'pause' 'camera' 1920 'pause-camera'
  'training-custom'                  = F 'training' 'custom' 1920 'training-custom'
  'character-select-states'          = F 'character-select-states' '' 1920 'css-states'
  'character-select-teams'           = F 'character-select-states' 'teams' 1920 'css-teams'
  'character-select-1p'              = F 'character-select-states' 'onep' 1920 'css-1p'
  'online-character-select-starting' = F 'online-character-select' 'starting' 1920 'online-css-starting'
  'online-character-select-error'    = F 'online-character-select' 'error' 1920 'online-css-error'
  'online-character-select-chat'     = F 'online-character-select' 'chat' 1920 'online-css-chat'
  'online-character-select-unranked' = F 'online-character-select' 'unranked' 1920 'online-css-unranked'
  'online-character-select-doubles'  = F 'online-character-select' 'doubles' 1920 'online-css-doubles'
  # end of designer A's round-3 block
}
if ($Jpg) {
  Add-Type -AssemblyName System.Drawing
  $jpgDir = Join-Path $here 'renders'
  $codec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }
  $q = New-Object System.Drawing.Imaging.EncoderParameters 1
  $q.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality, [long]88)
}
$profile = Join-Path $env:TEMP 'rui-mockup-render-profile'
foreach ($name in $frames.Keys) {
  if ($Only.Count -and ($Only -notcontains $name)) { continue }
  $f = $frames[$name]
  $w = $f.w
  $png = Join-Path $Out "$name.png"
  $url = 'file:///' + ((Join-Path $here "$($f.file).html") -replace '\\', '/' -replace ' ', '%20') + '?shot'
  if ($f.state) { $url += '#' + ($f.state -replace ' ', '%20') }
  if (Test-Path $png) { Remove-Item $png -Force }
  $args = @(
    '--headless=new', '--disable-gpu', '--hide-scrollbars', '--force-device-scale-factor=1',
    "--window-size=$w,1080", '--virtual-time-budget=3000', '--run-all-compositor-stages-before-draw',
    "--user-data-dir=`"$profile`"", "--screenshot=`"$png`"", "`"$url`""
  )
  Start-Process -FilePath $browser -ArgumentList $args -Wait -WindowStyle Hidden | Out-Null
  if (-not (Test-Path $png)) { "{0,-36} FAILED" -f $name; continue }
  if ($Jpg) {
    $img = [System.Drawing.Image]::FromFile($png)
    $img.Save((Join-Path $jpgDir "$($f.jpg).jpg"), $codec, $q)
    $img.Dispose()
  }
  "{0,-36} {1}" -f $name, $png
}
