param(
  [Parameter(Mandatory=$true)][string]$OutDir,
  [string]$TryExes = ''
)
$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms

$cs = @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class D32 {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder sb, int max);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder sb, int max);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
    public static IntPtr[] AllTop() {
        List<IntPtr> list = new List<IntPtr>();
        EnumWindows(delegate(IntPtr h, IntPtr l) { list.Add(h); return true; }, IntPtr.Zero);
        return list.ToArray();
    }
    public static string Text(IntPtr h) { StringBuilder sb = new StringBuilder(1024); GetWindowText(h, sb, 1024); return sb.ToString(); }
    public static string Cls(IntPtr h) { StringBuilder sb = new StringBuilder(256); GetClassName(h, sb, 256); return sb.ToString(); }
    public static bool Vis(IntPtr h) { return IsWindowVisible(h); }
    public static uint Pid(IntPtr h) { uint p; GetWindowThreadProcessId(h, out p); return p; }
    public static int[] Rect(IntPtr h) { RECT r; GetWindowRect(h, out r); return new int[] { r.Left, r.Top, r.Right, r.Bottom }; }
    public static bool Shot(IntPtr h, string path) {
        int[] rc = Rect(h); int w = Math.Max(1, rc[2]-rc[0]); int hh = Math.Max(1, rc[3]-rc[1]);
        using (System.Drawing.Bitmap bmp = new System.Drawing.Bitmap(w, hh)) {
            using (System.Drawing.Graphics g = System.Drawing.Graphics.FromImage(bmp)) {
                IntPtr hdc = g.GetHdc(); bool ok = PrintWindow(h, hdc, 2); g.ReleaseHdc(hdc); g.Dispose();
                bmp.Save(path, System.Drawing.Imaging.ImageFormat.Png); return ok;
            }
        }
    }
}
"@
Add-Type -TypeDefinition $cs -ReferencedAssemblies System.Drawing

function ProcName([uint32]$procId) {
  try { return (Get-Process -Id $procId -ErrorAction Stop).ProcessName } catch { return '?' }
}
function Show-Wins([string]$tag) {
  $n = 0
  foreach ($h in [D32]::AllTop()) {
    if (-not [D32]::Vis($h)) { continue }
    $t = [D32]::Text($h)
    if ($t.Length -eq 0) { continue }
    $c = [D32]::Cls($h)
    $rc = [D32]::Rect($h)
    $pn = ProcName ([D32]::Pid($h))
    Write-Host ("WIN[{0}] pid={1} proc={2} class=[{3}] title=[{4}] {5}x{6} pos={7},{8}" -f $tag, [D32]::Pid($h), $pn, $c, $t, ($rc[2]-$rc[0]), ($rc[3]-$rc[1]), $rc[0], $rc[1])
    $shotPath = Join-Path $OutDir ("win_{0}_{1}.png" -f $tag, $n)
    $ok = [D32]::Shot($h, $shotPath)
    Write-Host ("  WIN_SHOT {0} ok={1}" -f (Split-Path $shotPath -Leaf), $ok)
    $n++
  }
  Write-Host "WINCOUNT[$tag]=$n"
}
function Save-Screen([string]$path) {
  try {
    $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($b.Left, $b.Top, 0, 0, $bmp.Size)
    $g.Dispose(); $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
    Write-Host "SCREENSHOT $path"
  } catch { Write-Host "SCREENSHOT_FAIL $_" }
}
function List-Dir([string]$dir) {
  if (-not (Test-Path $dir)) { Write-Host "DIR_MISSING $dir"; return }
  Write-Host "DIR_LISTING $dir"
  Get-ChildItem $dir -File | ForEach-Object {
    $vi = $null; try { $vi = $_.VersionInfo } catch {}
    Write-Host ("FILE {0} size={1} desc=[{2}] product=[{3}] ver=[{4}]" -f $_.Name, $_.Length, $vi.FileDescription, $vi.ProductName, $vi.FileVersion)
  }
  Get-ChildItem $dir -Directory | ForEach-Object { Write-Host ("SUBDIR {0}" -f $_.Name) }
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Write-Host "=== CURRENT DESKTOP WINDOWS ==="
Show-Wins 'before'

List-Dir 'C:\Program Files\PrimoCache'
List-Dir 'C:\Program Files\Primo Ramdisk'
List-Dir 'C:\Program Files (x86)\PrimoCache'
List-Dir 'C:\Program Files (x86)\Primo Ramdisk'

Write-Host '=== RUNNING PROCESSES (Fancy/rx/Primo) ==='
Get-Process | Where-Object { $_.ProcessName -match '(?i)fancy|^rx|primo' } | ForEach-Object {
  Write-Host ("PROC id={0} name={1} title=[{2}] session={3}" -f $_.Id, $_.ProcessName, $_.MainWindowTitle, $_.SessionId)
}

if ($TryExes.Length -gt 0) {
  foreach ($exe in ($TryExes -split ';')) {
    $exe = $exe.Trim()
    if ($exe.Length -eq 0) { continue }
    if (-not (Test-Path $exe)) { Write-Host "TRY_MISSING $exe"; continue }
    $tag = [System.IO.Path]::GetFileNameWithoutExtension($exe)
    Write-Host "=== TRY LAUNCH $exe ==="
    $p = Start-Process -FilePath $exe -PassThru
    Start-Sleep -Seconds 6
    $p.Refresh()
    Write-Host ("TRY[{0}] pid={1} exited={2}" -f $tag, $p.Id, $p.HasExited)
    if ($p.HasExited) { Write-Host ("TRY[{0}] exitcode={1}" -f $tag, $p.ExitCode) }
    Show-Wins $tag
    Save-Screen (Join-Path $OutDir ("diag_{0}_screen.png" -f $tag))
    Get-Process | Where-Object { $_.ProcessName -match '(?i)fancy|^rx|primo' } | ForEach-Object {
      Write-Host ("PROC_AFTER[{0}] id={1} name={2} title=[{3}]" -f $tag, $_.Id, $_.ProcessName, $_.MainWindowTitle)
    }
    Start-Sleep -Seconds 1
  }
}
Write-Host 'DIAG_DONE'