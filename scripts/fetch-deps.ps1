# Downloads the pinned C++ dependencies into third_party/ and verifies their SHA-256.
# Safe to re-run: anything already in place is skipped.
#   powershell -ExecutionPolicy Bypass -File scripts/fetch-deps.ps1
$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"  # Invoke-WebRequest is very slow with the progress bar

$root = Resolve-Path "$PSScriptRoot\.."
$tp = Join-Path $root "third_party"
$dl = Join-Path $tp "dl"
New-Item -ItemType Directory -Force $dl | Out-Null

$deps = @(
    @{ Name = "opencv-4.10.0-windows.exe"
       Url = "https://github.com/opencv/opencv/releases/download/4.10.0/opencv-4.10.0-windows.exe"
       Sha256 = "bff38466091c313dac21a0b73eea8278316a89c1d434c6f0b10697e087670168"
       Check = "opencv\build\x64\vc16\lib\opencv_world4100.lib" },
    @{ Name = "onnxruntime-win-x64-1.20.1.zip"
       Url = "https://github.com/microsoft/onnxruntime/releases/download/v1.20.1/onnxruntime-win-x64-1.20.1.zip"
       Sha256 = "78d447051e48bd2e1e778bba378bec4ece11191c9e538cf7b2c4a4565e8f5581"
       Check = "onnxruntime-win-x64-1.20.1\lib\onnxruntime.dll" }
)

$sevenZip = (Get-Command 7z -ErrorAction SilentlyContinue).Source
if (-not $sevenZip -and (Test-Path "$env:ProgramFiles\7-Zip\7z.exe")) { $sevenZip = "$env:ProgramFiles\7-Zip\7z.exe" }

foreach ($d in $deps) {
    if (Test-Path (Join-Path $tp $d.Check)) { Write-Host "ok        $($d.Name)"; continue }

    $file = Join-Path $dl $d.Name
    if (-not (Test-Path $file)) {
        Write-Host "download  $($d.Name)"
        Invoke-WebRequest $d.Url -OutFile $file
    }
    $hash = (Get-FileHash $file -Algorithm SHA256).Hash.ToLower()
    if ($hash -ne $d.Sha256) {
        Remove-Item $file
        throw "SHA-256 mismatch for $($d.Name): expected $($d.Sha256), got $hash"
    }

    Write-Host "extract   $($d.Name)"
    if ($d.Name -like "opencv-*.exe") {
        # The OpenCV installer is an unsigned 7-Zip self-extractor: unpack it as an archive
        # instead of running it, and take only what the build needs.
        if (-not $sevenZip) { throw "7-Zip is required to unpack OpenCV (winget install 7zip.7zip)" }
        & $sevenZip x $file "-o$tp" -y "opencv/build/x64/vc16/*" "opencv/build/include/*" `
            "opencv/build/OpenCVConfig*.cmake" "opencv/build/LICENSE" | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "7-Zip failed on $($d.Name)" }
    } else {
        Expand-Archive $file -DestinationPath $tp -Force
    }
    if (-not (Test-Path (Join-Path $tp $d.Check))) { throw "$($d.Name): $($d.Check) missing after extract" }
}
Write-Host "dependencies ready in $tp"
