# Kill main.exe using PID file if present, otherwise kill by process name
# Usage: run from repo (cwd = project root) or anywhere - the script will try both locations
$repoRoot = Split-Path -Parent $MyInvocation.MyCommand.Definition | Resolve-Path -ErrorAction SilentlyContinue
$cwdPid = Join-Path (Get-Location) 'main.pid'
$scriptPid = if ($repoRoot) { Join-Path $repoRoot '..\main.pid' | Resolve-Path -ErrorAction SilentlyContinue } else { $null }

$pidFile = $null
if (Test-Path $cwdPid) { $pidFile = $cwdPid } elseif ($scriptPid) { $pidFile = $scriptPid } 

if ($pidFile -and (Test-Path $pidFile)) {
    $pid = Get-Content $pidFile -ErrorAction SilentlyContinue
    if ($pid -and (Get-Process -Id $pid -ErrorAction SilentlyContinue)) {
        Write-Host "Stopping process id $pid from PID file $pidFile"
        Stop-Process -Id $pid -Force -ErrorAction SilentlyContinue
        Start-Sleep -Milliseconds 200
    }
    Write-Host "Removing PID file $pidFile"
    Remove-Item $pidFile -ErrorAction SilentlyContinue
} else {
    if (Get-Process -Name main -ErrorAction SilentlyContinue) {
        Write-Host "No PID file found; stopping process(es) named 'main'"
        Get-Process -Name main -ErrorAction SilentlyContinue | ForEach-Object { Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue }
    } else {
        Write-Host "No running 'main' processes detected."
    }
}
