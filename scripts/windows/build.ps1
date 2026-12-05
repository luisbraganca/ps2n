# SPDX-License-Identifier: GPL-3.0-or-later
<#
.SYNOPSIS
Configures and builds PS2Native's proof of concept on Windows x64.

.DESCRIPTION
Drives the CMake project of the pinned PCSX2 submodule, unmodified, and adds
PS2Native's own targets to it through cmake\ps2n-inject.cmake.

Needs Visual Studio or its Build Tools with clang-cl, CMake and Ninja, and
PCSX2's Windows dependency package extracted so that deps\windows-x64\deps
holds bin, include and lib (docs\poc-log.md says where it comes from).

With -Game, a game's boot executable is compiled into the host as well. The
executable is read where it is; what is generated from it stays in the build
tree. The choice is remembered by the build tree until -Game is given again
(-Game none takes the game out). -GameMore names the executables the boot
executable loads itself, without the BIOS's loader, where a game is made of
several (docs\adr\0026): each is compiled as an image the host uses while
memory holds its code. Remembered like -Game; "none" forgets them.

With -Bios, the EE code of a BIOS dump is compiled into the host as well
(docs\adr\0017): the user's own dump, read where it is, and what is
generated from it stays in the build tree and never goes into the
repository. -BiosCapture adds what runs reported of the BIOS
(ps2n-host -bios-capture). Both are remembered like -Game; "none" takes
them out.

With -VuCapture, the vector units' micro code that runs of a game wrote
down is compiled into the host as well (docs\adr\0022): the blocks they had
to interpret (ps2n-host -vu-capture, which scripts\windows\game.ps1
-VuCapture puts together into one file), each as one function, found at
run time by what the block is and not by where the game put it. What is
generated stays in the build tree. -VuSelftestCapture does the same for
the self-test's random micro programs (scripts\windows\vu-selftest.ps1
makes the capture and calls this). Both are remembered like -Game; "none"
takes them out.

With -IopCapture, the I/O processor's code that runs of a game wrote down is
compiled into the host the same way (docs\adr\0023): the blocks they had to
interpret (ps2n-host -iop-capture, which scripts\windows\game.ps1
-IopCapture puts together into one file), each as one function, found at
run time by its instructions. It is the BIOS's modules' code and the game's,
and what is generated stays in the build tree. -IopSelftestCapture does the
same for the self-test's random IOP programs (scripts\windows\iop-selftest.ps1
makes the capture and calls this). Both are remembered like -Game; "none"
takes them out.

With -Pcsx2Source, another PCSX2 source tree is built in the place of the pinned
submodule: to try PS2Native on a newer PCSX2 before the submodule is moved,
or to check a change someone made to PCSX2 against the tests here. Give it a
build tree of its own with -BuildDir (under build\, which git ignores), and
the same -BuildDir to scripts\windows\test.ps1. That tree has to be close
enough to the pinned version for PS2Native's host to compile against it.

PS2Native's own changes to PCSX2's code are the patches in patches\pcsx2
(docs\adr\0050). The submodule is never edited for them: each file a patch
changes is copied into the build tree, the patches are applied to the copies,
and PCSX2's targets compile the copies (cmake\ps2n-pcsx2-patches.cmake).
-Pcsx2Patches off builds PCSX2 as it is, but for a change that only lets its
source compile here and whose header says so: that is how the tree stock
PCSX2 is timed on is built. "on", the default, with them. Remembered like
-Game.

-Pcsx2Trial <folder> adds trial changes to PCSX2's code (docs\adr\0078): the
patches of that folder, applied after those of patches\pcsx2 exactly as they
would be, to measure a change before it is put to the maintainer. Give it a
build tree of its own with -BuildDir; kit.ps1 refuses such a tree, and the
tree stock PCSX2 is timed on takes none. "none" takes the folder away.
Remembered like -Game.

