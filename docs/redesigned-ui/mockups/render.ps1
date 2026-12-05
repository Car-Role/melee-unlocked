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
  'stage-select-nohover'             = F 'stage-select' 'nohover' 1920 'sss-nohover'
  'stage-select-random'              = F 'stage-select' 'random' 1920 'sss-random'
  'stage-select-casual'              = F 'stage-select' 'casual' 1920 'sss-casual'
  'stage-select-counterpick'         = F 'stage-select' 'counterpick' 1920 'sss-counterpick'
  'loading-ready'                    = F 'loading' 'ready' 1920 'loading-ready'
  'loading-four'                     = F 'loading' 'four' 1920 'loading-four'
  'loading-online'                   = F 'loading' 'online' 1920 'loading-online'
  'results-four'                     = F 'results' 'four' 1920 'results-four'
  'results-teams'                    = F 'results' 'teams' 1920 'results-teams'
  'results-nocontest'                = F 'results' 'nocontest' 1920 'results-no-contest'
  'rank-reveal-frame0'               = F 'rank-reveal' 'frame0' 1920 'rank-reveal-frame0'
  'rank-reveal-down'                 = F 'rank-reveal' 'down' 1920 'rank-reveal-down'
  'rank-reveal-same'                 = F 'rank-reveal' 'same' 1920 'rank-reveal-no-change'
  'rank-reveal-placement'            = F 'rank-reveal' 'placement' 1920 'rank-reveal-placement'
  'ranked-set-waiting'               = F 'ranked-set' 'waiting' 1920 'ranked-set-waiting'
  'ranked-set-counterpick'           = F 'ranked-set' 'counterpick' 1920 'ranked-set-counterpick'
  'vs-splash-offline'                = F 'vs-splash' 'offline' 1920 'vs-splash-offline'
  'vs-splash-teams'                  = F 'vs-splash' 'teams' 1920 'vs-splash-teams'
  'name-entry-empty'                 = F 'name-entry' 'empty' 1920 'name-entry-empty'
  'name-entry-full'                  = F 'name-entry' 'full' 1920 'name-entry-full'
  'name-entry-dup'                   = F 'name-entry' 'dup' 1920 'name-entry-saved'
  'name-entry-code-error'            = F 'name-entry' 'code error' 1920 'name-entry-code-error'
  'toasts-select'                    = F 'toasts' 'select' 1920 'toasts-select'
  'toasts-training'                  = F 'toasts' 'training' 1920 'toasts-training'
  'toasts-settings'                  = F 'toasts' 'settings' 1920 'toasts-settings'
  'title-bright'                     = F 'title' 'bright' 1920 'title-bright'
  'title-pressed'                    = F 'title' 'pressed' 1920 'title-pressed'
  'title-offline'                    = F 'title' 'offline' 1920 'title-offline'
  'hud-minimal'                      = F 'hud' 'minimal' 1920 'hud-minimal'
  'hud-hours'                        = F 'hud' 'hours' 1920 'hud-hours'
  'hud-fade'                         = F 'hud' 'fade bright' 1920 'hud-fade'
  'hud-gutter'                       = F 'hud' 'gutter' 1920 'hud-gutter'
  'stage-select-confirmed'           = F 'stage-select' 'confirmed' 1920 'sss-confirmed'
  'ranked-set-picked'                = F 'ranked-set' 'picked' 1920 'ranked-set-picked'
  'ranked-set-timeout'               = F 'ranked-set' 'timeout' 1920 'ranked-set-timeout'
  'motion-banners'                    = F 'motion' 'banners' 1920 'motion-banners'
  'motion-lockin'                     = F 'motion' 'lockin' 1920 'motion-lockin'
  'motion-hover'                      = F 'motion' 'hover' 1920 'motion-hover'
  'motion-pause'                      = F 'motion' 'pause' 1920 'motion-pause'
  'motion-results'                    = F 'motion' 'results' 1920 'motion-results'
  'motion-splash'                     = F 'motion' 'splash' 1920 'motion-splash'
  'motion-rank'                       = F 'motion' 'rank' 1920 'motion-rank'
  # mockup round 3 (designer B): the surfaces that had no frame
  'menu-tree'                         = F 'menu-tree' '' 1920 'menu-tree'
  'menu-tree-vs'                      = F 'menu-tree' 'vs' 1920 'menu-tree-vs'
  'menu-tree-special'                 = F 'menu-tree' 'special' 1920 'menu-tree-special'
  'rules'                             = F 'rules' '' 1920 'rules'
  'rules-additional'                  = F 'rules' 'additional' 1920 'rules-additional'
  'rules-items'                       = F 'rules' 'items' 1920 'rules-items'
  'rules-stages'                      = F 'rules' 'stages' 1920 'rules-stages'
  'tournament'                        = F 'tournament' '' 1920 'tournament'
  'tournament-bracket'                = F 'tournament' 'bracket' 1920 'tournament-bracket'
  'event-select'                      = F 'event-select' '' 1920 'event-select'
  'event-select-locked'               = F 'event-select' 'locked' 1920 'event-select-locked'
  'trophies'                          = F 'trophies' '' 1920 'trophies'
  'trophies-lottery'                  = F 'trophies' 'lottery' 1920 'trophies-lottery'
  'trophies-collection'               = F 'trophies' 'collection' 1920 'trophies-collection'
  'data'                              = F 'data' '' 1920 'data'
  'data-sound'                        = F 'data' 'sound' 1920 'data-sound'
  'data-options'                      = F 'data' 'options' 1920 'data-options'
  'data-erase'                        = F 'data' 'erase' 1920 'data-erase'
  'online-states'                     = F 'online-states' '' 1920 'online-states'
  'online-states-signin'              = F 'online-states' 'signin' 1920 'online-states-signin'
  'online-states-error'               = F 'online-states' 'error' 1920 'online-states-error'
  'online-states-lost'                = F 'online-states' 'lost' 1920 'online-states-lost'
  'disconnect'                        = F 'disconnect' '' 1920 'disconnect'
  'disconnect-waiting'                = F 'disconnect' 'waiting' 1920 'disconnect-waiting'
  'disconnect-desync'                 = F 'disconnect' 'desync' 1920 'disconnect-desync'
  'arena'                             = F 'arena' '' 1920 'arena'
  'arena-wide'                        = F 'arena' 'wide' 1920 'arena-wide'
  'settings-pages'                    = F 'settings-pages' '' 1920 'settings-pages'
  'settings-pages-audio'              = F 'settings-pages' 'audio' 1920 'settings-pages-audio'
  'settings-pages-game'               = F 'settings-pages' 'game' 1920 'settings-pages-game'
  'settings-pages-controls'           = F 'settings-pages' 'controls' 1920 'settings-pages-controls'
  'settings-pages-overlays'           = F 'settings-pages' 'overlays' 1920 'settings-pages-overlays'
  'settings-pages-gecko'              = F 'settings-pages' 'gecko' 1920 'settings-pages-gecko'
  'settings-pages-mods'               = F 'settings-pages' 'mods' 1920 'settings-pages-mods'
  'controller-config'                 = F 'controller-config' '' 1920 'controller-config'
  'controller-config-trigger'         = F 'controller-config' 'trigger' 1920 'controller-config-trigger'
  'replay'                            = F 'replay' '' 1920 'replay'
  'replay-live'                       = F 'replay' 'live' 1920 'replay-live'
  'replay-clean'                      = F 'replay' 'clean' 1920 'replay-clean'
  'practice-menu'                     = F 'practice-menu' '' 1920 'practice-menu'
  'practice-menu-queue'               = F 'practice-menu' 'queue' 1920 'practice-menu-queue'
  'practice-menu-warmup'              = F 'practice-menu' 'warmup' 1920 'practice-menu-warmup'
  'net-overlay'                       = F 'net-overlay' '' 1920 'net-overlay'
  'net-overlay-unstable'              = F 'net-overlay' 'unstable' 1920 'net-overlay-unstable'
  'net-overlay-bright'                = F 'net-overlay' 'bright' 1920 'net-overlay-bright'
  'prompts'                           = F 'prompts' '' 1920 'prompts'
  'prompts-gecko'                     = F 'prompts' 'gecko' 1920 'prompts-gecko'
  'prompts-reach'                     = F 'prompts' 'reach' 1920 'prompts-reach'
  'prompts-soon'                      = F 'prompts' 'soon' 1920 'prompts-soon'
  # 4:3 (1440 x 1080)
  'title-43'                         = F 'title' 'r43' 1440 'title-43'
  'main-menu-43'                     = F 'main-menu' 'r43' 1440 'main-menu-43'
  'online-character-select-43'       = F 'online-character-select' 'r43' 1440 'online-character-select-43'
  'name-entry-43'                    = F 'name-entry' 'r43' 1440 'name-entry-43'
  'name-entry-code-43'               = F 'name-entry' 'code r43' 1440 'name-entry-code-43'
  'ranked-set-43'                    = F 'ranked-set' 'r43' 1440 'ranked-set-43'
  'vs-splash-43'                     = F 'vs-splash' 'r43' 1440 'vs-splash-43'
  'rank-reveal-43'                   = F 'rank-reveal' 'r43' 1440 'rank-reveal-43'
  'stage-select-43'                  = F 'stage-select' 'r43' 1440 'stage-select-43'
  'loading-43'                       = F 'loading' 'r43' 1440 'loading-43'
  'results-43'                       = F 'results' 'r43' 1440 'results-43'
  'hud-43'                           = F 'hud' 'r43' 1440 'hud-43'
  'hud-four-43'                      = F 'hud' 'four bright r43' 1440 'hud-four-43'
  'hud-ffa-43'                       = F 'hud' 'ffa r43' 1440 'hud-ffa-43'
  'hud-go-43'                        = F 'hud' 'go r43' 1440 'hud-go-43'
  'hud-game-43'                      = F 'hud' 'game r43' 1440 'hud-game-43'
  'training-43'                      = F 'training' 'r43' 1440 'training-43'
  'pause-43'                         = F 'pause' 'r43' 1440 'pause-43'
  'pause-four-43'                    = F 'pause' 'p3 four r43' 1440 'pause-four-43'
  'pause-training-43'                = F 'pause' 'training r43' 1440 'pause-training-43'
  'settings-43'                      = F 'settings' 'r43' 1440 'settings-43'
  'online-searching'                 = F 'online' 'searching' 1920 'online-searching'
  'online-error'                     = F 'online' 'error' 1920 'online-error'
  'online-signedout'                 = F 'online' 'signedout' 1920 'online-signedout'
  'online-chat'                      = F 'online' 'chat' 1920 'online-chat'
  'online-43'                        = F 'online' 'r43' 1440 'online-43'
  'online-searching-43'              = F 'online' 'searching r43' 1440 'online-searching-43'
  'toasts-43'                        = F 'toasts' 'r43' 1440 'toasts-43'
  'toasts-match-43'                  = F 'toasts' 'match r43' 1440 'toasts-match-43'
  'vs-splash-teams-43'               = F 'vs-splash' 'teams r43' 1440 'vs-splash-teams-43'
  'motion-title'                     = F 'motion' 'title' 1920 'motion-title'
  'motion-loading'                   = F 'motion' 'loading' 1920 'motion-loading'
  'motion-toasts'                    = F 'motion' 'toasts' 1920 'motion-toasts'
  # mockup round 3 (designer B), part 2: new states, 4:3, motion strips
  'arena-turn'                        = F 'arena' 'turn' 1920 'arena-turn'
  'event-select-archives'             = F 'event-select' 'archives' 1920 'event-select-archives'
  'tournament-winnerout'              = F 'tournament' 'winnerout' 1920 'tournament-winnerout'
  'settings-pages-search'             = F 'settings-pages' 'search' 1920 'settings-pages-search'
  'notices'                           = F 'notices' '' 1920 'notices'
  'notices-unlock'                    = F 'notices' 'unlock' 1920 'notices-unlock'
  'notices-stage'                     = F 'notices' 'stage' 1920 'notices-stage'
  'menu-tree-43'                      = F 'menu-tree' 'r43' 1440 'menu-tree-43'
  'menu-tree-special-43'              = F 'menu-tree' 'special r43' 1440 'menu-tree-special-43'
  'rules-43'                          = F 'rules' 'r43' 1440 'rules-43'
  'event-select-43'                   = F 'event-select' 'r43' 1440 'event-select-43'
  'data-43'                           = F 'data' 'r43' 1440 'data-43'
  'online-states-43'                  = F 'online-states' 'r43' 1440 'online-states-43'
  'settings-pages-43'                 = F 'settings-pages' 'r43' 1440 'settings-pages-43'
  'disconnect-43'                     = F 'disconnect' 'r43' 1440 'disconnect-43'
  'practice-menu-43'                  = F 'practice-menu' 'r43' 1440 'practice-menu-43'
  'replay-43'                         = F 'replay' 'r43' 1440 'replay-43'
  'net-overlay-43'                    = F 'net-overlay' 'r43' 1440 'net-overlay-43'
  'prompts-reach-43'                  = F 'prompts' 'reach r43' 1440 'prompts-reach-43'
  'motion-b'                          = F 'motion-b' '' 1920 'motion-b'
  'motion-b-grid'                     = F 'motion-b' 'grid' 1920 'motion-b-grid'
  'motion-b-band'                     = F 'motion-b' 'band' 1920 'motion-b-band'
  'motion-b-prompt'                   = F 'motion-b' 'prompt' 1920 'motion-b-prompt'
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
