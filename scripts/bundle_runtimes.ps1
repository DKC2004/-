# Copy MSYS2 mingw-w64 runtime DLLs next to the built executable so it can run outside MSYS2 shell
$candidates = @('C:\msys64\mingw64\bin','C:\msys64\msys64\mingw64\bin')
$msys = $null
foreach ($c in $candidates) { if (Test-Path $c) { $msys = $c; break } }
if (-not $msys) { Write-Host "MSYS2 mingw64 bin not found in expected locations"; exit 0 }
$dst = Split-Path -Parent $MyInvocation.MyCommand.Path | Resolve-Path | ForEach-Object { $_.ProviderPath }
$dst = Join-Path $dst '..' | Resolve-Path | ForEach-Object { $_.ProviderPath }
$files = @('libgcc_s_seh-1.dll','libstdc++-6.dll','libwinpthread-1.dll')
foreach ($f in $files) {
    $src = Join-Path $msys $f
    if (Test-Path $src) {
        Copy-Item $src -Destination $dst -Force
        Write-Host "Copied $src -> $dst"
    } else {
        Write-Host "Not found: $src"
    }
}
