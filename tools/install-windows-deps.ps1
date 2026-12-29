# Installs or checks the dependencies needed to build (and optionally test) GRIDLOCK '02 on Windows.
# Windows does not run scripts by default. This runs it once, without changing that:
#   powershell -ExecutionPolicy Bypass -File tools\install-windows-deps.ps1
# Usage:
#   .\tools\install-windows-deps.ps1                 # check/install LLVM, VS Build Tools and SDL 3
#   .\tools\install-windows-deps.ps1 -CheckOnly      # report what is installed without changing anything
#   .\tools\install-windows-deps.ps1 -SkipToolchain  # only fetch/verify SDL 3
#   .\tools\install-windows-deps.ps1 -WithTestDeps   # also check/install Git for Windows and Python 3

param(
  [switch]$CheckOnly,
  [switch]$SkipToolchain,
  [switch]$WithTestDeps
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$sdlVersion = "3.4.22"
$sdlSha256 = "8E2ABF2C6A0D91593B1CC9AF6DA5368F916DA7FC8DEFAE1BB1921247BA30954B"
$sdlUrl = "https://github.com/libsdl-org/SDL/releases/download/release-$sdlVersion/SDL3-devel-$sdlVersion-VC.zip"
$sdlRoot = Join-Path $repoRoot "build\sdl3"
$sdlDir = Join-Path $sdlRoot "SDL3-$sdlVersion"

$hasWinget = [bool](Get-Command winget -ErrorAction SilentlyContinue)
$missing = New-Object System.Collections.Generic.List[string]
$results = New-Object System.Collections.Generic.List[object]
$clangOffPath = $null

function Add-Result {
  param([string]$Name, [string]$Status, [string]$Detail)
  $results.Add([pscustomobject]@{ Dependency = $Name; Status = $Status; Detail = $Detail })
}

function Install-WingetPackage {
  param([string]$Id, [string[]]$ExtraArgs = @())
  if (-not $hasWinget) {
    return $false
  }
  $args = @("install", "--id", $Id, "-e", "--accept-package-agreements", "--accept-source-agreements") + $ExtraArgs
  & winget @args | Out-Host  # what it says must be seen, and not become part of what this returns
  if ($LASTEXITCODE -ne 0) {
    throw "winget failed to install $Id (exit code $LASTEXITCODE)"
  }
  return $true
}

function Find-Clang {
  $cmd = Get-Command clang++ -ErrorAction SilentlyContinue
  if ($cmd) { return $cmd.Source }
  $default = "C:\Program Files\LLVM\bin\clang++.exe"
  if (Test-Path $default) { return $default }
  return $null
}

# Whether a new shell will find clang++: an installer changes the saved PATH, not that of this shell.
function Test-ClangOnSavedPath {
  foreach ($scope in @("Machine", "User")) {
    $saved = [Environment]::GetEnvironmentVariable("Path", $scope)
    if (-not $saved) { continue }
    foreach ($dir in $saved.Split(";")) {
      $dir = [Environment]::ExpandEnvironmentVariables($dir.Trim().Trim('"'))
      if ($dir -and (Test-Path -LiteralPath ($dir.TrimEnd("\") + "\clang++.exe"))) { return $true }
    }
  }
  return $false
}

function Add-ClangResult {
  param([string]$Path, [string]$Status)
  if (-not $CheckOnly) {
    $clangDir = Split-Path -Parent $Path
    if (-not (Test-ClangOnSavedPath)) {
      # Keep the user's existing entries intact; machine PATH does not need administrator changes.
      $userPath = [Environment]::GetEnvironmentVariable("Path", "User")
      $separator = if ($userPath -and -not $userPath.EndsWith(";")) { ";" } else { "" }
      [Environment]::SetEnvironmentVariable("Path", "$userPath$separator$clangDir", "User")
      Write-Host "Added $clangDir to your user PATH. Open a new terminal to use it outside this script."
    }
    # Installers and saved PATH updates cannot change an already running process.
    if (-not (Get-Command clang++ -ErrorAction SilentlyContinue)) {
      $env:Path += ";$clangDir"
    }
  }
  if (Get-Command clang++ -ErrorAction SilentlyContinue) {
    Add-Result "LLVM Clang (clang++)" $Status $Path
  } elseif (Test-ClangOnSavedPath) {
    Add-Result "LLVM Clang (clang++)" $Status "$Path (open a new shell to use it)"
  } else {
    $script:clangOffPath = Split-Path -Parent $Path
    Add-Result "LLVM Clang (clang++)" "NOT ON PATH" $Path
  }
}

function Find-VsBuildTools {
  if (-not ${env:ProgramFiles(x86)}) { return $null }
  $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
  if (-not (Test-Path $vswhere)) { return $null }
  $path = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
  if ($LASTEXITCODE -eq 0 -and -not [string]::IsNullOrWhiteSpace($path)) {
    return $path.Trim()
  }
  return $null
}

function Test-SdlPresent {
  return (Test-Path (Join-Path $sdlDir "include\SDL3\SDL.h")) -and (Test-Path (Join-Path $sdlDir "lib\x64\SDL3.lib"))
}

function Find-GitBash {
  foreach ($candidate in @("C:\Program Files\Git\bin\bash.exe", "C:\Program Files (x86)\Git\bin\bash.exe")) {
    if (Test-Path $candidate) { return $candidate }
  }
  return $null
}

function Find-Python3 {
  $cmd = Get-Command python -ErrorAction SilentlyContinue
  if (-not $cmd) { return $null }
  $source = $cmd.Source
  if ($source -match "\\Microsoft\\WindowsApps\\python\.exe$") { return $null }
  try {
    $out = & $source --version 2>&1
    if ($LASTEXITCODE -eq 0 -and "$out" -match "^Python 3\.") {
      return "$source ($($out.Trim()))"
    }
  } catch {
    return $null
  }
  return $null
}

# 1. LLVM / Clang
if (-not $SkipToolchain) {
  $clangPath = Find-Clang
  if ($clangPath) {
    Add-ClangResult $clangPath "OK"
  } elseif ($CheckOnly) {
    $missing.Add("LLVM Clang (clang++)")
    Add-Result "LLVM Clang (clang++)" "MISSING" "Install from https://releases.llvm.org or winget id LLVM.LLVM"
  } else {
    Write-Host "Installing LLVM (clang++)..."
    if (Install-WingetPackage "LLVM.LLVM") {
      $clangPath = Find-Clang
      if ($clangPath) {
        Add-ClangResult $clangPath "INSTALLED"
      } else {
        Add-Result "LLVM Clang (clang++)" "INSTALLED" "Restart your shell to pick up clang++ on PATH"
      }
    } else {
      $missing.Add("LLVM Clang (clang++)")
      Add-Result "LLVM Clang (clang++)" "MISSING" "winget not found; install from https://releases.llvm.org"
    }
  }

  # 2. Visual Studio C++ Build Tools (2019+) with Windows SDK
  $vsPath = Find-VsBuildTools
  if ($vsPath) {
    Add-Result "VS C++ Build Tools" "OK" $vsPath
  } elseif ($CheckOnly) {
    $missing.Add("VS C++ Build Tools")
    Add-Result "VS C++ Build Tools" "MISSING" "Install Visual Studio 2019+ C++ Build Tools with Windows SDK"
  } else {
    Write-Host "Installing Visual Studio 2022 Build Tools (C++ workload + Windows SDK)..."
    $override = "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
    if (Install-WingetPackage "Microsoft.VisualStudio.2022.BuildTools" @("--override", $override)) {
      $vsPath = Find-VsBuildTools
      if ($vsPath) {
        Add-Result "VS C++ Build Tools" "INSTALLED" $vsPath
      } else {
        Add-Result "VS C++ Build Tools" "INSTALLED" "Installed; verify C++ workload and Windows SDK if build fails"
      }
    } else {
      $missing.Add("VS C++ Build Tools")
      Add-Result "VS C++ Build Tools" "MISSING" "winget not found; install VS 2019+ C++ Build Tools with Windows SDK"
    }
  }
} else {
  Add-Result "LLVM Clang (clang++)" "SKIPPED" "-SkipToolchain specified"
  Add-Result "VS C++ Build Tools" "SKIPPED" "-SkipToolchain specified"
}

# 3. SDL 3.4.22 (VC development zip)
if (Test-SdlPresent) {
  Add-Result "SDL $sdlVersion (VC x64)" "OK" $sdlDir
} elseif ($CheckOnly) {
  $missing.Add("SDL $sdlVersion (VC x64)")
  Add-Result "SDL $sdlVersion (VC x64)" "MISSING" "Expected at $sdlDir"
} else {
  Write-Host "Downloading SDL $sdlVersion from $sdlUrl..."
  New-Item -ItemType Directory -Path $sdlRoot -Force | Out-Null
  $tmpZip = Join-Path ([IO.Path]::GetTempPath()) ("gridlock-sdl3-" + [guid]::NewGuid().ToString("N") + ".zip")
  try {
    Invoke-WebRequest -Uri $sdlUrl -OutFile $tmpZip -UseBasicParsing
    $hash = (Get-FileHash -Path $tmpZip -Algorithm SHA256).Hash
    if ($hash -ne $sdlSha256) {
      throw "SHA-256 mismatch for SDL $sdlVersion zip: expected $sdlSha256, got $hash"
    }
    Expand-Archive -Path $tmpZip -DestinationPath $sdlRoot -Force
    if (-not (Test-SdlPresent)) {
      throw "SDL archive unpacked, but expected files were not found in $sdlDir"
    }
    Add-Result "SDL $sdlVersion (VC x64)" "INSTALLED" $sdlDir
  } finally {
    if (Test-Path $tmpZip) { Remove-Item $tmpZip -Force }
  }
}

# 4. Optional test dependencies (Git for Windows & Python 3)
if ($WithTestDeps) {
  $gitBash = Find-GitBash
  if ($gitBash) {
    Add-Result "Git for Windows (Bash)" "OK" $gitBash
  } elseif ($CheckOnly) {
    $missing.Add("Git for Windows (Bash)")
    Add-Result "Git for Windows (Bash)" "MISSING" "Required for tests/run.sh and tests/net.sh (winget id Git.Git)"
  } else {
    Write-Host "Installing Git for Windows..."
    if (Install-WingetPackage "Git.Git") {
      Add-Result "Git for Windows (Bash)" "INSTALLED" (Find-GitBash)
    } else {
      $missing.Add("Git for Windows (Bash)")
      Add-Result "Git for Windows (Bash)" "MISSING" "winget not found; install from https://git-scm.com/download/win"
    }
  }

  $pyInfo = Find-Python3
  if ($pyInfo) {
    Add-Result "Python 3" "OK" $pyInfo
  } elseif ($CheckOnly) {
    $missing.Add("Python 3")
    Add-Result "Python 3" "MISSING" "Required for test scripts (winget id Python.Python.3.12)"
  } else {
    Write-Host "Installing Python 3.12..."
    if (Install-WingetPackage "Python.Python.3.12") {
      $pyInfo = Find-Python3
      Add-Result "Python 3" "INSTALLED" ($(if ($pyInfo) { $pyInfo } else { "Restart your shell to pick up python on PATH" }))
    } else {
      $missing.Add("Python 3")
      Add-Result "Python 3" "MISSING" "winget not found; install from https://www.python.org/downloads/windows/"
    }
  }
}

$results | Format-Table -AutoSize

if ($clangOffPath) {
  Write-Host "clang++ is installed but not on PATH, so the build command will not find it."
  Write-Host "For this shell only, run:"
  Write-Host "  `$env:Path += ';$clangOffPath'"
  Write-Host "To keep it, add that folder to Path under 'Edit environment variables for your account'."
}
if ($missing.Count -gt 0) {
  Write-Host ("Missing dependencies: " + ($missing -join ", "))
}
if ($clangOffPath -or $missing.Count -gt 0) {
  exit 1
}
