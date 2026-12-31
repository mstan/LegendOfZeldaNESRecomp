<# Create local Zelda cycle preview archive with modern Mods. No publishing.
   powershell -File tools\make_release.ps1 -Rom "F:\ROMs\Legend of Zelda.NES"
   powershell -File tools\make_release.ps1 -SkipBuild
   The engine packager builds the optimized release profile and refuses to
   package any other tree (nesrecomp/runner/cyc/PROJECTS.md, Release commands).
#>
param([string]$Rom, [string]$USARev1Rom, [switch]$SkipBuild, [string]$BuildDirectory, [string]$OutputDirectory,
      [ValidateSet('', 'MinGW', 'MSVC')][string]$Toolchain = '')
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$build = if ($BuildDirectory) { [IO.Path]::GetFullPath($BuildDirectory) } else { Join-Path $root 'build-cycle' }
$out = if ($OutputDirectory) { [IO.Path]::GetFullPath($OutputDirectory) } else { Join-Path $root 'release' }
$cachePath = Join-Path $build 'CMakeCache.txt'
function Get-CacheValue([string]$Name) {
    $cache = if (Test-Path -LiteralPath $cachePath) { Get-Content -LiteralPath $cachePath -Raw } else { '' }
    $match = [regex]::Match($cache, '(?m)^' + [regex]::Escape($Name) + ':[^=]+=(.*)\r?$')
    if ($match.Success) { return $match.Groups[1].Value.TrimEnd("`r") }
    return ''
}
function Invoke-HiddenBuild([string]$Executable, [string[]]$ToolArguments) {
    $quoted = foreach ($value in $ToolArguments) {
        $escaped = [regex]::Replace($value, '(\\*)"', '$1$1\"')
        $escaped = [regex]::Replace($escaped, '(\\+)$', '$1$1')
        '"' + $escaped + '"'
    }
    $info = New-Object Diagnostics.ProcessStartInfo
    $info.FileName = $Executable
    $info.Arguments = $quoted -join ' '
    $info.WorkingDirectory = $root
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.WindowStyle = [Diagnostics.ProcessWindowStyle]::Hidden
    $info.RedirectStandardOutput = $true
    $info.RedirectStandardError = $true
    $process = New-Object Diagnostics.Process
    $process.StartInfo = $info
    try {
        $null = $process.Start()
        $stdout = $process.StandardOutput.ReadToEndAsync()
        $stderr = $process.StandardError.ReadToEndAsync()
        $process.WaitForExit()
        Write-Output $stdout.GetAwaiter().GetResult()
        Write-Output $stderr.GetAwaiter().GetResult()
        if ($process.ExitCode -ne 0) { throw "$Executable failed ($($process.ExitCode))" }
    } finally { $process.Dispose() }
}
if (-not $SkipBuild) {
    if (-not $Rom) { $Rom = Get-CacheValue 'NESRECOMP_ROM' }
    if (-not $Rom -or -not (Test-Path -LiteralPath $Rom -PathType Leaf)) { throw 'Supply a verified USA PRG0 ROM with -Rom.' }
    $Rom = (Resolve-Path -LiteralPath $Rom).Path
}
New-Item -ItemType Directory -Force -Path $out | Out-Null
$target='LegendOfZeldaNESRecomp'
$framework=Get-CacheValue 'NESRECOMP_ROOT'
if (-not $framework) { $framework=Join-Path $root 'nesrecomp' }
$ui=Get-CacheValue 'NESRECOMP_RECOMP_UI'
# Split symbols: MSVC writes a PDB; GCC builds carry -g (ZELDA_RELEASE_SYMBOLS),
# split here into a .debug file and stripped from the packaged program.
$symbols=@{ File = ''; Split = $false; ObjCopy = '' }
        $readme = @'
The Legend of Zelda - USA/NTSC cycle preview

v1.12.10 lets Zelda Remastered HD start with a compatible ROM header on the
original USA PRG0 game. Keep your original ROM and Remastered v1.3 ZIP.
The HD pack still requires PRG0.

v1.12.9 fixes the HD pack: the seventh Triforce piece, the file select after
saving in a dungeon, stairs while the screen scrolls, and shut doors while
the game is paused.

v1.12.8 fixes the HD pack: dropped and fairy hearts, Link's shield, cave
doorways, bomb flashes and the way into the Manhandla room.

