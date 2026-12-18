# SPDX-License-Identifier: GPL-3.0-or-later
<#
.SYNOPSIS
Times any number of sides on sessions run again, in turns, and says how far apart they are.

.DESCRIPTION
time-games.ps1 times two sides for a release: stock PCSX2 and the compiled
game. This times as many as it is given, for a change that is tried or to see
where a difference lies (docs\adr\0075): each session of the list run again
without a window by every side, round after round, the order turned by one
every round, each run timed from its first frame to its last. At the end, for
every two sides, the difference of their times round by round with its
standard error: a difference smaller than twice that is not one.

A side is  <name>=<configuration>@<runtime>[@<suffix>][+<option>...]

  <name>           letters and digits; the side's lines and its twin are named by it
  <configuration>  stock-jit (PCSX2's recompilers) or ps2n-static (the compiled game)
  <runtime>        where its ps2n-host.exe is: a build tree (its ps2n\bin), or any
                   folder a runtime was put aside in
  <suffix>         the side runs the list's folder with this after its name: another
                   copy of the game's folder, with other modules. Left out: the
                   list's folder itself
  <option>         iop-jit   PCSX2's IOP recompiler in the place of PS2Native's IOP provider
                   vu-jit    PCSX2's VU recompiler in the place of PS2Native's VU provider
                   vu0-jit, vu1-jit   for that VU alone
                   cpu-thread  VU1 on the main processor thread for this side
                   arg:<Name>:<value>   one of game.ps1's own parameters (arg:CallSites:off):
                               a switch of the runtime's, so that one build is timed both ways;
                               or one of PCSX2's settings
                               (arg:Pcsx2Setting:EmuCore/EnableThreadPinning=true)

Sides are separated by commas. Each runs from a twin of its folder with its
runtime (<folder>-t-<name>: hard links, no space taken), made again each time.

Which games and sessions: time-games.ps1's list (-List, build\measure\timed.txt).
Every side has VU1 on PCSX2's VU thread, as PCSX2 has it by default where the
computer has three cores or more; -CpuThread has none.

With -Marks, the frames at which the time is noted besides the first and the
last (ps2n-host -mark): the parts of a session between them are then compared
too. The processor time each side's CPU thread, VU thread and GS thread used
is given beside its time: a run's time is the time of whichever thread the
others wait for.

Time alone on the computer. Ten rounds of four games and three sides take
about seventy minutes. Every run is appended to -Results. The script ends with
1 where a run gave no time, as a side whose runtime refuses the folder's
modules does.

.EXAMPLE
& scripts\windows\hidden.ps1 -Script time-turns.ps1 -Output build\measure\turns.log -Arguments '-Bios C:\bios\scph70004.bin -Rounds 10 -Sides stock=stock-jit@build\windows-clang-stock,jit=stock-jit@build\windows-clang-module,ps2n=ps2n-static@build\windows-clang-module'
& scripts\windows\hidden.ps1 -Script time-turns.ps1 -Output build\measure\turns.log -Arguments '-Bios C:\bios\scph70004.bin -Games gt3 -Sides before=ps2n-static@build\measure\runtimes\before,after=ps2n-static@build\windows-clang-module'
#>
param(
    [string]$Bios = $env:PS2N_BIOS,
    [string]$List = 'build\measure\timed.txt',
    [string]$Sides = '',
    [int]$Rounds = 10,
    # What this timing's lines are called in -Results. Letters and digits.
    [string]$Mark = '',
    # Only these of the list's games (comma-separated names).
    [string]$Games = '',
    # Frames at which the time is noted besides the first and the last (comma-separated).
    [string]$Marks = '',
    # Every run stops at this frame. 0: each session whole.
    [int]$Frames = 0,
    [string]$Results = 'build\measure\results.txt',
    [switch]$CpuThread,
    # Append guest frame-time percentiles and 1% and 0.1% lows to each result.
    [switch]$FramePacing
)

$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot 'common.ps1')
Set-QuietPriority

function InRoot([string]$path) {
    if ([IO.Path]::IsPathRooted($path)) { return $path }
    return (Join-Path $Ps2nRoot $path)
}
if (-not $Bios) { throw "A BIOS image is needed: -Bios <file>, or set PS2N_BIOS." }
$Bios = (Resolve-Path -LiteralPath $Bios).Path
if (-not $Mark) { $Mark = 'U' + (Get-Date -Format 'MMddHHmm') }
if ($Mark -notmatch '^[A-Za-z0-9]+$') { throw "-Mark is letters and digits: $Mark" }
if ($Rounds -lt 1) { throw "-Rounds is at least 1." }
$resultsFile = InRoot $Results
$logs = Join-Path (Split-Path $resultsFile) 'logs'
Set-Location $Ps2nRoot

