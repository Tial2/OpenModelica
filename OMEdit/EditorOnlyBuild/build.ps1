<#
.SYNOPSIS
Builds OMEdit with Visual Studio against an installed OpenModelica.
.PARAMETER OpenModelica
Directory of an installed OpenModelica nightly build. It is not changed.
.PARAMETER Qt
Directory of the Qt kit, for example C:\Qt\6.12.1\msvc2022_64.
.PARAMETER Output
Directory for the build and for the finished program. Use a short path.
.PARAMETER Jobs
Number of parallel compile jobs.
.PARAMETER Regenerate
Generates the interface to the compiler again. Necessary after a change in OMCompiler.
.PARAMETER Quick
Reuse the configured build and deployed runtime for OMEdit and OMPlot edits.
#>
param(
  [Parameter(Mandatory)][string]$OpenModelica,
  [Parameter(Mandatory)][string]$Qt,
  [string]$Output = "$env:SystemDrive\omedit-build",
  [int]$Jobs = [Environment]::ProcessorCount,
  [switch]$Regenerate,
  [switch]$Quick
)
$ErrorActionPreference = 'Stop'

function Invoke-Native([string]$Program, [string[]]$Arguments) {
  & $Program @Arguments
  if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}
function Get-CMakePath([string]$Path) { $Path.Replace('\', '/') }

$repo = (Resolve-Path "$PSScriptRoot\..\..").Path
$om = (Resolve-Path $OpenModelica).Path.TrimEnd('\')
$qtDir = (Resolve-Path $Qt).Path.TrimEnd('\')
$null = New-Item -ItemType Directory -Force $Output
$out = (Resolve-Path $Output).Path.TrimEnd('\')
$build = "$out\build"
$app = "$out\OpenModelica"

if ($Quick) {
  if ($Regenerate) { throw 'Use Build-OMEdit.bat -Regenerate without -Quick.' }
  foreach ($file in "$build\CMakeCache.txt", "$build\build.ninja", "$out\generated.stamp",
                     "$app\bin\OMEdit.exe", "$app\bin\OpenModelicaCompiler.dll", "$app\bin\OMPlotLib.dll") {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
      throw "Missing $file. Complete Build-OMEdit.bat first."
    }
  }
  $cache = Get-Content "$build\CMakeCache.txt" -Encoding UTF8
  $paths = @{ CMAKE_HOME_DIRECTORY = $PSScriptRoot; OMHOME = $om; CMAKE_PREFIX_PATH = $qtDir; PREPARED = $out }
  foreach ($key in $paths.Keys) {
    $value = [regex]::Escape((Get-CMakePath $paths[$key]))
    if (-not ($cache -match "^$($key):[^=]+=$value$")) {
      throw "The cached $key differs. Run Build-OMEdit.bat first."
    }
  }
}

foreach ($f in "$om\bin\OpenModelicaCompiler.dll", "$om\bin\omc_result.dll", "$om\bin\OMEdit.exe",
               "$qtDir\bin\moc.exe", "$qtDir\lib\cmake\Qt6WebEngineWidgets") {
  if (-not (Test-Path $f)) { throw "Not found: $f" }
}
foreach ($d in 'OMCompiler\3rdParty\zlib', 'OMCompiler\3rdParty\fmi-library\CMakeLists.txt', 'OMEdit\OMEditLIB\Resources\crml-diagram\*') {
  if (-not (Test-Path "$repo\$d")) { throw "A submodule is missing: $d. See step 2 in $PSScriptRoot\README.md" }
}

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) { throw 'Visual Studio 2022 or its Build Tools are missing.' }
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'The workload "Desktop development with C++" is missing.' }
& "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation

function Invoke-EditorBuild {
  Invoke-Native cmake @('--build', $build, '--target', 'OMEdit', '--parallel', "$Jobs")
  if (-not $Quick) {
    Write-Host '== 4/4 Put the new OMEdit into a copy of OpenModelica'
    robocopy $om $app /E /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "robocopy failed with exit code $LASTEXITCODE" }
  }
  Copy-Item "$build\bin\OMEdit.exe", "$build\bin\OMPlotLib.dll" "$app\bin" -Force
  $global:LASTEXITCODE = 0
  Write-Host "Done. Start $app\bin\OMEdit.exe"
}

if ($Quick) {
  Write-Host '== Rebuild OMEdit using the existing Ninja configuration'
  Invoke-EditorBuild
  return
}

if (-not (Get-Command rustup -ErrorAction SilentlyContinue)) { throw 'rustup is missing. Get it from https://rustup.rs' }
$rs = "$repo\OMCompiler\Compiler\OpenModelica.rs"
$toolchain = [regex]::Match((Get-Content "$rs\rust-toolchain.toml" -Raw), '(?m)^channel\s*=\s*"([^"]+)"').Groups[1].Value
if (-not ((rustup toolchain list) -match "^$toolchain")) {
  Invoke-Native rustup @('toolchain', 'install', $toolchain, '--profile', 'minimal')
}
$env:RUSTUP_TOOLCHAIN = $toolchain

$work = "$out\sources"
$api = "$out\scripting-api-qt"
$libs = "$out\implibs"
$tools = "$out\rust-tools"
$null = New-Item -ItemType Directory -Force $work, $api, $libs, "$work\Compiler\Script"

if ($Regenerate -or -not (Test-Path "$out\generated.stamp")) {
Write-Host '== 1/4 Generate the interface to the compiler'
Invoke-Native cmake @("-DREPO=$(Get-CMakePath $repo)", "-DWORK=$(Get-CMakePath $work)", '-P', "$PSScriptRoot\prepare-sources.cmake")
Push-Location "$work\Compiler\OpenModelica.rs"
try {
  $env:CARGO_TARGET_DIR = $tools
  Invoke-Native cargo @('build', '--release', '-p', 'openmodelica_scripting_api_gen')
  Invoke-Native "$tools\release\scripting_api_gen.exe" @("$(Get-CMakePath $repo)/OMCompiler/Compiler/NFFrontEnd/NFModelicaBuiltin.mo", "$(Get-CMakePath $work)/Compiler/Script/OpenModelicaScriptingAPI.mo")
  Invoke-Native cargo @('build', '--release', '-p', 'mmtorust')
  $env:OMC_SCRIPTING_API_QT_OUT = Get-CMakePath $api
  $env:MMTORUST_RUSTFMT = 'off'
  Invoke-Native "$tools\release\mmtorust.exe" @('--sources', "$work\sources.txt")
} finally {
  Remove-Item Env:CARGO_TARGET_DIR, Env:OMC_SCRIPTING_API_QT_OUT -ErrorAction SilentlyContinue
  Pop-Location
}
Push-Location "$repo\OMCompiler\Compiler\runtime\rust"
try {
  Invoke-Native cargo @('build', '--release', '--locked', '--target-dir', "$out\rust-omcruntime")
} finally { Pop-Location }
$null = New-Item -ItemType File -Force "$out\generated.stamp"
} else { Write-Host '== 1/4 The interface to the compiler is already there' }

Write-Host '== 2/4 Make import libraries for the installed DLLs'
foreach ($n in 'OpenModelicaCompiler', 'omc_result') {
  $names = & dumpbin /nologo /exports "$om\bin\$n.dll" | ForEach-Object {
    if ($_ -match '^\s+\d+\s+[0-9A-F]+\s+[0-9A-F]{8}\s+(\S+)') { $matches[1] }
  }
  if (-not $names) { throw "No exports in $n.dll" }
  [IO.File]::WriteAllLines("$libs\$n.def", [string[]](@("LIBRARY $n.dll", 'EXPORTS') + $names))
  Invoke-Native lib @('/nologo', '/machine:x64', "/def:$libs\$n.def", "/out:$libs\$n.lib")
}

Write-Host '== 3/4 Compile OMEdit'
Invoke-Native cmake @('-S', $PSScriptRoot, '-B', $build, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
  '-DCMAKE_C_COMPILER=cl', '-DCMAKE_CXX_COMPILER=cl', "-DCMAKE_PREFIX_PATH=$(Get-CMakePath $qtDir)",
  "-DOMHOME=$(Get-CMakePath $om)", "-DPREPARED=$(Get-CMakePath $out)")
Invoke-EditorBuild
