param(
  [Parameter(Mandatory=$true)][string]$ExePath,
  [Parameter(Mandatory=$true)][string]$ProcName,
  [Parameter(Mandatory=$true)][string]$OutDir,
  [string]$ClickRels = ''
)
$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms

$cs = @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;

public class W32 {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr h, EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder sb, int max);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder sb, int max);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint flags);
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int cmd);
    [DllImport("user32.dll")] static extern IntPtr GetMenu(IntPtr h);
    [DllImport("user32.dll")] static extern IntPtr GetSubMenu(IntPtr m, int pos);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetMenuString(IntPtr m, uint id, StringBuilder sb, int max, uint flags);
    [DllImport("user32.dll")] static extern uint GetMenuItemID(IntPtr m, int pos);
    [DllImport("user32.dll")] static extern int GetMenuItemCount(IntPtr m);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] static extern void mouse_event(uint flags, uint dx, uint dy, uint data, UIntPtr extra);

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
    public static string ChildTexts(IntPtr h) {
        StringBuilder all = new StringBuilder();
        EnumChildWindows(h, delegate(IntPtr c, IntPtr l) {
            string t = Text(c);
            if (t.Length > 0) all.AppendLine(t);
            return true;
        }, IntPtr.Zero);
        return all.ToString();
    }
    static void DumpMenuRec(IntPtr m, int lvl, StringBuilder sb) {
        if (m == IntPtr.Zero) return;
        int c = GetMenuItemCount(m);
        for (int i = 0; i < c; i++) {
            StringBuilder s2 = new StringBuilder(256);
            GetMenuString(m, (uint)i, s2, 256, 0x400);
            uint id = GetMenuItemID(m, i);
            sb.AppendLine("MENU L" + lvl + " i=" + i + " id=0x" + id.ToString("x") + " text=[" + s2.ToString() + "]");
            IntPtr sub = GetSubMenu(m, i);
            if (sub != IntPtr.Zero) DumpMenuRec(sub, lvl + 1, sb);
        }
    }
    public static string Menus(IntPtr h) {
        StringBuilder sb = new StringBuilder();
        DumpMenuRec(GetMenu(h), 0, sb);
        return sb.ToString();
    }
    public static bool PostCmd(IntPtr h, int id) { return PostMessage(h, 0x111, (IntPtr)id, IntPtr.Zero); }
    public static void ClickRel(IntPtr h, int relX, int relY) {
        RECT r; GetWindowRect(h, out r);
        SetCursorPos(r.Left + relX, r.Top + relY);
        System.Threading.Thread.Sleep(120);
        mouse_event(0x0002, 0, 0, 0, UIntPtr.Zero);
        System.Threading.Thread.Sleep(60);
        mouse_event(0x0004, 0, 0, 0, UIntPtr.Zero);
    }
    public static bool Focus(IntPtr h) { ShowWindow(h, 9); return SetForegroundWindow(h); }
    public static bool Shot(IntPtr h, string path) {
        int[] rc = Rect(h);
        int w = Math.Max(1, rc[2] - rc[0]);
        int hh = Math.Max(1, rc[3] - rc[1]);
        using (System.Drawing.Bitmap bmp = new System.Drawing.Bitmap(w, hh)) {
            using (System.Drawing.Graphics g = System.Drawing.Graphics.FromImage(bmp)) {
                IntPtr hdc = g.GetHdc();
                bool ok = PrintWindow(h, hdc, 2);
                g.ReleaseHdc(hdc);
                g.Dispose();
                bmp.Save(path, System.Drawing.Imaging.ImageFormat.Png);
                return ok;
            }
        }
    }
}
"@
Add-Type -TypeDefinition $cs -ReferencedAssemblies System.Drawing

function Save-Screen([string]$path) {
  try {
    $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($b.Left, $b.Top, 0, 0, $bmp.Size)
    $g.Dispose()
    $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    Write-Host "SCREENSHOT $path $($b.Width)x$($b.Height)"
  } catch { Write-Host "SCREENSHOT_FAIL $path $_" }
}

function Dump-Uia([IntPtr]$hwnd, [int]$maxDepth = 6, [int]$maxNodes = 220) {
  try {
    Add-Type -AssemblyName UIAutomationClient | Out-Null
    Add-Type -AssemblyName UIAutomationTypes | Out-Null
    $el = [System.Windows.Automation.AutomationElement]::FromHandle($hwnd)
    if ($null -eq $el) { Write-Host 'UIA null'; return }
    $script:uiaN = 0
    $script:uiaDepth = $maxDepth
    $script:uiaMax = $maxNodes
    $script:walker = [System.Windows.Automation.TreeWalker]::ControlViewWalker
    UiaWalk $el 0
    Write-Host "UIA_DUMP_DONE nodes=$($script:uiaN)"
  } catch { Write-Host "UIA_FAIL $_" }
}