# The sides.
$sideList = @()
foreach ($text in @($Sides -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })) {
    if ($text -notmatch '^([A-Za-z0-9]+)=([a-z0-9-]+)@(.+)$') { throw "Not a side (<name>=<configuration>@<runtime>[@<suffix>][+<option>...]): $text" }
    $name = $Matches[1]; $config = $Matches[2]; $rest = $Matches[3]
    if ($config -notin 'stock-jit', 'ps2n-static') { throw "A side's configuration is stock-jit or ps2n-static: $text" }
    $options = @()
    $plus = $rest -split '\+'
    $rest = $plus[0]
    if ($plus.Count -gt 1) { $options = @($plus[1..($plus.Count - 1)]) }
    $suffix = ''
    $at = $rest -split '@'
    $runtime = $at[0]
    if ($at.Count -gt 2) { throw "A side has one runtime and at most one suffix: $text" }
    if ($at.Count -eq 2) { $suffix = $at[1] }
    $hostDir = InRoot $runtime
    if (Test-Path -LiteralPath (Join-Path $hostDir 'ps2n\bin\ps2n-host.exe')) { $hostDir = Join-Path $hostDir 'ps2n\bin' }
    if (-not (Test-Path -LiteralPath (Join-Path $hostDir 'ps2n-host.exe'))) { throw "No ps2n-host.exe in $runtime (side $name)." }
    $extra = @()
    $thread = -not $CpuThread
    foreach ($option in $options) {
        switch ($option) {
            'iop-jit' { $extra += @('-IopPs2n', 'off') }
            'vu-jit' { $extra += @('-VuPs2n', 'none') }
            'vu0-jit' { $extra += @('-VuPs2n', '1') }
            'vu1-jit' { $extra += @('-VuPs2n', '0') }
            'cpu-thread' { $thread = $false }
            default {
                # arg:<Name>:<value>: one of game.ps1's own parameters, for a switch of the runtime's that is being tried.
                if ($option -match '^arg:([A-Za-z0-9]+):([A-Za-z0-9._/=-]+)$') { $extra += @("-$($Matches[1])", $Matches[2]) }
                else { throw "A side's options are iop-jit, vu-jit, vu0-jit, vu1-jit, cpu-thread and arg:<Name>:<value>: $text" }
            }
        }
    }
    if ($sideList | Where-Object { $_.Name -eq $name }) { throw "Two sides are called $name." }
    $sideList += [pscustomobject]@{ Name = $name; Config = $config; HostDir = $hostDir; Suffix = $suffix; Extra = $extra; Thread = $thread; Text = $text; Changes = '' }
}
if ($sideList.Count -lt 2) { throw "Two sides at least: -Sides <name>=<configuration>@<runtime>,<name>=..." }