v1.12.7 adds a Save menu button for one player: F9, or click both sticks.
It opens the game's Continue / Save / Retry menu. The HD pack draws hearts,
the map marker, dungeon walls and screen scrolling correctly, and the game
starts with a controller connected while the pack loads.

v1.12.6 adds Camera options under Seamless Overworld. Zoom with the right
stick up/down, = and - or the wheel. Reset with a left flick, 0 or middle
click. Wheel up zooms in. Enable Invert zoom controls for the old direction.

v1.12.4 adds original-ZIP HD import with optional replacement music/effects
and corrects overlapping backgrounds during vertical room transitions.

v1.12.1 fixes Player 1 keyboard remaps entered in the launcher.
They are now saved in the active game settings and used during gameplay.

v1.12.0 adds Stopwatch scope under Seamless Overworld's Gameplay options:
Entire map (the existing default), Current viewport, or Current room.
Viewport and room are captured at pickup and stay fixed when moving,
zooming or resizing. Another clock captures a new area; save states retain it.
Fresh profiles enable Seamless Overworld for adaptive widescreen by default.
Existing explicit display/mod choices, native saves and settings are preserved.

v1.11.0 adds resident GPU rendering for Zelda Remastered HD. Graphics > HD
resolution selects Pack resolution or 1x, 2x, 4x, 8x and 16x; 32x and 64x are
experimental. The qualified RTX 3080 Ti gameplay interval reached 93.24-108.30
FPS at true 16x (4096x3840), with no GPU fallback. Portable CPU rendering uses
the pack's authored resolution when the GPU backend is unavailable. Stock
and voxel views retain their existing renderers. See docs/RELEASE_NOTES.md.

v1.10.1 fixes save-state loading after switching from voxel views to stock or
Seamless Overworld. Disabled voxel camera settings no longer block a load.
Active voxel states still require the matching voxel mode and camera preset.

v1.10.0 adds Seamless Overworld (Experimental), first in Mods under Camera.
Enable it before PLAY for a continuous camera, neighboring terrain and live
actors, adaptive Fit to screen and connected dungeon rooms. Mouse wheel changes
pixel zoom; F4 shows the whole map. It is bundled; fresh profiles enable it.
Caves, stairs and maze puzzles preserve their original portal routing.
Local play only; cross-room enemy/projectile interactions remain incomplete,
whole-map simulation is slower, and broader full-game coverage remains open.
README.md includes real overworld, dungeon and whole-map pictures.

Supply your original USA ROM. A source build can include both retail revisions
as separate compiled programs. Legacy accepted images without their own program
use the counted interpreter. Available Mods depend on the selected image.

Use the original USA PRG0 ROM. In Mods, enable Zelda Remastered HD, choose
Select file, and select your original Zelda Remastered v1.3 ZIP download.
The application validates and imports it automatically; no manual extraction
or modified cartridge file is needed. Creator notices remain with the import.
Replacement music and sound is enabled within HD; turn it off to keep the
original NES soundtrack with the artwork. Imported audio uses mono output.
This mode preserves original-cartridge gameplay and does not claim every
Remastered IPS gameplay change. The optional Select B-item cycling mod is
separate. Disable HD and restart to return to another presentation.

Arrow keys: D-pad. Z: A. X: B. Enter: Start. Backslash: Select.
Escape: menu/settings. Hold Tab: fast-forward. F7: state slots. F8: rewind.
F11: fullscreen. F12: screenshot. Gamepads and remapping are supported.
Older raw 8 KiB battery progress imports through the launcher SAVE panel.
Legacy binary save states cannot transfer to this backend. --no-save disables
battery loading and writes. Copy original progress before experimenting.

Stock's Voxel 3D and first-person packages are disabled by default and mutually
exclusive. Numpad 0 toggles the view; 8/2 pitch, 4/6 yaw, 7/9 roll, +/- zoom,
1/3 sprite scale and 5 resets the camera. First-person movement follows the
camera; the right stick looks. HD is mutually exclusive with voxel views. Disable HD in the launcher and
restart to return to stock. Save states require matching selected assets and mod options.
These builds are development previews. Read docs/CYCLE-MIGRATION.md for coverage
and existing presentation limitations.

