# Builds score_trainer.exe and test_target.exe with GlistEngine's clang.
$zbin = "C:\dev\glist2\zbin\glistzbin-win64\clang64\bin"
$env:PATH = "$zbin;" + $env:PATH

Push-Location $PSScriptRoot
try {
    clang++ -std=c++17 -O1 -static score_trainer.cpp -o score_trainer.exe
    if ($LASTEXITCODE -ne 0) { throw "score_trainer build failed" }
    clang++ -std=c++17 -O0 -static test_target.cpp -o test_target.exe
    if ($LASTEXITCODE -ne 0) { throw "test_target build failed" }
    Write-Host "Built score_trainer.exe and test_target.exe"
}
finally {
    Pop-Location
}
