# Prüft die Mausbedienung ohne Knöpfe: Klick nimmt heraus, Klick legt zurück, gedrückt halten und ziehen dreht nur.
# Schickt dem Fenster Nachrichten (ohne Fokus) und liest regal.log. Aufruf aus dem Repo: pwsh tools/test_klick.ps1
$ErrorActionPreference = 'Stop'
Add-Type @'
using System; using System.Runtime.InteropServices;
public static class W { [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l); }
'@
$build = Join-Path $PSScriptRoot '..\build'
$log = Join-Path $build 'regal.log'
$p = Start-Process -FilePath (Join-Path $build 'regal.exe') -WorkingDirectory $build -PassThru `
    -ArgumentList '--window 1600x900 --desktop fixture\desktop --boxes ..\indexer\out\boxes --select "Max Payne" --nostart'
$deadline = (Get-Date).AddSeconds(10)
while ($p.MainWindowHandle -eq 0 -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 100; $p.Refresh() }
Start-Sleep -Milliseconds 800
$h = $p.MainWindowHandle
function Send($m, $x, $y) { [void][W]::PostMessage($h, $m, [IntPtr]1, [IntPtr](($y -shl 16) -bor $x)); Start-Sleep -Milliseconds 60 }
Send 0x201 800 414; Send 0x202 800 414                     # Klick: heraus
Start-Sleep -Milliseconds 700
Send 0x201 800 450; Send 0x200 860 450; Send 0x200 950 450; Send 0x202 950 450   # ziehen: nur drehen
Start-Sleep -Milliseconds 300
Send 0x201 800 450; Send 0x202 800 450                     # Klick: zurück
Start-Sleep -Milliseconds 300
$p.Kill(); [void]$p.WaitForExit(3000)
$events = @(Select-String -Path $log -Pattern '^box ' | ForEach-Object { $_.Line })
if (($events -join ',') -eq 'box heraus,box zurück') { 'test_klick ok'; exit 0 }
"FAIL test_klick: $($events -join ',') (erwartet: box heraus,box zurück)"; exit 1