.EXAMPLE
scripts\windows\build.ps1
scripts\windows\build.ps1 -Target ps2n-host, pcsx2-gsrunner
scripts\windows\build.ps1 -Game "C:\ps2\killzone\Killzone (Europe) (En,Fr,De,Es,It,Nl)\SCES_520.04"
scripts\windows\build.ps1 -Pcsx2Source C:\src\pcsx2 -BuildDir build\windows-clang-other
#>
param(
    [string[]]$Target = @('ps2n-host'),
    [string]$BuildDir = 'build\windows-clang',
    # Another PCSX2 source tree to build in the place of third_party\pcsx2.
    # (Not named Pcsx2: PowerShell would take it for the variable $pcsx2 below.)
    [string]$Pcsx2Source = '',
    # PCSX2's code built with PS2Native's changes to it (patches\pcsx2; docs\adr\0050): "on", as by default, or "off",
    # PCSX2 as it is but for a change that only lets its source compile here, for the tree stock PCSX2 is timed on. Remembered by the build tree, as -Game is.
    [ValidateSet('', 'on', 'off')][string]$Pcsx2Patches = '',
    # A folder of trial changes to PCSX2's code (docs\adr\0078), applied after patches\pcsx2's, or "none". Remembered by the build tree.
    [string]$Pcsx2Trial = '',
    [switch]$Reconfigure,
    # Build only the build-time tools (core/, recompiler/) and their unit tests.
    [switch]$ToolsOnly,
    # A game's boot executable to compile into the host, or "none".
    [string]$Game = '',
    # The executables it loads itself (docs\adr\0026), or "none": an array, or one string with the paths separated
    # by "|" (a character no Windows path has), as through powershell -File.
    [string[]]$GameMore = @(),
    # What earlier runs of the game reported for the recompiler (ps2n-host -capture), or "none".
    [string]$GameCapture = '',
    # A BIOS dump whose EE code to compile into the host, or "none".
    [string]$Bios = '',
    # What earlier runs reported of the BIOS for the recompiler (ps2n-host -bios-capture), or "none".
    [string]$BiosCapture = '',
    # What runs of a game reported of the vector units' micro code (ps2n-host -vu-capture), to compile into the host,
    # or "none". Remembered by the build tree, as -Game is.
    [string]$VuCapture = '',
    # The same from the host's self-test (scripts\windows\vu-selftest.ps1 makes it), or "none".
    [string]$VuSelftestCapture = '',
    # What runs of a game reported of the IOP's code (ps2n-host -iop-capture), to compile into the host, or "none".
    # Remembered by the build tree, as -Game is.
    [string]$IopCapture = '',
    # The same from the host's self-test (scripts\windows\iop-selftest.ps1 makes it), or "none".
    [string]$IopSelftestCapture = '',
    # Profile-guided optimization of the generated code (docs/adr/0019): "generate" builds it to count where it goes
    # (a run then writes the counts where LLVM_PROFILE_FILE says), "use" builds it with the merged counts given as
    # -PgoData (llvm-profdata merge), "off" without either. Remembered by the build tree, as -Game is.
    [ValidateSet('', 'generate', 'use', 'off')][string]$Pgo = '',
    [string]$PgoData = '',
    # Link-time optimization of PS2Native's own code, the generated code and the runtime (docs/adr/0019): "thin"
    # (ThinLTO), or "off". PCSX2's code is compiled as before either way. Remembered by the build tree, as -Game is.
    [ValidateSet('', 'thin', 'off')][string]$Lto = '',
    # The runtime itself, ps2n-host (PCSX2's core and what PS2Native adds to it), built as PCSX2's own releases are,
    # with link-time optimization: "on", or "off", as by default. Remembered by the build tree, as -Game is.
    [ValidateSet('', 'on', 'off')][string]$RuntimeLto = '',
    # The runtime itself built with a profile of play (docs/adr/0046): "generate" builds it to count what it runs (a
    # run then writes its counts where LLVM_PROFILE_FILE says; in a build tree without the wizard), "use" builds it
    # with the merged counts given as -RuntimePgoData (llvm-profdata merge), "off" without either. The counts come
    # from playing games and stay in the build tree. Remembered by the build tree, as -Game is.
    [ValidateSet('', 'generate', 'use', 'off')][string]$RuntimePgo = '',
    [string]$RuntimePgoData = '',
    # The compiled code built into modules of its own beside the host, one for each kind of code (ps2n-game.dll,
    # ps2n-bios.dll, ps2n-vu.dll, ps2n-iop.dll), compiled with PS2Native's own headers and nothing else, which the
    # host loads when it starts (docs\phase4-proposal.md, steps P4.1 and P4.2): "on", or "off" to build it into the
    # host, as by default, or
    # "imports" to compile it as for a module and link it into the host all the same (what reaching the core
    # through the import table costs, alone; docs\app-log.md, P4.1). Remembered by the build tree, as -Game is.
    [ValidateSet('', 'on', 'off', 'imports')][string]$Module = '',
    # The wizard, the application a game is made with (docs\phase4-proposal.md, step P4.5): "on" builds
    # ps2n-wizard.exe beside the host, with Qt from PCSX2's dependency package; "off" does not, as by default.
    # Remembered by the build tree, as -Game is.
    [ValidateSet('', 'on', 'off')][string]$Wizard = ''
)

$ErrorActionPreference = 'Stop'

$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$pcsx2 = Join-Path $root 'third_party\pcsx2'
$deps = Join-Path $root 'deps\windows-x64\deps'
$build = Join-Path $root $BuildDir

