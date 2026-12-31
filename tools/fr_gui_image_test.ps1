$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes

$dir = (Get-Content (Join-Path $env:RUNNER_TEMP 'fr_dir.txt') -Raw).Trim()
$exe = Join-Path $dir 'FineReader.exe'
$root = Join-Path $env:GITHUB_WORKSPACE 'test_out'
$outDir = Join-Path $root 'gui_open'
$sample = Join-Path $root 'component_samples\cli_en.png'
if (-not (Test-Path $sample)) { $sample = Join-Path $root 'samples\sample.png' }
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class GW32 {
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder sb, int max);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder sb, int max);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
  [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
  public static IntPtr[] TopWindows(uint pid) {
    List<IntPtr> list = new List<IntPtr>();
    EnumWindows(delegate(IntPtr h, IntPtr l) {
      uint p; GetWindowThreadProcessId(h, out p);
      if (p == pid) list.Add(h);
      return true;
    }, IntPtr.Zero);
    return list.ToArray();
  }
  public static string Text(IntPtr h) { StringBuilder sb = new StringBuilder(1024); GetWindowText(h, sb, 1024); return sb.ToString(); }
  public static string Cls(IntPtr h) { StringBuilder sb = new StringBuilder(256); GetClassName(h, sb, 256); return sb.ToString(); }
  public static bool Vis(IntPtr h) { return IsWindowVisible(h); }
  public static int[] Rect(IntPtr h) { RECT r; GetWindowRect(h, out r); return new int[] { r.Left, r.Top, r.Right, r.Bottom }; }
  public static bool Shot(IntPtr h, string path) {
    int[] rc = Rect(h);
    int w = Math.Max(1, rc[2] - rc[0]); int hh = Math.Max(1, rc[3] - rc[1]);
    using (System.Drawing.Bitmap bmp = new System.Drawing.Bitmap(w, hh)) {
      using (System.Drawing.Graphics g = System.Drawing.Graphics.FromImage(bmp)) {
        IntPtr hdc = g.GetHdc();
        bool ok = PrintWindow(h, hdc, 2);
        g.ReleaseHdc(hdc);
        bmp.Save(path, System.Drawing.Imaging.ImageFormat.Png);
        return ok;
      }
    }
  }
}
"@

Get-Process -Name FineReader -ErrorAction SilentlyContinue | ForEach-Object { try { $_.Kill() } catch {} }
Start-Sleep -Seconds 1
$p = Start-Process -FilePath $exe -ArgumentList @("`"$sample`"") -PassThru
Write-Host "GUI_LAUNCHED pid=$($p.Id) sample=$sample"
Start-Sleep -Seconds 14

$wins = @()
foreach ($h in [GW32]::TopWindows([uint32]$p.Id)) {
  $rc = [GW32]::Rect($h)
  $w = [int]($rc[2] - $rc[0]); $hh = [int]($rc[3] - $rc[1])
  $wins += [pscustomobject]@{ Hwnd = $h; Title = [GW32]::Text($h); Class = [GW32]::Cls($h); Visible = [GW32]::Vis($h); W = $w; H = $hh; Area = ($w * $hh) }
}
Write-Host "GUI_TOPLEVEL_COUNT=$($wins.Count)"
foreach ($w in $wins) {
  Write-Host ("GUI_TOP vis={0} class=[{1}] title=[{2}] {3}x{4}" -f $w.Visible, $w.Class, $w.Title, $w.W, $w.H)
}
$badText = ($wins | Where-Object { $_.Visible -and $_.Title -match '(?i)Activating ABBYY|Activation|EULA|End User License|License Agreement' })
Write-Host "GUI_ACTIVATION_DIALOGS=$($badText.Count)"
$main = $wins | Where-Object { $_.Visible -and $_.Area -gt 20000 } | Sort-Object Area -Descending | Select-Object -First 1
$responding = $false
try { $p.Refresh(); $responding = $p.Responding } catch {}
$mainOk = ($null -ne $main -and ($main.Title -match '(?i)ABBYY|FineReader|Document') )
$badFound = ($badText | Measure-Object).Count -gt 0
if ($main) {
  Write-Host "GUI_MAIN title=[$($main.Title)] size=$($main.W)x$($main.H)"
  $okShot = [GW32]::Shot($main.Hwnd, (Join-Path $outDir 'main_open.png'))
  Write-Host "GUI_MAIN_SHOT ok=$okShot"
  try { [GW32]::SetForegroundWindow($main.Hwnd) | Out-Null } catch {}
  Start-Sleep -Milliseconds 500
  $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
  $bm = New-Object System.Drawing.Bitmap $b.Width, $b.Height
  $g = [System.Drawing.Graphics]::FromImage($bm); $g.CopyFromScreen($b.Left, $b.Top, 0, 0, $bm.Size); $g.Dispose()
  $bm.Save((Join-Path $outDir 'screen_open.png'), [System.Drawing.Imaging.ImageFormat]::Png); $bm.Dispose()
  try {
    $el = [System.Windows.Automation.AutomationElement]::FromHandle($main.Hwnd)
    $names = @()
    foreach ($e in $el.FindAll([System.Windows.Automation.TreeScope]::Descendants, [System.Windows.Automation.Condition]::TrueCondition)) {
      try { $nm = $e.Current.Name; if ($nm -match '(?i)Edit Content|Organize Pages|Recognize|Document|Page|OCR|Save|Open') { $names += $nm } } catch {}
      if ($names.Count -ge 40) { break }
    }
    Write-Host ("GUI_UIA_MATCHES=" + (($names | Select-Object -Unique) -join ' | '))
  } catch { Write-Host "GUI_UIA_ERR $($_.Exception.Message)" }
} else {
  Write-Host 'GUI_MAIN_MISSING'
  $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
  $bm = New-Object System.Drawing.Bitmap $b.Width, $b.Height
  $g = [System.Drawing.Graphics]::FromImage($bm); $g.CopyFromScreen($b.Left, $b.Top, 0, 0, $bm.Size); $g.Dispose()
  $bm.Save((Join-Path $outDir 'screen_no_main.png'), [System.Drawing.Imaging.ImageFormat]::Png); $bm.Dispose()
}
$pass = ($mainOk -and $responding -and (-not $badFound))
Write-Host "GUI_RESPONDING=$responding GUI_MAIN_OK=$mainOk GUI_BAD_DIALOG=$badFound"
if ($pass) { Write-Host 'GUI_IMAGE_STATUS=PASS'; exit 0 } else { Write-Host 'GUI_IMAGE_STATUS=FAIL'; exit 1 }
