# Runs FishGuard from any folder.
# GlistEngine looks for "assets" in the current working directory,
# so we cd next to the exe before starting it.
#
# Usage:  .\run.ps1          (run)
#         .\run.ps1 -Build   (build + copy assets, then run)
param([switch]$Build)

$root  = $PSScriptRoot
$bin   = Join-Path $root "_build\Release"
$zbin  = "C:\dev\glist2\zbin\glistzbin-win64"
$env:PATH = "$zbin\clang64\bin;$zbin\CMake\bin;" + $env:PATH

Push-Location $bin
try {
    if ($Build) {
        mingw32-make -j8
        if ($LASTEXITCODE -ne 0) { throw "Build failed" }
        cmake --install . | Out-Null
    }
    & .\GlistApp.exe
}
finally {
    Pop-Location
}
