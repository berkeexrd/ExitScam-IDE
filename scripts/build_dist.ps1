Write-Host "[*] Starting Build and Packaging Process..." -ForegroundColor Cyan

$ProjectRoot = Split-Path -Parent $PSScriptRoot
Set-Location $ProjectRoot
Write-Host "[ ] Project Root: $ProjectRoot" -ForegroundColor Gray

$PackageName = "ExitScamIDE_Package"
$BuildDir = "build_release"
$DistDir = "$PackageName"

if (Test-Path $DistDir) { Remove-Item -Recurse -Force $DistDir }
New-Item -ItemType Directory -Path $DistDir
New-Item -ItemType Directory -Path "$DistDir/resources"

Write-Host "[!] Compiling in Release Mode..." -ForegroundColor Yellow
if (!(Test-Path $BuildDir)) { New-Item -ItemType Directory -Path $BuildDir }
Set-Location $BuildDir
if (Test-Path "CMakeCache.txt") { Remove-Item "CMakeCache.txt" -Force }
$vcpkgToolchain = Join-Path $ProjectRoot "libs/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake "-DCMAKE_BUILD_TYPE=Release" "-DCMAKE_TOOLCHAIN_FILE=$vcpkgToolchain" ..
cmake --build . --config Release --parallel
Set-Location ..

$ExePath = "build_release/Release/ModernAI-IDE.exe"
if (Test-Path $ExePath) {
    Copy-Item $ExePath -Destination $DistDir
    Write-Host "[+] Executable copied." -ForegroundColor Green
} else {
    Write-Error "[-] Could not find ModernAI-IDE.exe! Build might have failed."
    exit 1
}

Write-Host "[!] Copying resources and branding..." -ForegroundColor Yellow
Copy-Item -Recurse resources/* -Destination "$DistDir/resources"

New-Item -ItemType Directory -Path "$DistDir/src/ui" -Force
Copy-Item "src/ui/logo.png" -Destination "$DistDir/src/ui/logo.png"

Copy-Item "DOCUMENTATION.md" -Destination $DistDir
Copy-Item "PACKAGE_GUIDE.md" -Destination $DistDir

Write-Host "[!] Gathering dependencies..." -ForegroundColor Yellow
$Dlls = Get-ChildItem "build_release/Release/*.dll"
foreach ($Dll in $Dlls) {
    Copy-Item $Dll.FullName -Destination $DistDir
    Write-Host "    + Attached: $($Dll.Name)" -ForegroundColor Gray
}

Write-Host "`n-----------------------------------------------------------"
Write-Host "[V] SUCCESS! Your distributable package is ready in: $DistDir" -ForegroundColor Green
Write-Host "-----------------------------------------------------------"
Write-Host "Next step: ZIP the '$DistDir' folder and send it to your users!"