For a startup crash: open Mods and enable Startup and Crash Diagnostics,
then click PLAY and reproduce the issue. Share the newest .log and matching
.dmp, if present, from the diagnostics folder beside the program. Disable the
mod after testing. See docs/DIAGNOSTICS.md for fallback storage and privacy details.
'@
$extra=@{
    'tools/import_hdpack.py'=(Join-Path $root 'tools/import_hdpack.py')
    'tools/package_hdpack.py'=(Join-Path $framework 'tools/package_hdpack.py')
    'hdpatch/ZeldaRemasteredReadme.txt'=(Join-Path $root 'hdpatch/ZeldaRemasteredReadme.txt')
    'licenses/Game-PERMISSIONS.md'=(Join-Path $root 'PERMISSIONS.md')
}
foreach ($doc in 'README.md','LICENSE','PERMISSIONS.md') { $extra[$doc]=Join-Path $root $doc }
foreach ($doc in 'CYCLE-MIGRATION.md','RELEASE_NOTES.md','DIAGNOSTICS.md','SEAMLESS-WORLD.md','ROM_HEADERS.md') { $extra["docs/$doc"]=Join-Path $root "docs/$doc" }
foreach ($image in 'seamless-overworld.png','seamless-dungeon.png','seamless-atlas.png','voxel-3d.webp') { $extra["docs/assets/$image"]=Join-Path $root "docs/assets/$image" }
# Runs after the packager's build (or its -SkipBuild check), on the built tree.
$stageHook={
    param($stage,$bin)
    foreach ($packageId in @('nesrecomp.developer.replay')) {
        if (-not (Test-Path -LiteralPath (Join-Path $bin "mods/packages/$packageId/1.0.0/manifest.toml"))) { throw "Missing generated framework manifest: $packageId" }
    }
    $pdb=Join-Path $bin "$target.pdb"
    if (Test-Path -LiteralPath $pdb) { $symbols.File=$pdb; return }
    $objcopy=Get-CacheValue 'CMAKE_OBJCOPY'
    $gnuSymbols=(Get-CacheValue 'ZELDA_RELEASE_SYMBOLS') -in 'ON','TRUE','1' -or
        (Get-CacheValue 'CMAKE_C_FLAGS_RELEASE') -match '(?<!\S)-g\d*(?!\S)'
    if (-not $objcopy -or -not (Test-Path -LiteralPath $objcopy) -or -not $gnuSymbols) {
        throw 'Build with matching PDBs or GNU debug information (-DZELDA_RELEASE_SYMBOLS=ON) before packaging.'
    }
    $symbols.ObjCopy=$objcopy
    $symbols.File=Join-Path $out "$target.exe.debug"
    $symbols.Split=$true
    Invoke-HiddenBuild $objcopy @('--only-keep-debug',(Join-Path $bin "$target.exe"),$symbols.File)
    $stagedExe=Join-Path $stage "$target.exe"
    Invoke-HiddenBuild $objcopy @('--strip-debug',$stagedExe)
    Invoke-HiddenBuild $objcopy @("--add-gnu-debuglink=$($symbols.File)",$stagedExe)
}
$check={param($stage)
    if (Get-ChildItem -LiteralPath $stage -File -Recurse | Where-Object Name -eq 'hires.txt') { throw 'Third-party pack data found in staging.' }
}
$packageArgs=@{
    ProjectRoot=$root; Target=$target; Title='The Legend of Zelda'; BuildDir=$build; OutputDirectory=$out
    ArchiveName="$target-USA-NTSC-cycle-mods-preview-windows-x64.zip"; ReadmeText=$readme
    AdditionalFiles=$extra; StageHook=$stageHook; ValidateStage=$check
}
if ($SkipBuild) { $packageArgs.SkipBuild=$true } else {
    $packageArgs.Rom=$Rom; $packageArgs.EngineRoot=$framework; $packageArgs.RecompUi=$ui
    $packageArgs.CMakeArgs=@('-DZELDA_RELEASE_SYMBOLS=ON')
    if ($USARev1Rom) { $packageArgs.CMakeArgs += "-DZELDA_USA_REV1_ROM=$([IO.Path]::GetFullPath($USARev1Rom))" }
    if ($Toolchain) { $packageArgs.Toolchain=$Toolchain }
}
try {
    & (Join-Path $framework 'tools/package_cycle_windows.ps1') @packageArgs
    $archive=Join-Path $out "$target-windows-x64-symbols.zip"
    if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive }
    Compress-Archive -LiteralPath $symbols.File -DestinationPath $archive
} finally {
    if ($symbols.Split -and (Test-Path -LiteralPath $symbols.File)) { Remove-Item -LiteralPath $symbols.File -ErrorAction Stop }
}
