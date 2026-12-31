$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes

$dir = (Get-Content (Join-Path $env:RUNNER_TEMP 'fr_dir.txt') -Raw).Trim()
$exe = Join-Path $dir 'screenshotreader.exe'
$root = Join-Path $env:GITHUB_WORKSPACE 'test_out'
$outDir = Join-Path $root 'ssr'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

Add-Type -TypeDefinition @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class SSR32 {
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder sb, int max);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder sb, int max);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int ht, bool repaint);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint d, UIntPtr e);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
  public static IntPtr[] TopWindows(uint pid) {
    List<IntPtr> list = new List<IntPtr>();
    EnumWindows(delegate(IntPtr h, IntPtr l) { uint p; GetWindowThreadProcessId(h, out p); if (p == pid) list.Add(h); return true; }, IntPtr.Zero);
    return list.ToArray();
  }
  public static string Text(IntPtr h) { StringBuilder sb = new StringBuilder(1024); GetWindowText(h, sb, 1024); return sb.ToString(); }
  public static string Cls(IntPtr h) { StringBuilder sb = new StringBuilder(256); GetClassName(h, sb, 256); return sb.ToString(); }
  public static bool Vis(IntPtr h) { return IsWindowVisible(h); }
  public static int[] Rect(IntPtr h) { RECT r; GetWindowRect(h, out r); return new int[] { r.Left, r.Top, r.Right, r.Bottom }; }
  public static void Click(int x, int y) {
    SetCursorPos(x, y); System.Threading.Thread.Sleep(200);
    mouse_event(0x0002, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(70);
    mouse_event(0x0004, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(150);
  }
  public static void Drag(int x1, int y1, int x2, int y2) {
    SetCursorPos(x1, y1); System.Threading.Thread.Sleep(200);
    mouse_event(0x0002, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(120);
    for (int i = 1; i <= 20; i++) {
      int x = x1 + (x2 - x1) * i / 20; int y = y1 + (y2 - y1) * i / 20;
      SetCursorPos(x, y); System.Threading.Thread.Sleep(30);
    }
    System.Threading.Thread.Sleep(200); mouse_event(0x0004, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(400);
  }
  public static void DoubleClick(int x, int y) {
    SetCursorPos(x, y); System.Threading.Thread.Sleep(200);
    for (int i = 0; i < 2; i++) { mouse_event(0x0002, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(60); mouse_event(0x0004, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(80); }
  }
}
"@

function SaveScreen($path) {
  try {
    $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
    $bm = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bm); $g.CopyFromScreen($b.Left, $b.Top, 0, 0, $bm.Size); $g.Dispose()
    $bm.Save($path, [System.Drawing.Imaging.ImageFormat]::Png); $bm.Dispose()
  } catch { Write-Host "SSR_SHOT_ERR $($_.Exception.Message)" }
}

Get-Process -Name screenshotreader -ErrorAction SilentlyContinue | ForEach-Object { try { $_.Kill() } catch {} }
Start-Sleep -Milliseconds 500

$form = New-Object System.Windows.Forms.Form
$form.FormBorderStyle = 'None'
$form.StartPosition = 'Manual'
$form.Location = New-Object System.Drawing.Point(100, 140)
$form.Size = New-Object System.Drawing.Size(840, 220)
$form.TopMost = $true
$form.BackColor = [System.Drawing.Color]::White
$lbl = New-Object System.Windows.Forms.Label
$lbl.Text = 'SCREENSHOT READER TEST 2026-12-31'
$lbl.Font = New-Object System.Drawing.Font('Arial', 28, [System.Drawing.FontStyle]::Bold)
$lbl.ForeColor = [System.Drawing.Color]::Black
$lbl.TextAlign = 'MiddleCenter'
$lbl.Dock = 'Fill'
$form.Controls.Add($lbl)
$form.Show()
[System.Windows.Forms.Application]::DoEvents()
Start-Sleep -Milliseconds 500
Write-Host "SSR_FORM_SHOWN rect=$($form.Left),$($form.Top),$($form.Width),$($form.Height)"

try { [System.Windows.Forms.Clipboard]::SetText('BEFORE_CAPTURE') } catch { Write-Host "SSR_CLIP_RESET_ERR $($_.Exception.Message)" }

$p = Start-Process -FilePath $exe -PassThru
Write-Host "SSR_LAUNCHED pid=$($p.Id)"
Start-Sleep -Seconds 5

$wins = @()
foreach ($h in [SSR32]::TopWindows([uint32]$p.Id)) {
  $rc = [SSR32]::Rect($h)
  $w = [int]($rc[2] - $rc[0]); $hh = [int]($rc[3] - $rc[1])
  $wins += [pscustomobject]@{ Hwnd = $h; Title = [SSR32]::Text($h); Class = [SSR32]::Cls($h); Visible = [SSR32]::Vis($h); W = $w; H = $hh; Area = ($w * $hh) }
}
Write-Host "SSR_WINDOWS=$($wins.Count)"
foreach ($w in $wins) { Write-Host ("SSR_TOP vis={0} class=[{1}] title=[{2}] {3}x{4}" -f $w.Visible, $w.Class, $w.Title, $w.W, $w.H) }
$main = $wins | Where-Object { $_.Visible -and $_.Area -gt 5000 } | Sort-Object Area -Descending | Select-Object -First 1
$launchOk = ($null -ne $main -and $main.Title -match '(?i)Screenshot Reader')
if (-not $main) {
  SaveScreen (Join-Path $outDir 'screen_no_window.png')
  Write-Host 'SSR_STATUS=FAIL reason=no_window'
  $form.Close()
  if (-not $p.HasExited) { try { $p.Kill() } catch {} }
  exit 1
}
Write-Host "SSR_MAIN title=[$($main.Title)] size=$($main.W)x$($main.H) launchOk=$launchOk"
[SSR32]::MoveWindow($main.Hwnd, 10, 470, 380, 160, $true) | Out-Null
Start-Sleep -Milliseconds 700
[SSR32]::SetForegroundWindow($main.Hwnd) | Out-Null
Start-Sleep -Milliseconds 400
$rc = [SSR32]::Rect($main.Hwnd)
Write-Host "SSR_MOVED rect=$($rc[0]),$($rc[1]),$($rc[2]),$($rc[3])"
SaveScreen (Join-Path $outDir 'ssr_panel.png')

[System.Windows.Forms.Application]::DoEvents()
Start-Sleep -Milliseconds 300
# Click capture button on the panel (relative ~305,75)
[SSR32]::Click([int]($rc[0] + 305), [int]($rc[1] + 75))
Start-Sleep -Milliseconds 1200
SaveScreen (Join-Path $outDir 'ssr_after_capture_click.png')

# Drag over test form region
[SSR32]::Drag(140, 180, 900, 320)
Start-Sleep -Milliseconds 800
SaveScreen (Join-Path $outDir 'ssr_after_drag.png')

$clip = ''
try { $clip = [System.Windows.Forms.Clipboard]::GetText() } catch { Write-Host "SSR_CLIP_GET_ERR $($_.Exception.Message)" }
Write-Host "SSR_CLIP_AFTER_DRAG=[$($clip)]"
if ($clip -notmatch 'SCREENSHOT READER') {
  # Double click inside selected area per Screenshot Reader hint
  [SSR32]::DoubleClick(520, 250)
  Start-Sleep -Seconds 3
  try { $clip = [System.Windows.Forms.Clipboard]::GetText() } catch {}
  Write-Host "SSR_CLIP_AFTER_DBLCLICK=[$($clip)]"
}
if ($clip -notmatch 'SCREENSHOT READER') {
  # Try clicking Capture label near bottom-right of selection
  [SSR32]::Click(905, 335)
  Start-Sleep -Seconds 3
  try { $clip = [System.Windows.Forms.Clipboard]::GetText() } catch {}
  Write-Host "SSR_CLIP_AFTER_CAPTUREBTN=[$($clip)]"
}
SaveScreen (Join-Path $outDir 'ssr_final.png')

$pass = ($launchOk -and ($clip -match 'SCREENSHOT READER'))
if ($pass) { Write-Host "SSR_STATUS=PASS clip=[$clip]" } else { Write-Host "SSR_STATUS=FAIL launchOk=$launchOk clip=[$clip]" }

try { $form.Close() } catch {}
Get-Process -Name screenshotreader -ErrorAction SilentlyContinue | ForEach-Object { try { $_.Kill() } catch {} }
if ($pass) { exit 0 } else { exit 1 }
