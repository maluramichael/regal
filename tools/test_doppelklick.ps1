# Prüft: Doppelklick auf die mittlere Box startet das Spiel und Regal beendet sich.
# Schickt dem Fenster dieselbe Nachrichtenfolge wie Windows (DOWN, UP, DBLCLK, UP), ohne Fokus zu nehmen.
# Aufruf aus dem Repo: pwsh tools/test_doppelklick.ps1   (braucht build/regal.exe, build/fixture/desktop, indexer/out/boxes)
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
$pos = [IntPtr]((414 -shl 16) -bor 800)   # Mitte der mittleren Box bei 1600x900 (flow_project)
foreach ($m in 0x201, 0x202, 0x203, 0x202) { [void][W]::PostMessage($h, $m, [IntPtr]1, $pos); Start-Sleep -Milliseconds 30 }
$exited = $p.WaitForExit(5000)
if (-not $exited) { $p.Kill() }
$start = Select-String -Path $log -Pattern '^start ' -Quiet
if ($exited -and $start) { 'test_doppelklick ok'; exit 0 }
"FAIL test_doppelklick: beendet=$exited, start im Log=$start"; exit 1
