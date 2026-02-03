# Автотест для main.exe
# Запускает программу, отправляет команду R, ждёт немного дольше record-time и затем отправляет Q.

# Ensure runtime DLLs are present
powershell -NoProfile -ExecutionPolicy Bypass -File "${PSScriptRoot}\scripts\bundle_runtimes.ps1"

$exe = "E:\DataRecorder\main.exe"
$recordTime = 2 # секунды
$outFile = "E:\DataRecorder\autotest_output.txt"

$psi = New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName = $exe
$psi.Arguments = "--record-time $recordTime"
$psi.RedirectStandardInput = $true
$psi.RedirectStandardOutput = $true
$psi.RedirectStandardError = $true
$psi.UseShellExecute = $false
$psi.CreateNoWindow = $true

$proc = New-Object System.Diagnostics.Process
$msys = "C:\msys64\mingw64\bin"
if (Test-Path $msys) { $psi.EnvironmentVariables["PATH"] = $msys + ";" + $env:PATH }
$proc.StartInfo = $psi

# Буфер для захвата вывода
$global:capturedOut = ""
$global:capturedErr = ""

# Обработчики событий для асинхронного чтения
$handlerOut = [System.Diagnostics.DataReceivedEventHandler]{ param($sender,$args) if ($args.Data) { $global:capturedOut += $args.Data + "`n" } }
$handlerErr = [System.Diagnostics.DataReceivedEventHandler]{ param($sender,$args) if ($args.Data) { $global:capturedErr += $args.Data + "`n" } }

$proc.Start() | Out-Null

$stdinWriter = $proc.StandardInput

# Отправляем команду записи
$stdinWriter.WriteLine("R")
$stdinWriter.Flush()

# Ждём немного дольше чем recordTime
Start-Sleep -Seconds ($recordTime + 1)

# Запрашиваем выход
$stdinWriter.WriteLine("Q")
$stdinWriter.Flush()
$stdinWriter.Close()

# Полностью читаем stdout/stderr (блокирующе) и ждём завершения
$stdout = $proc.StandardOutput.ReadToEnd()
$stderr = $proc.StandardError.ReadToEnd()
$proc.WaitForExit()

# Также читаем вспомогательный отладочный лог программы для подтверждения
$dbgFile = "E:\DataRecorder\autotest_debug.txt"
$dbg = ""
if (Test-Path $dbgFile) { $dbg = Get-Content $dbgFile -Raw }

Set-Content -Path $outFile -Value ("STDOUT:`n" + $stdout + "`nSTDERR:`n" + $stderr + "`nDEBUG:`n" + $dbg)

if ($stdout -match "RECORD_ENDED" -or $stdout -match "RECORD_STOPPED" -or $dbg -match "ended") {
    Write-Host "AUTOTEST: PASS"
} else {
    Write-Host "AUTOTEST: FAIL"
}

Write-Host "Output saved to $outFile"