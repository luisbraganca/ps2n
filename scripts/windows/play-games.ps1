# SPDX-License-Identifier: GPL-3.0-or-later
<#
.SYNOPSIS
Games as they are played: each game of a list made by a PS2Native folder's own wizard, played in a window with a list
of presses, and its session held to stock PCSX2.

.DESCRIPTION
What a comparison of two runs cannot show is how a game goes as its player has it: in a window, at the console's pace,
VU1 on PCSX2's VU thread, the game compiling beside itself what it meets for the first time. Twice a fault of that kind
got past every test and was found by a run of this sort (docs\adr\0104, docs\adr\0106). This makes such runs, of games
taken into play by lists of presses, and says of each whether it passed (docs\adr\0105, docs\adr\0108;
docs\development.md, "Games as they are played").

For each game of -List (a line "<key> | <disc image>" each), its disc read where it is, with the presses of
<Pads>\<key>\play.pad, which says how long the session is and where its play begins ("# session: <frames> frames, in
play from frame <frame>"):

  make    the folder's own wizard makes the game, every default accepted, its opening played by itself, with nothing but
          Windows on PATH. One game after the other: the compile uses every processor
  first   a copy of the game's folder started as its launcher starts it (ps2n-host -settings <folder>\settings.txt: a
          window, PCSX2's VU thread as the settings have it, compiling beside itself, its session written down), on the
          hidden desktop, muted, keys only, with the presses, at the console's pace: a player's first session. One at a
          time unless -FirstAtOnce says otherwise, since the pace it keeps is part of what is looked at. Passed where it
          ran to its last frame, wrote its session down, no compile beside it failed, and what it met did not stay
          interpreted (-StaysInterpreted: so many stretches of 300 frames in a row, in play, with more than a hundredth
          of the EE's cycles or a twentieth of the vector units' or the IOP's blocks carried out by an interpreter).
          Where the computer has no processors to spare for it, the runtime compiles nothing beside the game: what
          stays interpreted is not judged then, and the result's line says "no processors to spare"
  gate    the session again without a window (game.ps1 -Replay, VU1 on the CPU thread), from a folder made without the
          opening, held to the console's pace, with the compile beside the game, against the first's folder without it.
          Passed where the two are the same run (the fingerprint of the run at every event test, pictures and the
          sound hardware's state along the way, the EE's cycles at the end), both ran to the last frame, and a module
          compiled beside the game was put in use
  after   the folder's own compile when its first session has ended, as its launcher starts it then (ps2n-remake): what
          the session met, and the game compiled for how it is played, its modules made to count and the session run
          again with them, up to its first ten minutes (docs\adr\0045). A player's folder has those counts from its
          second start on: what is held to stock PCSX2 after this part, and what is timed, is the code compiled with them (the part
          was `ps2n-remake --before-play` at first, which never counts: docs\adr\0109). Passed where it ends well and
          the folder has its counts
  stock   stock PCSX2's recompilers and then the compiled game, held to each other at every sync point, in the
          pictures and in the sound hardware's state. Passed where they are the same; and where only registers differ,
          for a game whose list of presses names every kind of register that does, with the cause ("# held to stock:
          registers (fpu, general): ...", of general, fpu, cop0, vu0, vu1, iop); and where the compiled run, after the
          part `after`, interpreted next to nothing of the session (over the whole run, no more than the measures of
          -StaysInterpreted). The result's line says at how many sync points each kind differed: read it against the
          cause named. The stock run writes every sync point down for the compiled run to be held to, some 108 bytes
          each: 9 to 44 GB for thirty sessions of six minutes by their counts, and 134 GB for one, deleted when the
          part is over. So -StockAtOnce of them at a time, none begun with less than -StockRoom GB free on the disk
          of the runs, and one that leaves that disk less than -RoomFloor GB is stopped, and failed
  thread  the session again without a window with VU1 on PCSX2's VU thread, as it is played, with the look ahead
          (docs\adr\0106) and without it, -ThreadRounds times each way, a game's runs -ThreadAtOnce at a time (all six
          of them by default), each from a twin of its folder: the game's own runs are the load the check needs, and
          so it is the same check whether the list has one game or thirty. What that thread tells a program comes in
          the computer's time, so no two such runs are the same, and a comparison of two runs has VU1 on the CPU
          thread: what is counted here is how many of VU1's programs the game starts, which is the pictures it draws.
          A game whose runs do not all start the same count gets as many runs again: such runs differ by much, and
          the median of three says little. Passed where it starts no fewer with the look ahead: the median of those
          runs at least -ThreadLeast percent of the median without. It wants the computer to itself, its own runs
          apart: with other work on the processors that thread is late both ways, both start fewer programs and
          the difference goes (with five other runs beside, the program with the fault it is there for passed in
          three of four sessions). So each lot of a game's runs begins only where other work has at most
          -ThreadBusy percent of the processors' time, which is waited for, -ThreadWait minutes at the longest;
          else the part fails, not run, as it does where that cannot be read (-ThreadBusy 100: not looked at)
  table   the results as a table, <Out>\table.md

A line for each part of each game in <Out>\results.txt (the time, the key, the part, PASSED or FAILED or SAID, and what
was found); what each program said in <Out>\logs. It ends with 1 where a part of a game failed.

-Kit is the PS2Native folder whose programs are tried, and the games are made in it: a folder made for this (a release's
download unpacked, kit.ps1 -Out), never the maintainer's own. The copies the sessions are played from, the folder made
without the opening and everything else go to -Out. The runs again use game.ps1, and so the development tree's folder
of runs (build\windows-clang\ps2n\tests\game).

Run it on the hidden desktop: the wizard and the game have windows. Every step waits while a game is played from
build\kit, at below-normal priority.

.EXAMPLE
& scripts\windows\hidden.ps1 -Script play-games.ps1 -Output build\measure\play-games\play-games.log -Arguments '-Bios C:\bios\scph70004.bin -Kit build\measure\play-games\PS2Native'
& scripts\windows\hidden.ps1 -Script play-games.ps1 -Output build\measure\play-games\gates.log -Arguments '-Bios C:\bios\scph70004.bin -Kit build\measure\play-games\PS2Native -Parts gate,after,stock,table -AtOnce 3'
#>
param(
    [string]$Bios = $env:PS2N_BIOS,
    # The PS2Native folder whose programs are tried, and in which the games are made.
    [Parameter(Mandatory = $true)][string]$Kit,
    # The games: "<key> | <disc image>", a line each; lines that begin with # are left out.
    [string]$List = 'build\measure\play-games.txt',
    # Where each game's presses are: <key>\play.pad.
    [string]$Pads = 'tests\games',
    # Only these, by their keys, separated by commas.
    [string]$Games = '',
    [string]$Parts = 'make,first,gate,after,stock,thread,table',
    # Where the copies played from, the logs and the results go.
    [string]$Out = 'build\measure\play-games',
    # How many games' first sessions at a time, and how many games' runs again.
    [int]$FirstAtOnce = 1,
    [int]$AtOnce = 3,
    # Held to stock PCSX2: how many games at a time, whatever -AtOnce says (each writes a record of 5 to more than 100
    # GB while it runs), the room in GB the disk of the runs must have for one to begin, and the room under which one
    # is stopped.
    [int]$StockAtOnce = 1,
    [int]$StockRoom = 80,
    [int]$RoomFloor = 25,
    # With PCSX2's VU thread: how many of a game's runs at a time, how many runs each way, and the least a game may
    # start of VU1's programs with the look ahead, in percent of what it starts without.
    [int]$ThreadAtOnce = 6,
    [int]$ThreadRounds = 3,
    [int]$ThreadLeast = 85,
    # The most other work the computer may have when a game's runs with that thread begin, in percent of its
    # processors' time (100: not looked at), and how many minutes less of it is waited for. (The program with ADR
    # 0106's fault failed this part in both its games with two other runs beside the six, a fifth of that time, and
    # with one; with five beside it passed in one of the two, and in both of ADR 0106's own sessions.)
    [int]$ThreadBusy = 25,
    [int]$ThreadWait = 10,
    # The console's clock at the start of every session: one moment, so that a session in the window is the run its
    # presses were worked out on.
    [string]$Clock = '2026-12-30T12:00:00',
    # How many stretches of 300 frames in a row, in play, code met for the first time may stay interpreted.
    [int]$StaysInterpreted = 6,
    [int]$WizardMinutes = 60,
    # One game's parts in a process of its own, as this script starts them where several go at a time.
    [switch]$One
)

$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot 'common.ps1')
Set-QuietPriority
Set-Location $Ps2nRoot

# (The path whole, with this system's separators and no last backslash: it is given on in quotes to the processes of
# single games, where a backslash before the closing quote would take the quote away.)
function InRoot([string]$path) {
    $whole = if ([IO.Path]::IsPathRooted($path)) { $path } else { Join-Path $Ps2nRoot $path }
    return [IO.Path]::GetFullPath($whole).TrimEnd('\')
}
# Whether a folder is one games are played from on this computer, or inside one (common.ps1's $Ps2nPlayedFrom: the
# maintainer's own PS2Native folder). Nothing is made, started or stopped there by a script.
function Test-PlayedFrom([string]$Folder) {
    foreach ($pattern in $Ps2nPlayedFrom) { if ("$Folder\x" -like $pattern) { return $true } }
    return $false
}
if (-not $Bios -or -not (Test-Path -LiteralPath $Bios -PathType Leaf)) { throw "Give the BIOS image: -Bios <file>, or PS2N_BIOS." }
$kitDir = InRoot $Kit
if (-not (Test-Path -LiteralPath (Join-Path $kitDir 'runtime\ps2n-wizard.exe'))) { throw "$kitDir is not a PS2Native folder with its wizard (runtime\ps2n-wizard.exe)." }
if (Test-PlayedFrom $kitDir) { throw "$kitDir is a folder games are played from (build\kit is the maintainer's own PS2Native folder): games are tried in a folder made for it (docs\development.md, 'Games as they are played')." }
$outDir = InRoot $Out
if (Test-PlayedFrom $outDir) { throw "$outDir is in a folder games are played from: give another -Out." }
$padsDir = InRoot $Pads
$listFile = InRoot $List
$bareKit = Join-Path $outDir 'bare\PS2Native'
$logs = Join-Path $outDir 'logs'
$results = Join-Path $outDir 'results.txt'
$runs = Join-Path $Ps2nRoot 'build\windows-clang\ps2n\tests\game\play-games'
$inv = [Globalization.CultureInfo]::InvariantCulture
$what = @($Parts -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
$wanted = @($Games -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
New-Item -ItemType Directory -Force $logs, (Join-Path $outDir 'play'), (Join-Path $outDir 'shots'), (Join-Path $kitDir 'games') | Out-Null
$kRecall = 0x400000   # FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS: a placeholder a cloud drive has not fetched whole

# A line of results.txt. Several games' parts run at the same time: one writes at a time.
function Note([string]$Key, [string]$Part, [string]$Verdict, [string]$Text) {
    $lock = New-Object Threading.Mutex($false, 'ps2n-play-games-results')
    $null = $lock.WaitOne()
    try { Add-Content -LiteralPath $results -Value ("{0}`t{1}`t{2}`t{3}`t{4}" -f (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'), $Key, $Part, $Verdict, $Text) -Encoding utf8 }
    finally { $lock.ReleaseMutex(); $lock.Dispose() }
}
function Short([string]$Text, [int]$Most = 300) { $Text.Substring(0, [Math]::Min($Most, $Text.Length)) }
function Get-Made([string]$Image, [string]$In) {
    @(Get-ChildItem -LiteralPath $In -Directory -ErrorAction SilentlyContinue |
            Where-Object { (Test-Path -LiteralPath (Join-Path $_.FullName 'make.txt')) -and (@(Get-Content -LiteralPath (Join-Path $_.FullName 'make.txt') -Encoding UTF8) -contains "image=$Image") } |
            Select-Object -First 1).FullName
}
# The programs of a game's folder that are not -Kit's own. A folder made by an earlier -Kit, or played from a copy of
# one, would have what it runs pass for the programs tried.
function Get-OtherPrograms([string]$Folder) {
    $other = @()
    foreach ($pair in @(@('ps2n-host.exe', 'runtime\ps2n-host.exe'), @('ps2n-remake.exe', 'runtime\ps2n-remake.exe'), @('toolchain\bin\ps2n-recomp.exe', 'toolchain\bin\ps2n-recomp.exe'))) {
        $theirs = Join-Path $Folder $pair[0]; $ours = Join-Path $kitDir $pair[1]
        # (One the folder is without is not another: a twin for a run again has no toolchain.)
        if (-not (Test-Path -LiteralPath $ours) -or -not (Test-Path -LiteralPath $theirs)) { continue }
        $mine = "$((Get-FileHash -LiteralPath $ours -ErrorAction SilentlyContinue).Hash)"; $held = "$((Get-FileHash -LiteralPath $theirs -ErrorAction SilentlyContinue).Hash)"
        if ($mine -and $held -and $mine -ne $held) { $other += $pair[0] }
    }
    return $other
}
# Whether a part may go on with a folder: FAILED, and said, where its programs are not -Kit's.
function Test-Programs([string]$Key, [string]$Part, [string]$Folder) {
    $other = @(Get-OtherPrograms $Folder)
    if ($other.Count -eq 0) { return $true }
    Stamp "${Key}: $Folder has other programs than -Kit's ($($other -join ', ')): not what is tried here"
    Note $Key $Part 'FAILED' "its folder has other programs than -Kit's ($($other -join ', ')): delete it, and make and play the game again"
    return $false
}
function Wait-Disc([string]$Key, [string]$Image) {
    $said = $false
    while ((([int](Get-Item -LiteralPath $Image).Attributes) -band $kRecall) -ne 0) {
        if (-not $said) { Stamp "${Key}: its disc is not all on this computer yet (a cloud drive is fetching it): waiting"; $said = $true }
        Start-Sleep -Seconds 20
    }
}
# What a game's list of presses says of its session: how long it is, where its play begins, and which kinds of its
# registers are known to differ from stock PCSX2's ("# held to stock: registers (fpu, general): <the cause>").
function Read-Presses([string]$Key) {
    $file = Join-Path $padsDir "$Key\play.pad"
    if (-not (Test-Path -LiteralPath $file)) { return $null }
    $said = [pscustomobject]@{ File = $file; Frames = 0; From = 0; Registers = @() }
    foreach ($line in (Get-Content -LiteralPath $file)) {
        if ($line -match '^#\s*session:\s*(\d+) frames, in play from frame (\d+)') { $said.Frames = [int]$Matches[1]; $said.From = [int]$Matches[2] }
        if ($line -match '^#\s*held to stock:\s*registers\s*\(([^)]*)\)') { $said.Registers = @($said.Registers) + @($Matches[1] -split '[,\s]+' | Where-Object { $_ } | ForEach-Object { $_.ToLower() }) }
    }
    if ($said.Frames -le 0) { return $null }
    return $said
}
# The wizard, with nothing but Windows on PATH, as a computer with nothing else installed has it.
function Invoke-Wizard([string]$In, [string[]]$Arguments) {
    Wait-NoGame
    $path = $env:Path
    $env:Path = "$env:SystemRoot\System32;$env:SystemRoot;$env:SystemRoot\System32\WindowsPowerShell\v1.0"
    try { return Invoke-Quiet -Program (Join-Path $In 'runtime\ps2n-wizard.exe') -Arguments $Arguments -Minutes $WizardMinutes -Show 0 }
    finally { $env:Path = $path }
}
# The wizard's own settings for these runs: the BIOS, and no look for a newer PS2Native.
$wizardSettings = Join-Path $outDir 'wizard-settings.ini'
if (-not (Test-Path -LiteralPath $wizardSettings)) {
    [IO.File]::WriteAllText($wizardSettings, "[General]`r`nbios=$($Bios.Replace('\', '\\'))`r`nlook-for-newer=false`r`n")
}

# (A row at a time: piped on, the list goes as one thing.)
$rows = @()
foreach ($row in (Read-List $listFile)) { if ($row.Count -ge 2 -and ($wanted.Count -eq 0 -or $wanted -contains $row[0])) { $rows += , $row } }
if ($rows.Count -eq 0) { throw "No game of $listFile to play$(if ($wanted) { ' among ' + ($wanted -join ', ') })." }
# The lines results.txt has before this run: a part is judged by what it says this time.
$resultsFrom = @(Get-Content -LiteralPath $results -ErrorAction SilentlyContinue).Count
if (-not $One) {
    Stamp "play-games ($Parts; $($rows.Count) games) at $(git rev-parse --short HEAD), files differing: $(@(git status --porcelain).Count); the folder's runtime SHA-256 $((Get-FileHash (Join-Path $kitDir 'runtime\ps2n-host.exe')).Hash.Substring(0, 12)), wizard $((Get-FileHash (Join-Path $kitDir 'runtime\ps2n-wizard.exe')).Hash.Substring(0, 12)), version $("$(Get-Content -LiteralPath (Join-Path $kitDir 'version.txt') -TotalCount 1 -ErrorAction SilentlyContinue)".Trim())"
}

# ---- make: one game after the other ---------------------------------------------------------------------------------
if (-not $One -and $what -contains 'make') {
    foreach ($row in $rows) {
        $key = $row[0]; $image = $row[1]
        if (-not (Test-Path -LiteralPath $image -PathType Leaf)) { Stamp "${key}: its disc image is not there: $image"; Note $key 'make' 'FAILED' 'the disc image is not there'; continue }
        Wait-Disc $key $image
        $made = Get-Made $image (Join-Path $kitDir 'games')
        if ($made) {
            $whole = (Test-Path -LiteralPath (Join-Path $made 'ps2n-host.exe')) -and @(Get-ChildItem -LiteralPath $made -Filter 'ps2n-*.dll' -File).Count -gt 0
            $other = if ($whole) { @(Get-OtherPrograms $made) } else { @() }
            Stamp "${key}: made already: $(Split-Path $made -Leaf)$(if (-not $whole) { ', BUT NOT WHOLE (no runtime or no modules in it): delete it to have it made again' })$(if ($other) { ", BUT BY OTHER PROGRAMS THAN -Kit's ($($other -join ', ')): delete it to have it made again" })"
            Note $key 'make' $(if ($whole -and -not $other) { 'PASSED' } else { 'FAILED' }) "made already: '$(Split-Path $made -Leaf)'$(if (-not $whole) { ', a folder without its runtime or its modules' })$(if ($other) { ", with other programs than -Kit's ($($other -join ', '))" })"
            continue
        }
        $started = Get-Date
        $run = Invoke-Wizard $kitDir @('--image', $image, '--bios', $Bios, '--auto', '--shots', (Join-Path $outDir "shots\$key"), '--settings', $wizardSettings)
        $seconds = ((Get-Date) - $started).TotalSeconds
        [IO.File]::WriteAllLines((Join-Path $logs "$key-make.log"), [string[]]$run.Lines)
        $made = Get-Made $image (Join-Path $kitDir 'games')
        # (What the wizard itself may have left running, the opening it plays: from its own runtime or from the folder it
        # made. Not a game someone started from another folder of -Kit.)
        $left = Stop-StrayHost (@((Join-Path $kitDir 'runtime')) + @(if ($made) { [WildcardPattern]::Escape($made) }))
        Stamp ("{0}: the wizard: exit {1} in {2:N0} s; {3}{4}" -f $key, $run.ExitCode, $seconds, $(if ($made) { "made '$(Split-Path $made -Leaf)'" } else { 'NO FOLDER' }), $(if ($left) { "; $left runtime(s) of its opening left behind, stopped" } else { '' }))
        if (-not $made -or $run.ExitCode -ne 0) { $run.Lines | Select-Object -Last 20 | ForEach-Object { Write-Host "  | $(Short $_ 260)" } }
        Note $key 'make' $(if ($made -and $run.ExitCode -eq 0) { 'PASSED' } else { 'FAILED' }) ("exit {0}; {1:N0} s; {2}" -f $run.ExitCode, $seconds, $(if ($made) { "made '$(Split-Path $made -Leaf)'" } else { 'no folder' }))
    }
}
# The folders made without the opening, for the gate: likewise one after the other.
if (-not $One -and $what -contains 'gate') {
    # Its programs are -Kit's: one made from another folder's (an -Out used again with a newer -Kit) is made again, its
    # games with it.
    if (Test-Path -LiteralPath $bareKit) {
        $differs = @()
        # (Its programs, the recompiler among them, and PS2Native's own sources a game's code is compiled with.)
        $files = @('runtime\ps2n-host.exe', 'runtime\ps2n-wizard.exe', 'runtime\ps2n-remake.exe', 'version.txt', 'toolchain\bin\ps2n-recomp.exe') +
            @(Get-ChildItem -LiteralPath (Join-Path $kitDir 'toolchain\include'), (Join-Path $kitDir 'toolchain\src') -Recurse -File -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName.Substring($kitDir.Length + 1) })
        foreach ($file in $files) {
            $ours = Join-Path $kitDir $file; $theirs = Join-Path $bareKit $file
            if (-not (Test-Path -LiteralPath $ours)) { continue }
            if (-not (Test-Path -LiteralPath $theirs)) { $differs += $file; continue }
            # (A file that cannot be read just now is not one that differs.)
            $mine = "$((Get-FileHash -LiteralPath $ours -ErrorAction SilentlyContinue).Hash)"; $held = "$((Get-FileHash -LiteralPath $theirs -ErrorAction SilentlyContinue).Hash)"
            if ($mine -and $held -and $mine -ne $held) { $differs += $file }
        }
        if ($differs) {
            $busy = @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $path = $null; try { $path = $_.Path } catch { }; $path -and $path.StartsWith($bareKit, [StringComparison]::OrdinalIgnoreCase) })
            if ($busy) { throw "$bareKit has other programs than -Kit ($($differs -join ', ')) and a program of it is running: it is not made again under it. Let that end, or give another -Out." }
            Stamp "the folder the games are made in without the opening has other programs than -Kit ($(@($differs | Select-Object -First 6) -join ', ')$(if ($differs.Count -gt 6) { ' and others' })): made again, its games too"
            cmd /c rmdir /s /q "$bareKit" | Out-Null
        }
    }
    if (-not (Test-Path -LiteralPath (Join-Path $bareKit 'runtime\ps2n-wizard.exe'))) {
        $null = robocopy $kitDir $bareKit /E /XD (Join-Path $kitDir 'games') (Join-Path $kitDir 'update') /NFL /NDL /NJH /NJS /NP /R:1 /W:1
        New-Item -ItemType Directory -Force (Join-Path $bareKit 'games') | Out-Null
    }
    foreach ($row in $rows) {
        $key = $row[0]; $image = $row[1]
        if (-not (Test-Path -LiteralPath $image -PathType Leaf) -or (Get-Made $image (Join-Path $bareKit 'games'))) { continue }
        Wait-Disc $key $image
        $started = Get-Date
        $run = Invoke-Wizard $bareKit @('--image', $image, '--bios', $Bios, '--auto', '--no-opening', '--shots', (Join-Path $outDir "shots\$key\bare"), '--settings', $wizardSettings)
        $null = Stop-StrayHost @($bareKit)
        Stamp ("{0}: the wizard, without the opening: exit {1} in {2:N0} s; {3}" -f $key, $run.ExitCode, ((Get-Date) - $started).TotalSeconds, $(if (Get-Made $image (Join-Path $bareKit 'games')) { 'made' } else { 'NO FOLDER' }))
    }
}

# ---- the parts of one game that several games may have at the same time ---------------------------------------------
function Invoke-First([string]$Key, [string]$Image, $Presses) {
    $made = Get-Made $Image (Join-Path $kitDir 'games')
    if (-not $made) { Stamp "${Key}: no folder: no first session"; Note $Key 'first' 'FAILED' 'no folder'; return }
    if (-not (Test-Programs $Key 'first' $made)) { return }
    $play = Join-Path $outDir "play\$Key"
    if (Test-Path -LiteralPath $play) { cmd /c rmdir /s /q "$play" | Out-Null }
    $null = Copy-GameFolder $made $play
    # Keys only, player 2 on nothing: a controller connected to this computer is given to no player, and nothing can make
    # it vibrate (docs\development.md, "Playing a game, and running a session again").
    $controls = Join-Path $play 'data\PCSX2\inputprofiles\controls.ini'
    New-Item -ItemType Directory -Force (Split-Path $controls) | Out-Null
    [IO.File]::WriteAllText($controls, "[Pad1]`r`nType = DualShock2`r`nStart = Keyboard/Return`r`n`r`n[Pad2]`r`nType = None`r`n")
    $shots = Join-Path $outDir "shots\$Key"
    New-Item -ItemType Directory -Force $shots | Out-Null
    Wait-NoGame
    $started = Get-Date
    $seconds = [int]($Presses.Frames / 50 * 1.6 + 600)
    # (No -frame-every: writing a picture as a PNG holds the CPU thread for seconds, which the pace record takes for the
    # game's and the notice for new code's. The last frame alone is written; the pictures along the way are the runs'
    # again.)
    $run = Invoke-Quiet -Program (Join-Path $play 'ps2n-host.exe') -Arguments @('-settings', (Join-Path $play 'settings.txt'), '-frames', "$($Presses.Frames)", '-seconds', "$seconds", '-mute',
        '-window-size', '1280x720', '-clock', $Clock, '-pad', $Presses.File, '-frame', (Join-Path $shots 'first.png'), '-mark', '1', '-mark', "$($Presses.From)", '-mark', "$($Presses.Frames)") `
        -In $play -Minutes ([int]($seconds / 60) + 5) -Show 0
    $wall = ((Get-Date) - $started).TotalSeconds
    $left = Stop-StrayHost @($play)
    [IO.File]::WriteAllLines((Join-Path $logs "$Key-first.log"), [string[]]$run.Lines)
    $stopped = [bool]($run.Lines | Where-Object { $_ -match 'stopped at frame limit' })
    Stamp ("{0}: the first session: ps2n-host exit {1} in {2:N0} s; stopped at the frame limit: {3}{4}" -f $Key, $run.ExitCode, $wall, $stopped, $(if ($left) { "; $left runtime(s) left behind, stopped" } else { '' }))
    $run.Lines | Where-Object { $_ -match "^ps2n-host: (frame \d+: behind|in the window, |the pace, every|stopped|compiled beside the game|and all of the EE's code met|new code is compiled beside|nothing is compiled beside|images of the EE's code put in use|code met for the first time|wall-clock time|processor time|EE cycles \d+:)" -or $_ -match 'not compiled beside|cannot|could not|error|refus|assert|unsupported|does not carry out|not carried out' } |
        Select-Object -First 40 | ForEach-Object { $l = $_ -replace '^ps2n-host: ', ''; Write-Host "  | $(Short $l 420)" }
    $session = @(Get-ChildItem -LiteralPath (Join-Path $play 'sessions') -Directory -ErrorAction SilentlyContinue | Sort-Object Name | Select-Object -Last 1).FullName
    $end = if ($session -and (Test-Path -LiteralPath (Join-Path $session 'input.txt'))) { Get-SessionEnd $session } else { 0 }
    $beside = if ($run.Lines -match 'new code is compiled beside the game, on the processors') { 'on' } elseif ($run.Lines -match 'nothing is compiled beside the game') { 'no processors to spare' } else { 'NOT SAID' }
    $put = @($run.Lines | Where-Object { $_ -match 'a module compiled beside the game[^,]*(, of all it met,)? put in use' }).Count
    $failed = 0
    foreach ($line in @($run.Lines | Where-Object { $_ -match 'compiled beside the game' -and $_ -match 'failed (\d+) times' })) { if ($line -match 'failed (\d+) times') { $failed += [int]$Matches[1] } }
    # The pace it kept, every 300 frames (pace.txt: frame, seconds, frames a second, ..., and the parts of the EE's
    # cycles, the IOP's blocks and the vector units' blocks an interpreter carried out, in percent), over the whole
    # session and from where its play begins; and the longest it went on interpreting, in play.
    $rates = @(); $inPlay = @(); $stays = 0; $longest = 0; $most = @(0.0, 0.0, 0.0)
    foreach ($line in @(Get-Content -LiteralPath (Join-Path "$session" 'pace.txt') -ErrorAction SilentlyContinue)) {
        if ($line -match '^#') { continue }
        $x = $line -split ' '
        if ($x.Count -lt 9) { continue }
        $rate = [double]::Parse($x[2], $inv)
        $rates += $rate
        if ([int]$x[0] -le $Presses.From + 300) { continue }
        $inPlay += $rate
        $ee = [double]::Parse($x[6], $inv); $iop = [double]::Parse($x[7], $inv); $vu = [double]::Parse($x[8], $inv)
        $most = @([Math]::Max($most[0], $ee), [Math]::Max($most[1], $iop), [Math]::Max($most[2], $vu))
        if ($ee -gt 1.0 -or $iop -gt 5.0 -or $vu -gt 5.0) { $stays++; $longest = [Math]::Max($longest, $stays) } else { $stays = 0 }
    }
    $paceSaid = 'no pace record'
    if ($rates.Count -gt 0) {
        $sorted = @($rates | Sort-Object)
        # The console's rate as the runtime says it; where it does not, by the pace kept (which is the wrong way round
        # for a session that was behind most of the time).
        $hz = if ($sorted[[int][Math]::Floor($sorted.Count / 2)] -gt 55) { 59.94 } else { 50.0 }
        $shows = "$($run.Lines | Where-Object { $_ -match 'in the window, \d+ frames in [\d.]+ s: [\d.]+ a second, where the console shows ([\d.]+)' } | Select-Object -Last 1)"
        if ($shows -match 'where the console shows ([\d.]+)') { $hz = [double]::Parse($Matches[1], $inv) }
        $paceSaid = ('{0} stretches at {1:F2} Hz, {2} under 98% of it, the slowest {3:F2}; in play (from frame {4}) {5} of {6}; interpreted in play at most: EE {7:F2}%, IOP {8:F2}%, VU {9:F2}%, for {10} stretches in a row at the longest' -f
            $rates.Count, $hz, @($rates | Where-Object { $_ -lt 0.98 * $hz }).Count, $sorted[0], $Presses.From, @($inPlay | Where-Object { $_ -lt 0.98 * $hz }).Count, $inPlay.Count, $most[0], $most[1], $most[2], $longest)
    }
    Stamp "  compiling beside the game: $beside; modules put in use $put, compiles that failed $failed; its session: $(if ($session) { (Split-Path $session -Leaf) + ", $end frames" } else { 'NONE' })"
    Stamp "  the pace: $paceSaid"
    $wrong = @()
    if (-not $stopped) { $wrong += 'it did not run to its last frame' }
    if ($end -ne $Presses.Frames) { $wrong += "its session has $end frames written down, not $($Presses.Frames)" }
    if ($failed -gt 0) { $wrong += "$failed compiles beside it failed" }
    if ($beside -eq 'NOT SAID') { $wrong += 'the runtime did not say whether it compiles beside the game' }
    if ($inPlay.Count -eq 0) { $wrong += 'it left no record of the pace it kept in play' }
    if ($beside -eq 'on' -and $longest -gt $StaysInterpreted) { $wrong += "code it met stayed interpreted for $longest stretches of 300 frames in a row (more than $StaysInterpreted)" }
    Note $Key 'first' $(if ($wrong) { 'FAILED' } else { 'PASSED' }) ("{0}{1}; compiling beside: {2}, put in use {3}" -f $(if ($wrong) { ($wrong -join '; ') + '. ' } else { '' }), $paceSaid, $beside, $put)
    if (-not $stopped) { $run.Lines | Select-Object -Last 14 | ForEach-Object { Write-Host "  : $(Short $_ 300)" } }
}

# The session a game's first part wrote down, and how many frames it has.
function Get-PlaySession([string]$Key) {
    $play = Join-Path $outDir "play\$Key"
    @(Get-ChildItem -LiteralPath (Join-Path $play 'sessions') -Directory -ErrorAction SilentlyContinue | Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'input.txt') } | Sort-Object Name | Select-Object -Last 1).FullName
}

function Invoke-Gate([string]$Key, [string]$Image) {
    $play = Join-Path $outDir "play\$Key"
    $session = Get-PlaySession $Key
    $end = if ($session) { Get-SessionEnd $session } else { 0 }
    if ($end -le 0) { Stamp "${Key}: no session that ended: no gate"; Note $Key 'gate' 'FAILED' 'no session'; return }
    $bare = Get-Made $Image (Join-Path $bareKit 'games')
    if (-not $bare) { Stamp "${Key}: no folder made without the opening: no gate"; Note $Key 'gate' 'FAILED' 'no folder made without the opening'; return }
    if (-not (Test-Programs $Key 'gate' $play) -or -not (Test-Programs $Key 'gate' $bare)) { return }
    $said = @{}; $told = @{}; $wrong = @()
    # ref: the player's folder as the wizard made it, its opening compiled, nothing compiled meanwhile: what the run is.
    # on:  a copy of the folder made without the opening, what it meets compiled beside it, held to the console's pace so
    #      that the compiles have the time they have in play.
    # Held to each other by the fingerprint of the run at every event test (the EE's registers and the IOP's, as the
    # runtime keeps it for game.ps1 -Trace NUL), a picture and the sound hardware's state at most 58 times over the
    # session (game.ps1 leaves the pictures' lines out where there are more than 60), the EE's cycles at the end, and
    # what the replay says of the session's own fingerprints of the registers. A session played with VU1 on PCSX2's VU
    # thread need not be the run with VU1 on the CPU thread: both runs then part from it at the same frame.
    # PCSX2's software renderer on one thread: on those it has by default it does not give every game's picture the
    # same twice (docs\development.md, "A game compiled into the host").
    $every = 300 * [int][Math]::Ceiling($end / 300.0 / 58)
    $pictures = [int][Math]::Floor(($end - 1) / $every)
    $pictureLine = '^ps2n-host: frame \d+: (\d+x\d+, fingerprint |nothing on display)'
    foreach ($how in 'ref', 'on') {
        $label = "$Key-gate-$how"
        $proto = if ($how -eq 'ref') { $play } else { Join-Path $outDir "proto\$Key" }
        if ($how -eq 'on') {
            $copied = Copy-GameFolder $bare $proto -Mirror
            if ($copied -ge 8) { Stamp "${label}: proto\$Key could not be made (robocopy $copied)"; continue }
        }
        $arguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $PSScriptRoot 'game.ps1'), '-Image', $Image, '-Bios', $Bios,
            '-Config', 'ps2n-static', '-Renderer', 'sw', '-Upscale', '1', '-Name', "play-games\$label", '-Seconds', '14400',
            '-Runtime', (Join-Path $proto 'ps2n-host.exe'), '-Replay', $session, '-Frames', "$end", '-CompileBeside', $(if ($how -eq 'on') { 'on' } else { 'off' }), '-Marks', "1,$end",
            '-FrameEvery', "$every", '-Trace', 'NUL', '-Pcsx2Setting', 'EmuCore/GS/extrathreads=0')
        if ($how -eq 'on') { $arguments += @('-ConsolePaceFrom', '1') }
        Wait-NoGame
        $started = Get-Date
        $output = @(& powershell @arguments 2>&1 | ForEach-Object { "$_" })
        $wall = ((Get-Date) - $started).TotalSeconds
        [IO.File]::WriteAllLines((Join-Path $logs "$label.log"), [string[]]$output)
        $null = Stop-StrayHost @($proto)
        $verdict = "$($output | Where-Object { $_ -match 'fingerprint' -and $_ -match '(session|every|differ)' } | Select-Object -Last 1)" -replace '^ps2n-host: ', '' -replace 'the replay of .*input\.txt: \d+ states of the controller given back; ', ''
        $stopped = [bool]($output | Where-Object { $_ -match 'stopped at frame limit' })
        $ee = "$($output | Where-Object { $_ -match 'ps2n-host: EE cycles' } | Select-Object -Last 1)" -replace '^ps2n-host: ', ''
        Stamp ("{0}: {1:N0} s; stopped at the frame limit: {2}; {3}" -f $label, $wall, $stopped, (Short $verdict 260))
        $taken = @($output | Where-Object { $_ -match 'to be compiled beside the game' }).Count
        $put = @($output | Where-Object { $_ -match 'a module compiled beside the game[^,]*(, of all it met,)? put in use' }).Count
        Stamp "  taken $taken times, modules put in use $put"
        $told[$how] = "taken $taken, put in use $put"
        $said[$how] = @(@($output | Where-Object { $_ -match 'fingerprint' -and $_ -notmatch 'fingerprints compared|session' } | ForEach-Object { "$_".Trim() }) + @("$ee".Trim() -replace 'interpreter.*$', '') + @("session: $verdict"))
        $said[$how] | Set-Content -LiteralPath (Join-Path $logs "$label-fingerprints.txt") -Encoding utf8
        $failed = 0
        foreach ($line in @($output | Where-Object { $_ -match 'compiled beside the game' -and $_ -match 'failed (\d+) times' })) { if ($line -match 'failed (\d+) times') { $failed += [int]$Matches[1] } }
        $seen = @($output | Where-Object { $_ -match $pictureLine }).Count
        $name = if ($how -eq 'on') { 'with the compile beside the game' } else { 'without it' }
        if (-not $stopped) { $wrong += "the run $name did not run to its last frame"; $output | Select-Object -Last 12 | ForEach-Object { Write-Host "  : $(Short $_ 300)" } }
        if (-not ($output | Where-Object { $_ -match 'event tests, fingerprint of the run [0-9A-F]{16}' })) { $wrong += "the run $name gave no fingerprint of the run" }
        if ($seen -lt $pictures) { $wrong += "the run $name told of $seen pictures, not of $pictures" }
        if ($how -eq 'on' -and $put -eq 0) { $wrong += 'nothing compiled beside the game was put in use in the run with it' }
        if ($failed -gt 0) { $wrong += "$failed compiles beside the game failed" }
        if (Test-Path -LiteralPath (Join-Path $runs $label)) { cmd /c rmdir /s /q "$(Join-Path $runs $label)" | Out-Null }
    }
    $same = $said['ref'] -and $said['on'] -and $said['ref'].Count -gt 2 -and $said['ref'].Count -eq $said['on'].Count -and -not @(Compare-Object $said['ref'] $said['on'] -SyncWindow 0)
    # (How far the registers were held to the session's own fingerprints too: each side's last line.)
    $held = Short ("$(@($said['on'])[-1])" -replace '^session: ', '' -replace 'the run is the ', '') 150
    if ($same -and -not $wrong) {
        Stamp "gate, ${Key}: without and with THE SAME in all $($said['ref'].Count) lines"
        Note $Key 'gate' 'PASSED' "the same in $($said['ref'].Count) lines, the fingerprint of the run at every event test and $pictures pictures among them; with: $($told['on']); $held"
    } else {
        $first = if ($said['ref'] -and $said['on']) { @(Compare-Object @($said['ref']) @($said['on']) -SyncWindow 0 | Select-Object -First 2 | ForEach-Object { "$($_.SideIndicator) $(Short "$($_.InputObject)" 150)" }) -join ' // ' } else { '' }
        if (-not $same) { $wrong = @("without and with differ, or a record is missing ($(@($said['ref']).Count) and $(@($said['on']).Count) lines)") + $wrong }
        Stamp "gate, ${Key}: FAILED: $($wrong -join '; '): $first"
        Note $Key 'gate' 'FAILED' "$($wrong -join '; '); with: $($told['on']); $first"
    }
    $proto = Join-Path $outDir "proto\$Key"
    if (Test-Path -LiteralPath $proto) { cmd /c rmdir /s /q "$proto" | Out-Null }
}

function Invoke-After([string]$Key) {
    $play = Join-Path $outDir "play\$Key"
    if (-not (Test-Path -LiteralPath (Join-Path $play 'ps2n-remake.exe'))) { Note $Key 'after' 'FAILED' 'no folder played from'; return }
    if (-not (Test-Programs $Key 'after' $play)) { return }
    # The folder's own compile as its launcher starts it when a session has ended: what the session met, and, once for
    # a game after a session of three minutes or more, the game compiled for how it is played (the lists' sessions are
    # all that long). It ends with 0 where it could not read how the folder is made, too: what it wrote in its log says
    # whether it compiled, and the folder's counts, whether it was compiled with them.
    Wait-NoGame
    $remakeLog = Join-Path $play 'work\remake.log'
    $before = @(Get-Content -LiteralPath $remakeLog -ErrorAction SilentlyContinue).Count
    $done = Invoke-Remake $play 180 -AfterSession
    $wrote = @(Get-Content -LiteralPath $remakeLog -ErrorAction SilentlyContinue)
    # (The log is begun again past a megabyte.)
    if ($wrote.Count -ge $before) { $wrote = @($wrote | Select-Object -Skip $before) }
    $ready = [bool]($wrote | Where-Object { $_ -match "ready for the game's next start" })
    $nothing = [bool]($wrote | Where-Object { $_ -match 'nothing new: ' })
    $refused = "$($wrote | Where-Object { $_ -match 'not compiled' } | Select-Object -First 1)" -replace '^\S+ \S+\s+', ''
    # Its counts: there from this run or from an earlier one (a folder that has them is not counted again).
    $counts = Join-Path $play 'captures\profile.profdata'
    $hasCounts = Test-Path -LiteralPath $counts
    $countedNow = [bool]($wrote | Where-Object { $_ -match 'compiled for how the game is played' })
    $whyNot = Join-Path $play 'work\count\failed.txt'
    Stamp ("{0}: the compile after the first session (ps2n-remake, as its launcher starts it then): exit {1} in {2:N0} s; {3}; {4}" -f $Key, $done.ExitCode, $done.Seconds,
        $(if ($done.Modules) { "the modules of $($done.Modules) put in place" } else { 'no new modules' }),
        $(if ($hasCounts) { "its counts of play $(if ($countedNow) { 'made' } else { 'there already' }) ($((Get-Item -LiteralPath $counts).Length) bytes)" } else { 'NO COUNTS OF PLAY' }))
    $wrong = @()
    if ($done.ExitCode -ne 0) { $wrong += "ps2n-remake ended with $($done.ExitCode)" }
    if ($refused) { $wrong += "its log says: $(Short $refused 160)" }
    if (-not $ready -and -not $nothing) { $wrong += 'its log says neither that modules are ready for the next start nor that nothing is new' }
    if (-not $hasCounts) {
        $why = if (Test-Path -LiteralPath $whyNot) { ": $(Short "$(Get-Content -LiteralPath $whyNot -TotalCount 1)" 160)" } else { '' }
        $wrong += "the game was not compiled for how it is played$why"
    }
    Note $Key 'after' $(if ($wrong) { 'FAILED' } else { 'PASSED' }) ("{0}exit {1}; {2:N0} s; {3}; {4}" -f $(if ($wrong) { ($wrong -join '; ') + '. ' } else { '' }), $done.ExitCode, $done.Seconds,
        $(if ($ready) { 'new modules' } else { 'nothing new' }), $(if ($hasCounts) { "compiled for how it is played$(if (-not $countedNow) { ', its counts there already' })" } else { 'not compiled for how it is played' }))
}

# The stock run's record of its sync points is tens of gigabytes while the part runs (on 2026-12-31 four of them at
# once filled the disk). So: a turn for each, among all the processes of this script; room on the disk of the runs
# before one begins; and one stopped where that disk runs short all the same (Invoke-StockRun).
# A turn is one of -StockAtOnce named mutexes, not a count of a semaphore: where a process that has a turn is
# stopped, the system gives the mutex back, and the others do not wait for one that never comes.
function Enter-StockTurn {
    while ($true) {
        foreach ($slot in 1..([Math]::Max(1, $StockAtOnce))) {
            $mutex = New-Object Threading.Mutex($false, "ps2n-play-games-stock-$slot")
            $mine = $false
            try { $mine = $mutex.WaitOne(0) } catch [Threading.AbandonedMutexException] { $mine = $true }
            if ($mine) { return $mutex }
            $mutex.Dispose()
        }
        Start-Sleep -Seconds 5
    }
}
function Invoke-Stock([string]$Key, [string]$Image, $Presses) {
    $turn = Enter-StockTurn
    try {
        $disk = New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($runs))
        $waited = 0
        while ($disk.AvailableFreeSpace / 1GB -lt $StockRoom -and $waited -lt 3600) {
            if ($waited -eq 0) { Stamp "$Key-stock: $([int]($disk.AvailableFreeSpace / 1GB)) GB free on $($disk.Name), waiting for $StockRoom" }
            Start-Sleep -Seconds 30; $waited += 30
        }
        if ($disk.AvailableFreeSpace / 1GB -lt $StockRoom) {
            Stamp "$Key-stock: not run: $([int]($disk.AvailableFreeSpace / 1GB)) GB free on $($disk.Name)"
            Note $Key 'stock' 'FAILED' "not run: $([int]($disk.AvailableFreeSpace / 1GB)) GB free on the disk of the runs, where the record of its sync points needs room (-StockRoom $StockRoom)"
            return
        }
        Invoke-StockRun $Key $Image $Presses $disk
    }
    finally { $turn.ReleaseMutex(); $turn.Dispose() }
}
function Invoke-StockRun([string]$Key, [string]$Image, $Presses, $Disk) {
    $play = Join-Path $outDir "play\$Key"
    $session = Get-PlaySession $Key
    $end = if ($session) { Get-SessionEnd $session } else { 0 }
    if ($end -le 0) { Stamp "${Key}: no session that ended: not held to stock PCSX2"; Note $Key 'stock' 'FAILED' 'no session'; return }
    if (-not (Test-Programs $Key 'stock' $play)) { return }
    # Stock PCSX2's recompilers, then the compiled game from the player's folder: held to each other at every sync point,
    # in the pictures (PCSX2's software renderer, on one thread so that a picture repeats) and in the sound hardware's
    # state every 600 frames.
    $label = "$Key-stock"
    $log = Join-Path $logs "$label.log"
    $arguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$(Join-Path $PSScriptRoot 'game.ps1')`"", '-Image', "`"$Image`"", '-Bios', "`"$Bios`"",
        '-Config', 'same-as-stock', '-Renderer', 'sw', '-Upscale', '1', '-Name', "play-games\$label", '-Seconds', '28800',
        '-Runtime', "`"$(Join-Path $play 'ps2n-host.exe')`"", '-Replay', "`"$session`"", '-Frames', "$end", '-FrameEvery', '600', '-Pcsx2Setting', 'EmuCore/GS/extrathreads=0')
    Wait-NoGame
    $started = Get-Date
    $process = Start-Process powershell -WindowStyle Hidden -PassThru -RedirectStandardOutput $log -RedirectStandardError "$log.err" -ArgumentList $arguments
    $null = $process.Handle
    # (Looked at every five seconds: a record grows by a gigabyte in less.)
    $short = ''
    while (-not $process.WaitForExit(5000)) {
        $free = $Disk.AvailableFreeSpace / 1GB
        if ($free -lt $RoomFloor -and -not $short) {
            $short = "stopped: the disk of the runs had $([int]$free) GB left (-RoomFloor $RoomFloor), the record of its sync points among what took it"
            & taskkill.exe /PID $process.Id /T /F 2>&1 | Out-Null
        }
    }
    $wall = ((Get-Date) - $started).TotalSeconds
    # (What game.ps1 could not do it says on its error stream.)
    $errors = @(Get-Content -LiteralPath "$log.err" -ErrorAction SilentlyContinue | Where-Object { "$_".Trim() })
    if ($errors) { Add-Content -LiteralPath $log -Value $errors }
    Remove-Item -LiteralPath "$log.err" -ErrorAction SilentlyContinue
    $output = @(Get-Content -LiteralPath $log -ErrorAction SilentlyContinue | ForEach-Object { "$_" })
    $null = Stop-StrayHost @($play)
    if ($short) {
        if (Test-Path -LiteralPath (Join-Path $runs $label)) { cmd /c rmdir /s /q "$(Join-Path $runs $label)" | Out-Null }
        Stamp "${label}: $short"
        Note $Key 'stock' 'FAILED' $short
        return
    }
    $sync = if ($output -match 'are the same, sync point by sync point') { 'the same at every sync point, registers too' }
    elseif ($output -match 'at the same place at the same time at every sync point') { 'the same place and time at every sync point' }
    elseif ($output -match 'The stock run ended with') { 'THE STOCK RUN DID NOT END AS EXPECTED' }
    elseif ($output -match 'The compiled run ended with') { 'THE COMPILED RUN DID NOT END AS EXPECTED' }
    elseif ($output -match 'is not the stock run') { 'NOT THE STOCK RUN' }
    else { 'NO VERDICT' }
    # Which kinds of registers differed, and at how many sync points (the compiled run's report: "sync: the FPU's
    # registers differ at 14 sync points, first at ..."). A game's presses name the kinds known to, with the cause: a
    # kind they do not name fails the part, so that a game listed for one difference does not pass with another.
    $kinds = [ordered]@{ 'the general registers' = 'general'; "the FPU's registers" = 'fpu'; "COP0's registers" = 'cop0'; "VU0's registers" = 'vu0'; "VU1's registers" = 'vu1'; "the IOP's registers" = 'iop' }
    $differing = [ordered]@{}
    foreach ($line in $output) {
        if ("$line" -match '^ps2n-host: sync: (.+?) differ at (\d+) sync points') { $differing[$(if ($kinds.Contains($Matches[1])) { $kinds[$Matches[1]] } else { $Matches[1] })] = $Matches[2] }
    }
    $unnamed = @($differing.Keys | Where-Object { @($Presses.Registers) -notcontains $_ })
    $registersKnown = $false
    if ($sync -eq 'the same place and time at every sync point') {
        $registersKnown = $differing.Count -gt 0 -and $unnamed.Count -eq 0
        $sync += if ($differing.Count -eq 0) { '; REGISTERS DIFFER AND THE REPORT DOES NOT SAY WHICH' }
        else { "; registers differ, at so many sync points: $(@($differing.Keys | ForEach-Object { "$_ $($differing[$_])" }) -join ', ')" + $(if ($unnamed) { "; ITS PRESSES DO NOT SAY SO OF: $($unnamed -join ', ')" } else { ', each kind named in its presses with the cause' }) }
    }
    $pictures = if ("$output" -match 'show the same picture at each of the (\d+) frames') { "the same picture at $($Matches[1]) frames" } elseif ($output -match 'does not show the pictures') { 'PICTURES DIFFER' } else { 'pictures not compared' }
    $sound = if ("$output" -match 'sound hardware in the same state at each of the (\d+) moments') { "the same sound state at $($Matches[1]) moments" } elseif ($output -match 'does not leave the sound hardware') { 'SOUND DIFFERS' } else { 'sound not compared' }
    Stamp ("{0}: {1:N0} s; {2}; {3}; {4}" -f $label, $wall, $sync, $pictures, $sound)
    $output | Where-Object { $_ -match "^ps2n-host: (sync:|stopped|the replay of|the run is)|^The compiled run|^The stock run|First difference|^  (stock|compiled|recorded|this run):|CMake Error|could not|cannot|refus|assert|unsupported|does not carry out" } | Select-Object -First 30 |
        ForEach-Object { $l = $_ -replace '^ps2n-host: ', ''; Write-Host "  | $(Short $l 460)" }
    # What the compiled run still interpreted. The folder's own compile of what the session met has gone before (the
    # part `after`), so that is next to nothing: a compile that took nothing in would otherwise pass unseen.
    $shares = @{ ee = -1.0; iop = -1.0; vu = -1.0 }
    $eeLine = "$($output | Where-Object { $_ -match 'EE cycles \d+: interpreter \d+ \([\d.]+%\)' } | Select-Object -Last 1)"
    if ($eeLine -match 'EE cycles \d+: interpreter \d+ \(([\d.]+)%\)') { $shares.ee = [double]::Parse($Matches[1], $inv) }
    $ran = @{ iop = 0.0; vu = 0.0 }; $slow = @{ iop = 0.0; vu = 0.0 }
    foreach ($line in @($output | Where-Object { $_ -match "(the IOP's blocks|VU[01]'s blocks of micro code): " })) {
        if ($line -match "(the IOP's blocks|VU[01]'s blocks of micro code): .*?which ran (\d+) times; \d+ interpreted, which ran (\d+) times") {
            $kind = $Matches[1]; $compiled = [double]$Matches[2]; $carried = [double]$Matches[3]
            $which = if ($kind -like '*IOP*') { 'iop' } else { 'vu' }
            $ran[$which] += $compiled + $carried; $slow[$which] += $carried
            $shares[$which] = if ($ran[$which] -gt 0) { 100.0 * $slow[$which] / $ran[$which] } else { 0.0 }
        }
    }
    $interpreted = ("interpreted after the folder's compile: {0} of the EE's cycles, {1} of the IOP's blocks, {2} of the vector units'" -f
        $(if ($shares.ee -ge 0) { $shares.ee.ToString('F2', $inv) + '%' } else { 'NOT SAID' }), $(if ($shares.iop -ge 0) { $shares.iop.ToString('F2', $inv) + '%' } else { 'NOT SAID' }),
        $(if ($shares.vu -ge 0) { $shares.vu.ToString('F2', $inv) + '%' } else { 'NOT SAID' }))
    $little = $shares.ee -ge 0 -and $shares.ee -le 1.0 -and $shares.iop -ge 0 -and $shares.iop -le 5.0 -and $shares.vu -ge 0 -and $shares.vu -le 5.0
    Stamp "  $interpreted"
    $same = $sync -match '^the same at every sync point' -or $registersKnown
    $passed = $same -and $pictures -match '^the same picture' -and $sound -match '^the same sound' -and $little
    Note $Key 'stock' $(if ($passed) { 'PASSED' } else { 'FAILED' }) "$sync; $pictures; $sound; $interpreted"
    # The compiled run's pictures kept for a look; the rest of the run's files go (a record of sync points that was not the
    # same stays there otherwise, gigabytes of it).
    $from = Join-Path $runs "$label\same-as-stock"
    if (Test-Path -LiteralPath $from) {
        $again = Join-Path $outDir "shots\$Key\again"
        New-Item -ItemType Directory -Force $again | Out-Null
        Get-ChildItem -LiteralPath $from -Filter '*.png' -File -ErrorAction SilentlyContinue | Copy-Item -Destination $again -Force
    }
    if (Test-Path -LiteralPath (Join-Path $runs $label)) { cmd /c rmdir /s /q "$(Join-Path $runs $label)" | Out-Null }
}

function Get-Median([long[]]$Values) {
    $sorted = @($Values | Sort-Object)
    if ($sorted.Count -eq 0) { return 0.0 }
    $half = [int][Math]::Floor($sorted.Count / 2)
    if ($sorted.Count % 2) { return [double]$sorted[$half] }
    return ($sorted[$half - 1] + $sorted[$half]) / 2.0
}

# How busy the computer is: the share of its processors' time in use over some seconds, in percent (the system's own
# counter of idle time, which has no name in a language); -1 where it cannot be read.
function Get-Busy([int]$Seconds = 3) {
    $filter = "Name='_Total'"
    $first = Get-CimInstance Win32_PerfRawData_PerfOS_Processor -Filter $filter -ErrorAction SilentlyContinue
    Start-Sleep -Seconds $Seconds
    $second = Get-CimInstance Win32_PerfRawData_PerfOS_Processor -Filter $filter -ErrorAction SilentlyContinue
    if (-not $first -or -not $second) { return -1.0 }
    $time = [double]$second.Timestamp_Sys100NS - [double]$first.Timestamp_Sys100NS
    if ($time -le 0) { return -1.0 }
    return [Math]::Round([Math]::Max(0.0, 100.0 * (1.0 - ([double]$second.PercentProcessorTime - [double]$first.PercentProcessorTime) / $time)), 1)
}

# Waits until other work has at most -ThreadBusy percent of the processors' time, -ThreadWait minutes at the longest,
# and gives what it read last: more than -ThreadBusy where it stayed so, -1 where it cannot be read, and 0 unread
# with -ThreadBusy 100 or more.
function Wait-Calm {
    if ($ThreadBusy -ge 100) { return 0.0 }
    $busy = Get-Busy
    $until = (Get-Date).AddMinutes($ThreadWait)
    while ($busy -gt $ThreadBusy -and (Get-Date) -lt $until) { Start-Sleep -Seconds 20; $busy = Get-Busy }
    return $busy
}

function Invoke-Thread([string]$Key, [string]$Image) {
    $play = Join-Path $outDir "play\$Key"
    $session = Get-PlaySession $Key
    $end = if ($session) { Get-SessionEnd $session } else { 0 }
    if ($end -le 0) { Stamp "${Key}: no session that ended: not run with PCSX2's VU thread"; Note $Key 'thread' 'FAILED' 'no session'; return }
    if (-not (Test-Programs $Key 'thread' $play)) { return }
    # What PCSX2's VU thread tells a program (SIGNAL, FINISH, LABEL, the T bit) comes in the computer's time. A wait that
    # passes at once while that thread still has work lets the console's time go by before the answer is there, and the
    # game starts fewer of VU1's programs in the same frames: fewer pictures (docs\adr\0106, found so with six sessions at
    # a time; one at a time it was within what two runs differ by). So a game's runs go several at a time, both ways
    # among them, each from a twin of the folder (hard links): the load is the check's own, whatever else the list has.
    $todo = New-Object Collections.Queue
    $counts = @{ on = @(); off = @() }
    $wrong = @()
    $going = New-Object Collections.ArrayList
    # A game whose runs do not all start the same count of programs is one that thread's news reaches in the computer's
    # time. Its runs differ by much (Tony Hawk's Pro Skater 4's by a factor of nearly three with six at a time), and
    # the median of three says little: three each way of 0.16's own gave 87.0% once, six gave 99.8%. So it gets as
    # many again.
    $rounds = 0; $more = $ThreadRounds; $busiest = 0.0
    while ($more -gt 0) {
        # The check wants the computer to itself. With other work on its processors PCSX2's VU thread is late both
        # ways, every run starts fewer of VU1's programs, and the difference looked for goes: with five other runs
        # beside, the program with ADR 0106's fault passed in three of four sessions (2026-12-31; docs\development.md,
        # "Games as they are played"). So before each lot of runs, none of this game's own going, other work is looked
        # at and waited for; where it stays too much, or cannot be read, the part does not judge.
        Wait-NoGame
        $busy = Wait-Calm
        if ($busy -lt 0 -or $busy -gt $ThreadBusy) {
            $why = if ($busy -lt 0) { "how much of the processors' time other work has could not be read (-ThreadBusy 100 runs the part without looking)" }
            else { "other work had $($busy.ToString('F0', $inv))% of the computer's processors' time after $ThreadWait minutes of waiting for at most $ThreadBusy% (-ThreadBusy)" }
            Stamp "${Key}: ${why}: not run with PCSX2's VU thread$(if ($rounds -gt 0) { ' any further' })"
            $wrong += "not run$(if ($rounds -gt 0) { ' to its end' }): ${why}, and with that the check says nothing"
            break
        }
        $busiest = [Math]::Max($busiest, $busy)
        foreach ($round in ($rounds + 1)..($rounds + $more)) { foreach ($k in 0, 1) { $todo.Enqueue(@{ Way = @('on', 'off')[($k + $round - 1) % 2]; Round = $round }) } }
        $rounds += $more; $more = 0
        while ($todo.Count -gt 0 -or $going.Count -gt 0) {
            while ($todo.Count -gt 0 -and $going.Count -lt $ThreadAtOnce) {
                Wait-NoGame
                $next = $todo.Dequeue()
                $label = "$Key-thread-$($next.Way)-$($next.Round)"
                $twin = Join-Path $outDir "twins\$label"
                $null = New-FolderTwin $play $twin $play
                $log = Join-Path $logs "$label.log"
                $arguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$(Join-Path $PSScriptRoot 'game.ps1')`"", '-Image', "`"$Image`"", '-Bios', "`"$Bios`"",
                    '-Config', 'ps2n-static', '-Renderer', 'vulkan', '-Upscale', '1', '-Name', "play-games\$label", '-Seconds', '7200',
                    '-Runtime', "`"$(Join-Path $twin 'ps2n-host.exe')`"", '-Replay', "`"$session`"", '-Frames', "$end", '-Pcsx2VuThread', '-LookAhead', $next.Way)
                $process = Start-Process powershell -WindowStyle Hidden -PassThru -RedirectStandardOutput $log -RedirectStandardError "$log.err" -ArgumentList $arguments
                $null = $process.Handle
                $null = $going.Add([pscustomobject]@{ Way = $next.Way; Round = $next.Round; Label = $label; Twin = $twin; Log = $log; Process = $process; Started = Get-Date })
            }
            foreach ($g in @($going)) {
                if (-not $g.Process.HasExited) { continue }
                $going.Remove($g)
                $wall = ((Get-Date) - $g.Started).TotalSeconds
                # (What game.ps1 could not do it says on its error stream.)
                $errors = @(Get-Content -LiteralPath "$($g.Log).err" -ErrorAction SilentlyContinue | Where-Object { "$_".Trim() })
                if ($errors) { Add-Content -LiteralPath $g.Log -Value $errors }
                Remove-Item -LiteralPath "$($g.Log).err" -ErrorAction SilentlyContinue
                $output = @(Get-Content -LiteralPath $g.Log -ErrorAction SilentlyContinue | ForEach-Object { "$_" })
                $null = Stop-StrayHost @($g.Twin)
                $stopped = [bool]($output | Where-Object { $_ -match 'stopped at frame limit' })
                $count = -1L
                if ("$($output | Where-Object { $_ -match 'VU1 provider: \d+ runs' } | Select-Object -Last 1)" -match 'VU1 provider: (\d+) runs') { $count = [long]$Matches[1] }
                $onThread = "$($output | Where-Object { $_ -match "VU1 provider: \d+ of its \d+ runs were on PCSX2's VU thread" } | Select-Object -Last 1)" -replace "^.*VU1 provider: ", ''
                $threaded = 0L
                if ("$onThread" -match '^(\d+) of its \d+ runs') { $threaded = [long]$Matches[1] }
                Stamp ("{0}: {1:N0} s; stopped at the frame limit: {2}; VU1's programs started: {3}{4}" -f $g.Label, $wall, $stopped, $count, $(if ($onThread) { " ($onThread)" } else { '' }))
                if (-not $stopped) { $wrong += "the run $($g.Way) $($g.Round) did not run to its last frame"; $output | Select-Object -Last 12 | ForEach-Object { Write-Host "  : $(Short $_ 300)" } }
                elseif ($count -lt 0) { $wrong += "the run $($g.Way) $($g.Round) did not say how many of VU1's programs it started" }
                # (The part is for that thread: a run that started VU1's programs on the CPU thread says nothing of it.)
                elseif ($threaded -lt $count) { $wrong += "in the run $($g.Way) $($g.Round) not all of VU1's programs were on PCSX2's VU thread ($threaded of $count)" }
                else { $counts[$g.Way] += $count }
                if (Test-Path -LiteralPath (Join-Path $runs $g.Label)) { cmd /c rmdir /s /q "$(Join-Path $runs $g.Label)" | Out-Null }
                if (Test-Path -LiteralPath $g.Twin) { cmd /c rmdir /s /q "$($g.Twin)" | Out-Null }
            }
            if ($going.Count -gt 0) { Start-Sleep -Seconds 2 }
        }
        if (-not $wrong -and $rounds -eq $ThreadRounds -and @(@($counts['on']) + @($counts['off']) | Sort-Object -Unique).Count -gt 1) {
            $more = $ThreadRounds
            Stamp "${Key}: its runs do not all start the same count of VU1's programs: $more more each way"
        }
    }
    $with = Get-Median ([long[]]$counts['on']); $without = Get-Median ([long[]]$counts['off'])
    $share = if ($without -gt 0) { 100.0 * $with / $without } else { 100.0 }
    $said = ("VU1's programs started with the look ahead: {0}; without: {1}; the medians {2:N0} and {3:N0}, the first {4} of the second" -f
        ($counts['on'] -join ' '), ($counts['off'] -join ' '), $with, $without, ($share.ToString('F1', $inv) + '%'))
    $said += if ($ThreadBusy -ge 100) { "; how busy the computer was with other work was not looked at (-ThreadBusy $ThreadBusy)" }
    else { "; other work had at most $($busiest.ToString('F0', $inv))% of the processors' time when its runs began" }
    if (@($counts['on']).Count + @($counts['off']).Count -eq 0 -and $wrong) {
        Note $Key 'thread' 'FAILED' ($wrong -join '; ')
        return
    }
    if (-not $wrong -and $share -lt $ThreadLeast) { $wrong += "with the look ahead the game starts fewer of VU1's programs than $ThreadLeast% of what it starts without" }
    if (-not $wrong -and $with -le 0 -and $without -le 0) { $said += "; it starts none of VU1's programs, so this says nothing of it" }
    Stamp "thread, ${Key}: $said"
    Note $Key 'thread' $(if ($wrong) { 'FAILED' } else { 'PASSED' }) ("{0}{1}" -f $(if ($wrong) { ($wrong -join '; ') + '. ' } else { '' }), $said)
}

# ---- one game's parts, here or in processes of their own ------------------------------------------------------------
function Invoke-Parts([string[]]$Which, [int]$Most, [string]$Tag) {
    $todo = @($Which | Where-Object { $what -contains $_ })
    if ($todo.Count -eq 0) { return }
    $running = New-Object Collections.ArrayList
    foreach ($row in $rows) {
        $key = $row[0]
        while ($running.Count -ge $Most) {
            foreach ($r in @($running)) { if ($r.Process.HasExited) { Get-Content -LiteralPath $r.Log -ErrorAction SilentlyContinue | ForEach-Object { Write-Host $_ }; $running.Remove($r) } }
            if ($running.Count -ge $Most) { Start-Sleep -Seconds 3 }
        }
        $log = Join-Path $logs "$Tag-$key.log"
        $arguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"", '-One', '-Bios', "`"$Bios`"", '-Kit', "`"$kitDir`"", '-List', "`"$listFile`"", '-Pads', "`"$padsDir`"",
            '-Out', "`"$outDir`"", '-Games', $key, '-Parts', ($todo -join ','), '-Clock', $Clock, '-StaysInterpreted', "$StaysInterpreted",
            '-ThreadAtOnce', "$ThreadAtOnce", '-ThreadRounds', "$ThreadRounds", '-ThreadLeast', "$ThreadLeast", '-ThreadBusy', "$ThreadBusy", '-ThreadWait', "$ThreadWait",
            '-StockAtOnce', "$StockAtOnce", '-StockRoom', "$StockRoom", '-RoomFloor', "$RoomFloor")
        $proc = Start-Process powershell -WindowStyle Hidden -PassThru -RedirectStandardOutput $log -RedirectStandardError "$log.err" -ArgumentList $arguments
        $null = $proc.Handle
        $null = $running.Add([pscustomobject]@{ Key = $key; Process = $proc; Log = $log })
    }
    while ($running.Count -gt 0) {
        foreach ($r in @($running)) { if ($r.Process.HasExited) { Get-Content -LiteralPath $r.Log -ErrorAction SilentlyContinue | ForEach-Object { Write-Host $_ }; $running.Remove($r) } }
        if ($running.Count -gt 0) { Start-Sleep -Seconds 3 }
    }
}
if ($One) {
    foreach ($row in $rows) {
        $key = $row[0]; $image = $row[1]
        $presses = Read-Presses $key
        if (-not $presses) { Stamp "${key}: no list of presses that says how long its session is ($padsDir\$key\play.pad)"; foreach ($part in $what) { Note $key $part 'FAILED' 'no list of presses' }; continue }
        if ($what -contains 'first') { Invoke-First $key $image $presses }
        if ($what -contains 'gate') { Invoke-Gate $key $image }
        if ($what -contains 'after') { Invoke-After $key }
        if ($what -contains 'stock') { Invoke-Stock $key $image $presses }
        if ($what -contains 'thread') { Invoke-Thread $key $image }
    }
    exit 0
}
Invoke-Parts @('first') $FirstAtOnce 'first'
Invoke-Parts @('gate', 'after', 'stock') $AtOnce 'again'
# (A game at a time: its own runs are what goes several at a time.)
Invoke-Parts @('thread') 1 'thread'

# ---- the table, and how it ends -------------------------------------------------------------------------------------
# A part that was asked for and left no line this time did not run to its end (its process ended early, or never
# started): that is a failure, whatever an earlier run's line says of it.
$lines = @(Get-Content -LiteralPath $results -ErrorAction SilentlyContinue)
$now = @{}
for ($i = $resultsFrom; $i -lt $lines.Count; $i++) { $x = $lines[$i] -split "`t"; if ($x.Count -ge 5) { $now["$($x[1])/$($x[2])"] = $true } }
foreach ($row in $rows) {
    foreach ($part in 'first', 'gate', 'after', 'stock', 'thread') {
        if ($what -contains $part -and -not $now.ContainsKey("$($row[0])/$part")) { Stamp "$($row[0]): its part $part left no result"; Note $row[0] $part 'FAILED' 'the part left no result: its process ended early or did not start (see the logs)' }
    }
}
$last = @{}
foreach ($line in @(Get-Content -LiteralPath $results -ErrorAction SilentlyContinue)) {
    $x = $line -split "`t"
    if ($x.Count -ge 5) { $last["$($x[1])/$($x[2])"] = @($x[3], $x[4]) }
}
$failed = @()
foreach ($row in $rows) { foreach ($part in 'make', 'first', 'gate', 'after', 'stock', 'thread') { if ($what -contains $part -and $last.ContainsKey("$($row[0])/$part") -and $last["$($row[0])/$part"][0] -eq 'FAILED') { $failed += "$($row[0]) $part" } } }
if ($what -contains 'table') {
    $table = @("| Game | Made | First session | Compiled beside | Compiled after | Held to stock PCSX2 | With PCSX2's VU thread |", '|---|---|---|---|---|---|---|')
    foreach ($row in $rows) {
        $cells = foreach ($part in 'make', 'first', 'gate', 'after', 'stock', 'thread') { if ($last.ContainsKey("$($row[0])/$part")) { "$($last["$($row[0])/$part"][0].ToLower()): $(Short $last["$($row[0])/$part"][1] 160)" } else { '' } }
        $table += "| $($row[0]) | $($cells -join ' | ') |"
    }
    [IO.File]::WriteAllLines((Join-Path $outDir 'table.md'), [string[]]$table)
    Stamp "the table: $(Join-Path $outDir 'table.md')"
}
if ($failed) { Stamp "play-games done: FAILED in $($failed.Count) parts: $($failed -join ', ')"; exit 1 }
Stamp 'play-games done: nothing failed'
exit 0