if ($Pcsx2Source) {
    $pcsx2 = (Resolve-Path -LiteralPath $Pcsx2Source).Path
    if (-not (Test-Path (Join-Path $pcsx2 'pcsx2\CMakeLists.txt'))) { throw "$pcsx2 is not a PCSX2 source tree." }
    if ($BuildDir -eq 'build\windows-clang') {
        throw "Give another PCSX2 source tree a build tree of its own: -BuildDir build\<name>."
    }
}
elseif (-not (Test-Path (Join-Path $pcsx2 'CMakeLists.txt'))) {
    throw "The PCSX2 submodule is missing. Run: git submodule update --init --depth 1"
}
if (-not (Test-Path (Join-Path $deps 'lib'))) {
    throw "PCSX2's Windows dependency package is not at $deps (see docs\poc-log.md)."
}

# cmake, ninja and clang-cl only exist inside a Visual Studio developer shell.
if (-not (Get-Command clang-cl.exe -ErrorAction SilentlyContinue)) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $vswhere)) { throw "Visual Studio (or its Build Tools) is not installed." }
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vs) { throw "No Visual Studio installation with the x64 C++ tools was found." }
    # The developer shell's own start-up script calls vswhere by name.
    $env:PATH = (Split-Path $vswhere) + ';' + $env:PATH
    Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
}

function ForCMake([string]$path) { $path -replace '\\', '/' }