function UiaWalk($node, [int]$d) {
  if ($null -eq $node -or $d -gt $script:uiaDepth -or $script:uiaN -ge $script:uiaMax) { return }
  $script:uiaN++
  try {
    $ct = $node.Current.ControlType.ProgrammaticName -replace '^ControlType\.', ''
    $nm = $node.Current.Name
    $aid = $node.Current.AutomationId
    Write-Host ("UIA[{0}] {1} name=[{2}] id=[{3}]" -f $d, $ct, $nm, $aid)
  } catch {}
  try { $child = $script:walker.GetFirstChild($node) } catch { $child = $null }
  while ($null -ne $child -and $script:uiaN -lt $script:uiaMax) {
    UiaWalk $child ($d + 1)
    try { $child = $script:walker.GetNextSibling($child) } catch { break }
  }
}

function Get-TargetWindows {
  $all = @()
  foreach ($proc in (Get-Process -Name $ProcName -ErrorAction SilentlyContinue)) {
    foreach ($h in [W32]::TopWindows([uint32]$proc.Id)) {
      $rc = [W32]::Rect($h)
      $all += [pscustomobject]@{
        Pid = $proc.Id; Hwnd = $h; Title = [W32]::Text($h); Class = [W32]::Cls($h)
        Visible = [W32]::Vis($h); W = ($rc[2] - $rc[0]); H = ($rc[3] - $rc[1]); Area = (([int]($rc[2] - $rc[0])) * ([int]($rc[3] - $rc[1])))
      }
    }
  }
  return $all
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Get-Process -Name $ProcName -ErrorAction SilentlyContinue | ForEach-Object { try { $_.Kill() } catch {} }
Start-Sleep -Seconds 1

$p = Start-Process -FilePath $ExePath -PassThru
Write-Host "LAUNCHED pid=$($p.Id) exe=$ExePath"
Start-Sleep -Seconds 7

$wins = Get-TargetWindows
Write-Host "TOPLEVEL_COUNT=$($wins.Count)"
$wi = 0
foreach ($w in $wins) {
  Write-Host ("TOP hwnd=0x{0:x} pid={1} vis={2} class=[{3}] title=[{4}] {5}x{6}" -f $w.Hwnd.ToInt64(), $w.Pid, $w.Visible, $w.Class, $w.Title, $w.W, $w.H)
  if ($w.Visible -and $w.Area -gt 500) {
    $wi++
    $slug = ($w.Title -replace '[^A-Za-z0-9]+', '_')
    if ($slug.Length -gt 24) { $slug = $slug.Substring(0,24) }
    $sp = Join-Path $OutDir ("top{0}_{1}.png" -f $wi, $slug)
    $ok = [W32]::Shot($w.Hwnd, $sp)
    Write-Host ("TOP_SHOT {0} ok={1}" -f (Split-Path $sp -Leaf), $ok)
    $ct = [W32]::ChildTexts($w.Hwnd)
    if ($ct.Length -gt 0 -and $ct.Length -lt 4000) { Write-Host ("TOP_TEXTS[{0}] {1}" -f $wi, ($ct -replace "`r?`n", ' | ')) }
  }
}
$main = $wins | Where-Object { $_.Visible -and $_.Area -gt 1000 } | Sort-Object Area -Descending | Select-Object -First 1
if ($null -eq $main) {
  Write-Host 'NO_VISIBLE_MAIN_WINDOW'
  Save-Screen (Join-Path $OutDir 'screen_nowindow.png')
  exit 2
}
Write-Host ("MAIN hwnd=0x{0:x} title=[{1}] class=[{2}]" -f $main.Hwnd.ToInt64(), $main.Title, $main.Class)

# main window dump
$menus = [W32]::Menus($main.Hwnd)
if ($menus.Length -gt 0) { Write-Host $menus } else { Write-Host 'NO_WIN32_MENU' }
Dump-Uia $main.Hwnd 7 260
[W32]::Focus($main.Hwnd) | Out-Null
Start-Sleep -Milliseconds 500
$shot = [W32]::Shot($main.Hwnd, (Join-Path $OutDir 'main_window.png'))
Write-Host "PRINTWINDOW main ok=$shot"
Save-Screen (Join-Path $OutDir 'screen_main.png')

# try to open an About / Register / License dialog through Win32 menu command ids
$cmdTargets = @()
foreach ($line in ($menus -split "`r?`n")) {
  if ($line -match 'id=0x([0-9a-f]+)') {
    $id = [Convert]::ToInt32($Matches[1], 16)
    if ($id -gt 0 -and $line -match '(?i)about|关于|register|注册|license|授权|许可') { $cmdTargets += [pscustomobject]@{ Id = $id; Line = $line } }
  }
}
Write-Host "CMD_TARGETS=$($cmdTargets.Count)"
foreach ($t in $cmdTargets) { Write-Host "TARGET $($t.Line)" }

$before = @{}
foreach ($w in $wins) { $before[$w.Hwnd.ToInt64()] = $true }

function Check-NewDialogs([string]$tag) {
  Start-Sleep -Seconds 2
  $now = Get-TargetWindows
  $new = $now | Where-Object { -not $before.ContainsKey($_.Hwnd.ToInt64()) -and $_.Visible }
  foreach ($n in $new) {
    Write-Host ("DIALOG[{0}] hwnd=0x{1:x} class=[{2}] title=[{3}]" -f $tag, $n.Hwnd.ToInt64(), $n.Class, $n.Title)
    $ct = [W32]::ChildTexts($n.Hwnd)
    if ($ct.Length -gt 0) { Write-Host "DIALOG_CHILD_TEXTS_START`n$ct`nDIALOG_CHILD_TEXTS_END" }
    Dump-Uia $n.Hwnd 6 160
    [W32]::Focus($n.Hwnd) | Out-Null
    Start-Sleep -Milliseconds 500
    $ok = [W32]::Shot($n.Hwnd, (Join-Path $OutDir ("dialog_{0}.png" -f $tag)))
    Write-Host "PRINTWINDOW dialog_$tag ok=$ok"
    Save-Screen (Join-Path $OutDir ("screen_dialog_{0}.png" -f $tag))
    # close the dialog with WM_CLOSE? send alt+f4 style: PostMessage WM_CLOSE 0x10
    [void]$n
  }
  return $new
}

$i = 0
foreach ($t in $cmdTargets) {
  $i++
  Write-Host ("POST_CMD[{0}] id=0x{1:x}" -f $i, $t.Id)
  [W32]::PostCmd($main.Hwnd, $t.Id) | Out-Null
  $nd = Check-NewDialogs ("cmd$i")
  Write-Host ("NEW_DIALOGS[{0}]={1}" -f $i, ($nd | Measure-Object).Count)
}

if ($cmdTargets.Count -eq 0) {
  Write-Host 'NO_MENU_CMD_TARGETS_TRY_UIA'
  try {
    Add-Type -AssemblyName UIAutomationClient | Out-Null
    Add-Type -AssemblyName UIAutomationTypes | Out-Null
    $rootEl = [System.Windows.Automation.AutomationElement]::FromHandle($main.Hwnd)
    $cond = [System.Windows.Automation.Condition]::TrueCondition
    $els = $rootEl.FindAll([System.Windows.Automation.TreeScope]::Descendants, $cond)
    $cand = @()
    foreach ($e in $els) {
      try {
        $nm = $e.Current.Name
        if ($nm -match '(?i)about|关于|license|授权|许可|register|注册') { $cand += $e }
      } catch {}
    }
    Write-Host "UIA_ABOUT_CANDIDATES=$($cand.Count)"
    foreach ($e in $cand) {
      try {
        $nm = $e.Current.Name; $ct = $e.Current.ControlType.ProgrammaticName
        Write-Host "UIA_TRY name=[$nm] type=$ct"
        $pat = $null
        if ($e.TryGetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern, [ref]$pat)) { $pat.Invoke(); Write-Host 'UIA_INVOKE_OK' }
        elseif ($e.TryGetCurrentPattern([System.Windows.Automation.ExpandCollapsePattern]::Pattern, [ref]$pat)) { $pat.Expand(); Write-Host 'UIA_EXPAND_OK' }
        Start-Sleep -Milliseconds 800
        $nd = Check-NewDialogs 'uia'
        Write-Host "NEW_DIALOGS[uia]=$(($nd | Measure-Object).Count)"
      } catch { Write-Host "UIA_TRY_FAIL $_" }
    }
  } catch { Write-Host "UIA_ABOUT_SCAN_FAIL $_" }
}
if ($ClickRels.Length -gt 0) {
  $ci = 0
  foreach ($pair in ($ClickRels -split ';')) {
    $parts = $pair -split ','
    if ($parts.Length -ne 2) { continue }
    $ci++
    $rx = [int]$parts[0]; $ry = [int]$parts[1]
    Write-Host ("CLICK_REL[{0}] {1},{2}" -f $ci, $rx, $ry)
    [W32]::Focus($main.Hwnd) | Out-Null
    Start-Sleep -Milliseconds 400
    [W32]::ClickRel($main.Hwnd, $rx, $ry)
    $nd = Check-NewDialogs ("click$ci")
    Write-Host ("NEW_DIALOGS[click{0}]={1}" -f $ci, ($nd | Measure-Object).Count)
  }
}
Write-Host 'GUI_INSPECT_DONE'