# The games.
$wanted = @($Games -split ',' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
$timed = @()
foreach ($row in (Read-List (InRoot $List))) {
    if ($row.Count -ne 5) { throw "A line of $List has $($row.Count) parts, not 5: $($row -join ' | ')" }
    if ($wanted -and $wanted -notcontains $row[0]) { continue }
    if ($row[0] -notmatch '^[A-Za-z0-9_-]+$') { throw "A game's name in $List is letters, digits, - and _: $($row[0])" }
    foreach ($path in $row[1], $row[2], $row[3]) { if (-not (Test-Path -LiteralPath $path)) { throw "$List names what is not there: $path" } }
    $timed += [pscustomobject]@{ Name = $row[0]; Image = $row[1]; Folder = $row[2].TrimEnd('\'); Session = $row[3]; Renderer = $row[4] }
}
if (-not $timed) { throw "No game to time: $List has none$(if ($wanted) { " of $Games" })." }

$markFrames = @($Marks -split '[,;\s]+' | Where-Object { $_ -ne '' } | ForEach-Object { [int]$_ } | Sort-Object -Unique)
$pcsx2 = "$(git -C third_party\pcsx2 describe --tags 2>$null)"
Stamp "time-turns $Mark at $(git rev-parse --short HEAD), files differing from it: $(@(git status --porcelain).Count); PCSX2 $pcsx2; $Rounds rounds; games: $(($timed | ForEach-Object { $_.Name }) -join ', ')"
foreach ($side in $sideList) {
    Stamp ("  side {0}: {1}{2}, ps2n-host.exe {3}{4}{5}" -f $side.Name, $side.Config, $(if ($side.Extra) { ' ' + ($side.Extra -join ' ') } else { '' }),
        (Get-FileNote (Join-Path $side.HostDir 'ps2n-host.exe')), $(if ($side.Suffix) { ", folders with $($side.Suffix)" } else { '' }),
        $(if ($side.Thread) { ", VU1 on PCSX2's VU thread" } else { ', VU1 on the main thread' }))
}

# A twin of each side's folder, with the side's runtime.
$twins = @{}
foreach ($game in $timed) {
    foreach ($side in $sideList) {
        $from = "$($game.Folder)$($side.Suffix)"
        if (-not (Test-Path -LiteralPath $from)) { throw "No folder $from (side $($side.Name), game $($game.Name))." }
        $to = "$from-t-$($side.Name)"
        # A runtime that has only just ended may still hold its folder, and the twin is then not made whole.
        $count = 0
        for ($attempt = 1; $attempt -le 6; $attempt++) {
            $count = New-FolderTwin $from $to $side.HostDir
            if (Test-Path -LiteralPath (Join-Path $to 'ps2n-host.exe')) { break }
            Start-Sleep -Seconds 3
        }
        if (-not (Test-Path -LiteralPath (Join-Path $to 'ps2n-host.exe'))) { throw "The twin $to could not be made." }
        $twins["$($game.Name)/$($side.Name)"] = $to
        # Which of PS2Native's changes to PCSX2's code the side's runtime has, trial ones among them (docs\adr\0078):
        # the second line of its -help, asked in the first twin, which has the folder's DLLs beside it.
        if (-not $side.Changes) {
            $help = @(cmd /c "`"$(Join-Path $to 'ps2n-host.exe')`" -help 2>&1")
            $side.Changes = if ($help.Count -ge 2) { "$($help[1])".Trim() } else { 'unknown' }
            Stamp "  side $($side.Name)'s runtime: $($side.Changes)"
        }
        Stamp "$(Split-Path $to -Leaf): $count files; its modules:$((Get-ChildItem -LiteralPath $from -Filter 'ps2n-*.dll' | ForEach-Object { '{0} {1:MM-dd HH:mm}' -f $_.Name, $_.LastWriteTime }) -join ', ')"
    }
}

# The mean of some numbers and its standard error.
function Get-Spread([double[]]$Values) {
    $n = $Values.Count
    if ($n -eq 0) { return [pscustomobject]@{ Mean = 0.0; Se = 0.0; Count = 0 } }
    $mean = ($Values | Measure-Object -Average).Average
    $se = 0.0
    if ($n -gt 1) {
        $sum = 0.0
        foreach ($value in $Values) { $sum += ($value - $mean) * ($value - $mean) }
        $se = [Math]::Sqrt($sum / ($n - 1)) / [Math]::Sqrt($n)
    }
    return [pscustomobject]@{ Mean = $mean; Se = $se; Count = $n }
}
function Format-Number([double]$Value, [string]$Format = 'F2') {
    return $Value.ToString($Format, [Globalization.CultureInfo]::InvariantCulture)
}

# What a run said of the time at its marks, and of its threads' processor time there.
function Get-RunMarks($output) {
    $wall = @(); $threads = @()
    $line = $output | Where-Object { $_ -match 'wall-clock time since the host started' } | Select-Object -Last 1
    if ($line) {
        foreach ($m in [regex]::Matches($line, 'frame (\d+) at ([\d.]+) s')) {
            $wall += [pscustomobject]@{ Frame = [int]$m.Groups[1].Value; Seconds = [double]$m.Groups[2].Value }
        }
    }
    $line = $output | Where-Object { $_ -match 'processor time since the host started' } | Select-Object -Last 1
    if ($line) {
        foreach ($m in [regex]::Matches($line, 'frame (\d+): ([\d.]+), ([\d.]+), ([\d.]+) s')) {
            $threads += [pscustomobject]@{ Frame = [int]$m.Groups[1].Value; Cpu = [double]$m.Groups[2].Value; Vu = [double]$m.Groups[3].Value; Gs = [double]$m.Groups[4].Value }
        }
    }
    return [pscustomobject]@{ Wall = $wall; Threads = $threads }
}

$all = @()
foreach ($game in $timed) {
    for ($round = 1; $round -le $Rounds; $round++) {
        # The order turned by one every round.
        $order = @()
        for ($i = 0; $i -lt $sideList.Count; $i++) { $order += $sideList[($i + $round - 1) % $sideList.Count] }
        foreach ($side in $order) {
            Wait-NoGame
            $folder = $twins["$($game.Name)/$($side.Name)"]
            $name = "u-$($game.Name)-$Mark-$($side.Name)-$round"
            $extra = @($side.Extra)
            if ($markFrames) { $extra += @('-Marks', ((@(1) + $markFrames) -join ',')) }
            $run = Invoke-Replay -Image $game.Image -Bios $Bios -Runtime (Join-Path $folder 'ps2n-host.exe') -Session $game.Session -Frames $Frames `
                -Config $side.Config -Renderer $game.Renderer -Name $name -Seconds 2400 -Marks:(-not $markFrames) -VuThread:$side.Thread `
                -Extra $extra -Log (Join-Path $logs "$name.log") -FramePacing:$FramePacing
            # (Not $marks: a name is one variable whatever its case, and -Marks is a parameter.)
            $noted = Get-RunMarks $run.Output
            $cpu = $null; $vu = $null; $gs = $null
            if ($noted.Threads.Count -ge 2) {
                $cpu = $noted.Threads[-1].Cpu - $noted.Threads[0].Cpu
                $vu = $noted.Threads[-1].Vu - $noted.Threads[0].Vu
                $gs = $noted.Threads[-1].Gs - $noted.Threads[0].Gs
            }
            # Micro code or IOP code a compiled run had to interpret makes its time another run's.
            $interpreted = 0
            foreach ($line in @($run.Output | Where-Object { $_ -match 'blocks' -and $_ -match '(\d+) interpreted, which ran (\d+) times' })) {
                if ($line -match '(\d+) interpreted, which ran (\d+) times') { $interpreted += [long]$Matches[2] }
            }
            $seconds = ''
            if ($null -ne $run.Seconds) { $seconds = Format-Seconds $run.Seconds }
            $threadText = ''
            if ($null -ne $cpu) { $threadText = "; processor time: CPU thread $(Format-Seconds $cpu), VU thread $(Format-Seconds $vu), GS thread $(Format-Seconds $gs) s" }
            $line = '{0} {1,-22} {2,-12} round {3}: {4,8} s (frames 1..{5}){6}; {7}; {8}{9}' -f (Get-Date -Format 'MM-dd HH:mm'), "$($game.Name)-$Mark-$($side.Name)",
                $side.Config, $round, $seconds, $run.LastFrame, $threadText, $run.Ee, $run.Verdict,
                $(if ($interpreted -gt 0) { "; INTERPRETED: blocks of micro code or IOP code ran $interpreted times interpreted" } else { '' })
            if ($FramePacing) { $line += "; $($run.Pacing)" }
            Add-Content -LiteralPath $resultsFile -Value $line
            Write-Host $line
            $all += [pscustomobject]@{ Game = $game.Name; Side = $side.Name; Round = $round; Seconds = $run.Seconds; Cpu = $cpu; Vu = $vu; Gs = $gs
                IsSession = $run.IsSession; Interpreted = $interpreted; Wall = $noted.Wall }
            $left = Stop-StrayHost @($folder)
            if ($left) { Stamp "a runtime of this measurement was still running ($left): stopped, and stopping here"; exit 1 }
        }
    }
}

Write-Host ''
Write-Host "PCSX2 $pcsx2; $Rounds rounds in turns, the order turned by one every round; seconds from the first frame to the last:"
foreach ($game in $timed) {
    Write-Host ''
    Write-Host "$($game.Name):"
    Write-Host ('  {0,-10} {1,8} {2,7} {3,6}   {4,-28} {5}' -f 'side', 'mean', 'least', 'runs', 'processor time: CPU, VU, GS', 'the session at every fingerprint')
    foreach ($side in $sideList) {
        $runs = @($all | Where-Object { $_.Game -eq $game.Name -and $_.Side -eq $side.Name })
        $times = @($runs | Where-Object { $null -ne $_.Seconds } | ForEach-Object { [double]$_.Seconds })
        $text = 'no time'; $least = ''
        if ($times) { $text = Format-Seconds (Get-Spread $times).Mean; $least = Format-Seconds ($times | Measure-Object -Minimum).Minimum }
        $threads = ''
        $withThreads = @($runs | Where-Object { $null -ne $_.Cpu })
        if ($withThreads) {
            $threads = '{0}, {1}, {2}' -f (Format-Seconds (Get-Spread @($withThreads | ForEach-Object { [double]$_.Cpu })).Mean),
                (Format-Seconds (Get-Spread @($withThreads | ForEach-Object { [double]$_.Vu })).Mean),
                (Format-Seconds (Get-Spread @($withThreads | ForEach-Object { [double]$_.Gs })).Mean)
        }
        $whole = @($runs | Where-Object { $_.IsSession }).Count
        $note = ''
        if (@($runs | Where-Object { $_.Interpreted -gt 0 })) { $note = '   INTERPRETED blocks in its runs: read their logs' }
        Write-Host ('  {0,-10} {1,8} {2,7} {3,6}   {4,-28} in {5} of {6} runs{7}' -f $side.Name, $text, $least, $times.Count, $threads, $whole, $runs.Count, $note)
    }
    # Every two sides: the second's time against the first's, round by round.
    for ($a = 0; $a -lt $sideList.Count; $a++) {
        for ($b = $a + 1; $b -lt $sideList.Count; $b++) {
            $differences = @()
            for ($round = 1; $round -le $Rounds; $round++) {
                $first = $all | Where-Object { $_.Game -eq $game.Name -and $_.Side -eq $sideList[$a].Name -and $_.Round -eq $round -and $null -ne $_.Seconds } | Select-Object -First 1
                $second = $all | Where-Object { $_.Game -eq $game.Name -and $_.Side -eq $sideList[$b].Name -and $_.Round -eq $round -and $null -ne $_.Seconds } | Select-Object -First 1
                if ($first -and $second -and $first.Seconds -gt 0) { $differences += (($second.Seconds / $first.Seconds) - 1.0) * 100.0 }
            }
            if (-not $differences) { continue }
            $spread = Get-Spread $differences
            $inErrors = ''
            if ($spread.Se -gt 0) { $inErrors = ", $(Format-Number ([Math]::Abs($spread.Mean) / $spread.Se) 'F1') standard errors" }
            Write-Host ('  {0} against {1}: {2}{3}%, standard error {4}%{5} ({6} rounds); times its time: {7}' -f $sideList[$b].Name, $sideList[$a].Name,
                $(if ($spread.Mean -ge 0) { '+' } else { '' }), (Format-Number $spread.Mean), (Format-Number $spread.Se), $inErrors, $spread.Count,
                (Format-Number (1.0 + $spread.Mean / 100.0) 'F3'))
        }
    }
    # The parts of the session between the marks, each side's mean.
    if ($markFrames) {
        # (Not $frames: -Frames is a parameter, and a number.)
        $notedAt = @($all | Where-Object { $_.Game -eq $game.Name -and $_.Wall.Count -ge 2 } | Select-Object -First 1 | ForEach-Object { $_.Wall | ForEach-Object { $_.Frame } })
        for ($i = 1; $i -lt $notedAt.Count; $i++) {
            $stretch = @()
            foreach ($side in $sideList) {
                $values = @()
                foreach ($one in @($all | Where-Object { $_.Game -eq $game.Name -and $_.Side -eq $side.Name })) {
                    $since = $one.Wall | Where-Object { $_.Frame -eq $notedAt[$i - 1] } | Select-Object -First 1
                    $until = $one.Wall | Where-Object { $_.Frame -eq $notedAt[$i] } | Select-Object -First 1
                    if ($since -and $until) { $values += ($until.Seconds - $since.Seconds) }
                }
                if ($values) { $stretch += "$($side.Name) $(Format-Seconds (Get-Spread $values).Mean)" }
            }
            Write-Host ('  frames {0,6}..{1,-6}: {2}' -f $notedAt[$i - 1], $notedAt[$i], ($stretch -join ', '))
        }
    }
}
Write-Host ''
# A run that gave no time (a runtime that refused the folder's modules, say):
# the ending says so, for a batch to stop at.
$noTime = @($all | Where-Object { $null -eq $_.Seconds })
if ($noTime) {
    Stamp ("time-turns done ($Mark): {0} of {1} runs gave no time ({2})" -f $noTime.Count, $all.Count,
        (@($noTime | ForEach-Object { "$($_.Game) $($_.Side)" } | Select-Object -Unique) -join ', '))
    exit 1
}
Stamp "time-turns done ($Mark)"
exit 0