# 1. The build-time tools and their unit tests (core/, recompiler/,
#    tests/unit/). They do not depend on PCSX2.
$tools = Join-Path $root 'build\tools-windows'
if ($Reconfigure -or -not (Test-Path (Join-Path $tools 'build.ninja'))) {
    cmake -S $root -B $tools -G Ninja -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
cmake --build $tools
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
if ($ToolsOnly) { exit 0 }

# 2. The run-time side (runtime/, host/), inside PCSX2's own CMake project.
#    Its build runs the recompiler built in step 1 on the test programs.
# A game to compile into the host: given here, it is put into the build tree's
# settings, which keep it until it is given again.
$gameSettings = @()
if ($Game) {
    $gamePath = if ($Game -eq 'none') { '' } else { ForCMake (Resolve-Path -LiteralPath $Game).Path }
    $gameSettings += "-DPS2N_GAME_ELF=$gamePath"
}
if ($GameCapture) {
    $capturePath = if ($GameCapture -eq 'none') { '' } else { ForCMake (Resolve-Path -LiteralPath $GameCapture).Path }
    $gameSettings += "-DPS2N_GAME_CAPTURE=$capturePath"
}
$more = @($GameMore | ForEach-Object { $_ -split '\|' } | Where-Object { $_ -ne '' })
if ($more.Count -gt 0) {
    $morePaths = if ($more.Count -eq 1 -and $more[0] -eq 'none') { @() } else {
        @($more | ForEach-Object { ForCMake (Resolve-Path -LiteralPath $_).Path })
    }
    # A CMake list: the paths separated by ";".
    $gameSettings += "-DPS2N_GAME_MORE=$($morePaths -join ';')"
}
if ($Bios) {
    $biosPath = if ($Bios -eq 'none') { '' } else { ForCMake (Resolve-Path -LiteralPath $Bios).Path }
    $gameSettings += "-DPS2N_BIOS_IMAGE=$biosPath"
}
if ($BiosCapture) {
    $biosCapturePath = if ($BiosCapture -eq 'none') { '' } else { ForCMake (Resolve-Path -LiteralPath $BiosCapture).Path }
    $gameSettings += "-DPS2N_BIOS_CAPTURE=$biosCapturePath"
}
if ($VuCapture) {
    $vuCapturePath = if ($VuCapture -eq 'none') { '' } else { ForCMake (Resolve-Path -LiteralPath $VuCapture).Path }
    $gameSettings += "-DPS2N_VU_CAPTURE=$vuCapturePath"
}
if ($VuSelftestCapture) {
    $vuSelftestPath = if ($VuSelftestCapture -eq 'none') { '' } else { ForCMake (Resolve-Path -LiteralPath $VuSelftestCapture).Path }
    $gameSettings += "-DPS2N_VU_SELFTEST_CAPTURE=$vuSelftestPath"
}
if ($IopCapture) {
    $iopCapturePath = if ($IopCapture -eq 'none') { '' } else { ForCMake (Resolve-Path -LiteralPath $IopCapture).Path }
    $gameSettings += "-DPS2N_IOP_CAPTURE=$iopCapturePath"
}
if ($IopSelftestCapture) {
    $iopSelftestPath = if ($IopSelftestCapture -eq 'none') { '' } else { ForCMake (Resolve-Path -LiteralPath $IopSelftestCapture).Path }
    $gameSettings += "-DPS2N_IOP_SELFTEST_CAPTURE=$iopSelftestPath"
}
if ($Pgo) {
    $gameSettings += "-DPS2N_PGO=$(if ($Pgo -eq 'off') { '' } else { $Pgo })"
    if ($Pgo -eq 'use') {
        if (-not $PgoData) { throw "-Pgo use needs -PgoData, the merged profile (llvm-profdata merge)." }
        $gameSettings += "-DPS2N_PGO_DATA=$(ForCMake (Resolve-Path -LiteralPath $PgoData).Path)"
    }
}
if ($Lto) {
    $gameSettings += "-DPS2N_LTO=$(if ($Lto -eq 'off') { '' } else { $Lto })"
}
if ($RuntimeLto) {
    $gameSettings += "-DPS2N_RUNTIME_LTO=$(if ($RuntimeLto -eq 'on') { 'ON' } else { 'OFF' })"
}
if ($RuntimePgo) {
    $gameSettings += "-DPS2N_RUNTIME_PGO=$(if ($RuntimePgo -eq 'off') { '' } else { $RuntimePgo })"
    if ($RuntimePgo -eq 'use') {
        if (-not $RuntimePgoData) { throw "-RuntimePgo use needs -RuntimePgoData, the merged profile (llvm-profdata merge)." }
        $gameSettings += "-DPS2N_RUNTIME_PGO_DATA=$(ForCMake (Resolve-Path -LiteralPath $RuntimePgoData).Path)"
    }
}
if ($Module) {
    $gameSettings += "-DPS2N_GAME_MODULE=$(if ($Module -eq 'on') { 'ON' } else { 'OFF' })"
    $gameSettings += "-DPS2N_GAME_IMPORTS=$(if ($Module -eq 'imports') { 'ON' } else { 'OFF' })"
}
if ($Wizard) {
    $gameSettings += "-DPS2N_WIZARD=$(if ($Wizard -eq 'on') { 'ON' } else { 'OFF' })"
}
if ($Pcsx2Patches) {
    $gameSettings += "-DPS2N_PCSX2_PATCHES=$(if ($Pcsx2Patches -eq 'on') { 'ON' } else { 'OFF' })"
}
if ($Pcsx2Trial) {
    $trialPath = ''
    if ($Pcsx2Trial -ne 'none') {
        $trialFolder = if ([IO.Path]::IsPathRooted($Pcsx2Trial)) { $Pcsx2Trial } else { Join-Path $root $Pcsx2Trial }
        if (-not (Test-Path -LiteralPath $trialFolder -PathType Container)) { throw "-Pcsx2Trial: no folder at $trialFolder" }
        $trialPath = ForCMake (Resolve-Path -LiteralPath $trialFolder).Path
    }
    $gameSettings += "-DPS2N_PCSX2_TRIAL_PATCHES=$trialPath"
}

if ($Reconfigure -or $gameSettings -or -not (Test-Path (Join-Path $build 'build.ninja'))) {
    # The flags PCSX2's own CI uses for its Windows CMake build with clang-cl,
    # minus the Qt interface, and minus link-time optimization, which
    # -RuntimeLto on gives the runtime (a release's has it, docs\adr\0047).
    cmake -S $pcsx2 -B $build -G Ninja `
        -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl `
        -DCMAKE_BUILD_TYPE=Release `
        "-DCMAKE_PREFIX_PATH=$(ForCMake $deps)" `
        -DDISABLE_ADVANCE_SIMD=ON `
        -DENABLE_QT_UI=OFF -DENABLE_TESTS=OFF `
        "-DCMAKE_PROJECT_Pcsx2_INCLUDE=$(ForCMake (Join-Path $root 'cmake\ps2n-inject.cmake'))" `
        "-DPS2N_ROOT=$(ForCMake $root)" `
        "-DPS2N_RECOMP=$(ForCMake (Join-Path $tools 'bin\ps2n-recomp.exe'))" `
        @gameSettings
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

# With the compiled code in modules of its own, the host does not run without the modules.
$cache = Join-Path $build 'CMakeCache.txt'
if (($Target -contains 'ps2n-host') -and (Test-Path $cache) -and
    (Select-String -LiteralPath $cache -Pattern '^PS2N_GAME_MODULE:BOOL=ON$' -Quiet)) {
    $Target = @($Target) + 'ps2n-modules'
}
# And the wizard, where the tree builds it, with what a game compiles new code with itself (P4.6).
if (($Target -contains 'ps2n-host') -and (Test-Path $cache) -and
    (Select-String -LiteralPath $cache -Pattern '^PS2N_WIZARD:BOOL=ON$' -Quiet)) {
    $Target = @($Target) + 'ps2n-wizard' + 'ps2n-remake'
}

cmake --build $build --target $Target
exit $LASTEXITCODE
