$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes

$dir = (Get-Content (Join-Path $env:RUNNER_TEMP 'fr_dir.txt') -Raw).Trim()
$ocr = Join-Path $dir 'FineReaderOCR.exe'
$root = Join-Path $env:GITHUB_WORKSPACE 'test_out'
$outDir = Join-Path $root 'scanner'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

Add-Type -TypeDefinition @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public class SC32 {
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder sb, int max);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint flags, uint dx, uint dy, uint data, UIntPtr extra);
  public static void ClickAt(int x, int y) {
    SetCursorPos(x, y); System.Threading.Thread.Sleep(120);
    mouse_event(0x0002, 0, 0, 0, UIntPtr.Zero); System.Threading.Thread.Sleep(80);
    mouse_event(0x0004, 0, 0, 0, UIntPtr.Zero);
  }
  public static IntPtr[] GetVisibleWindows() {
    List<IntPtr> list = new List<IntPtr>();
    EnumWindows(delegate(IntPtr h, IntPtr l) {
      if (IsWindowVisible(h)) list.Add(h);
      return true;
    }, IntPtr.Zero);
    return list.ToArray();
  }
  public static IntPtr FindVisibleTitle(string part) {
    IntPtr found = IntPtr.Zero;
    EnumWindows(delegate(IntPtr h, IntPtr l) {
      if (IsWindowVisible(h)) {
        StringBuilder s = new StringBuilder(512); GetWindowText(h, s, 512);
        if (s.ToString().IndexOf(part, StringComparison.OrdinalIgnoreCase) >= 0) { found = h; return false; }
      }
      return true;
    }, IntPtr.Zero);
    return found;
  }
}
"@

function Get-PeBitness($path) {
  if (-not (Test-Path $path)) { return 'missing' }
  try {
    $fs = [System.IO.File]::Open($path, 'Open', 'Read')
    $br = New-Object System.IO.BinaryReader($fs)
    $fs.Seek(0x3c, 'Begin') | Out-Null
    $pe = $br.ReadInt32()
    $fs.Seek($pe + 4, 'Begin') | Out-Null
    $m = $br.ReadUInt16()
    $br.Close(); $fs.Close()
    if ($m -eq 0x8664) { return 'x64' }
    if ($m -eq 0x14c) { return 'x86' }
    return ('0x{0:x}' -f $m)
  } catch { return 'err' }
}
foreach ($n in @('FineReader.exe','FineReaderOCR.exe','scantwain.exe','ScanWia.exe','AbbyySTI.exe')) {
  $fp = Join-Path $dir $n
  Write-Host ("PE_BITNESS {0} {1}" -f $n, (Get-PeBitness $fp))
}
Write-Host "DSM64_EXISTS=$(Test-Path 'C:\Windows\System32\TWAINDSM.dll') DSM32_EXISTS=$(Test-Path 'C:\Windows\SysWOW64\TWAINDSM.dll')"
Write-Host "DS64_EXISTS=$(Test-Path 'C:\Windows\twain_64\sample2\TWAINDS_Sample64.ds') DS32_EXISTS=$(Test-Path 'C:\Windows\twain_32\sample2\TWAINDS_Sample32.ds')"

# Generate a readable sample image and place it into the virtual scanner image folders
$scanPng = Join-Path $outDir 'scan_test.png'
# US Letter aspect (850x1100) so BN Tech default Letter/stretch page mode does not distort text
$bmp = New-Object System.Drawing.Bitmap 850, 1100
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.Clear([System.Drawing.Color]::White)
$font = New-Object System.Drawing.Font('Arial', 54, [System.Drawing.FontStyle]::Bold)
$g.DrawString('VIRTUAL SCANNER', $font, [System.Drawing.Brushes]::Black, 50, 150)
$g.DrawString('TEST 2026', $font, [System.Drawing.Brushes]::Black, 50, 240)
$font2 = New-Object System.Drawing.Font('Arial', 34, [System.Drawing.FontStyle]::Regular)
$g.DrawString('OCR SCAN PAGE OK', $font2, [System.Drawing.Brushes]::Black, 50, 340)
$g.Dispose(); $bmp.Save($scanPng, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
Write-Host "SCAN_TEST_IMAGE=$scanPng size=$((Get-Item $scanPng).Length)"

foreach ($imgDir in @('C:\Windows\twain_64\sample2\images', 'C:\Windows\twain_32\sample2\images')) {
  if (Test-Path $imgDir) {
    Get-ChildItem $imgDir -File -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue
    Copy-Item $scanPng (Join-Path $imgDir 'scan_test.png') -Force
    Write-Host "SCANNER_IMAGE_DIR $imgDir files=$((Get-ChildItem $imgDir -File | ForEach-Object { $_.Name }) -join ',')"
  } else { Write-Host "SCANNER_IMAGE_DIR $imgDir missing" }
}
# BN Tech Virtual Scanner reads images from %APPDATA%\\bntech\\images
$bnImg = Join-Path $env:APPDATA 'bntech\images'
New-Item -ItemType Directory -Force -Path $bnImg | Out-Null
Get-ChildItem $bnImg -File -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue
Copy-Item $scanPng (Join-Path $bnImg 'scan_test.png') -Force
Write-Host "BNTECH_IMAGE_DIR $bnImg files=$((Get-ChildItem $bnImg -File | ForEach-Object { $_.Name }) -join ',')"
Remove-Item (Join-Path $env:LOCALAPPDATA 'VirtualScanner\info.json') -Force -ErrorAction SilentlyContinue
Remove-Item 'C:\Windows\twain_64\sample2\images\info.json' -Force -ErrorAction SilentlyContinue
Remove-Item 'C:\Windows\twain_32\sample2\images\info.json' -Force -ErrorAction SilentlyContinue

function Try-ClickStopScanning() {
  try {
    foreach ($h in [SC32]::GetVisibleWindows()) {
      try {
        $el = [System.Windows.Automation.AutomationElement]::FromHandle($h)
        $cond = New-Object System.Windows.Automation.PropertyCondition([System.Windows.Automation.AutomationElement]::ControlTypeProperty, [System.Windows.Automation.ControlType]::Button)
        $btns = $el.FindAll([System.Windows.Automation.TreeScope]::Descendants, $cond)
        foreach ($b in $btns) {
          if ($b.Current.Name -match 'Stop Scanning') {
            $r = $b.Current.BoundingRectangle
            Write-Host ("STOP_SCANNING_BUTTON_FOUND hwnd={0} name=[{1}] rect={2},{3},{4},{5}" -f $h, $b.Current.Name, [int]$r.Left, [int]$r.Top, [int]$r.Width, [int]$r.Height)
            [SC32]::SetForegroundWindow($h) | Out-Null
            Start-Sleep -Milliseconds 150
            try { $inv = $b.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern); $inv.Invoke(); Write-Host 'STOP_SCANNING_INVOKED'; return $true } catch { Write-Host "STOP_SCANNING_INVOKE_ERR $($_.Exception.Message)" }
            if ($r.Width -gt 0) { [SC32]::ClickAt([int]($r.Left + $r.Width / 2), [int]($r.Top + $r.Height / 2)); Write-Host 'STOP_SCANNING_CLICKED'; return $true }
          }
        }
      } catch {}
    }
  } catch {}
  return $false
}

function Try-ClickScanButton() {
  $h = [SC32]::FindVisibleTitle('TWAIN Sample DS')
  if ($h -eq [IntPtr]::Zero) {
    $h = [SC32]::FindVisibleTitle('ABBYY')
  }
  if ($h -eq [IntPtr]::Zero) { return $false }
  try {
    $el = [System.Windows.Automation.AutomationElement]::FromHandle($h)
    $btn = $null
    foreach ($e in $el.FindAll([System.Windows.Automation.TreeScope]::Descendants, [System.Windows.Automation.Condition]::TrueCondition)) {
      try {
        if ($e.Current.ControlType.ProgrammaticName -eq 'ControlType.Button' -and $e.Current.Name -match '^(Scan|Preview)$') { $btn = $e; break }
      } catch {}
    }
    if ($btn) {
      Write-Host "SCANNER_DIALOG_BUTTON name=[$($btn.Current.Name)]"
      try { $inv = $btn.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern); $inv.Invoke(); return $true } catch {}
      $r = $btn.Current.BoundingRectangle
      if ($r.Width -gt 0) {
        [System.Windows.Forms.Cursor]::Position = New-Object System.Drawing.Point([int]($r.Left + $r.Width / 2), [int]($r.Top + $r.Height / 2))
        Start-Sleep -Milliseconds 120
        Add-Type -AssemblyName System.Windows.Forms
        [System.Windows.Forms.SendKeys]::SendWait('{ENTER}')
        return $true
      }
    }
    [SC32]::SetForegroundWindow($h) | Out-Null
    Start-Sleep -Milliseconds 200
    [System.Windows.Forms.SendKeys]::SendWait('{ENTER}')
    Write-Host 'SCANNER_DIALOG_ENTER_SENT'
    return $true
  } catch { Write-Host "SCANNER_DIALOG_ERR $($_.Exception.Message)" }
  return $false
}

function Try-TriggerBnTechScan() {
  try {
    $ports = Get-NetTCPConnection -State Listen -ErrorAction SilentlyContinue | Select-Object -ExpandProperty LocalPort -Unique
    foreach ($port in $ports) {
      try {
        $r = Invoke-WebRequest -UseBasicParsing -Uri ("http://127.0.0.1:{0}/" -f $port) -TimeoutSec 2
        if ($r.Content -match 'BN Tech Virtual Scanner') {
          Write-Host "BNTECH_SETTINGS_UI_FOUND port=$port"
          $u = "http://127.0.0.1:$port/submit?action=scan&pixeltype=2&resolution=300&pagesize=0&pagefillmode=0&rotation=0&flip=0&brightness=0&contrast=0&fileformat=0&transfermode=0&outputdir=&outputfilename="
          Invoke-WebRequest -UseBasicParsing -Uri $u -TimeoutSec 3 | Out-Null
          Write-Host "BNTECH_SCAN_SUBMITTED port=$port"
          return $true
        }
      } catch {}
    }
  } catch {}
  return $false
}

$candidates = @('BN Tech Virtual Scanner', 'Windows Virtual Scanner', 'SAMPLE Data Source', 'SampleDS01')
$passed = $false
$lastText = ''
$idx = 0
foreach ($src in $candidates) {
  $idx++
  $out = Join-Path $outDir ("scanner_out_{0}.txt" -f $idx)
  Remove-Item -Force $out -ErrorAction SilentlyContinue
  # BN Tech Virtual Scanner reads images from %APPDATA%\\bntech\\images
$bnImg = Join-Path $env:APPDATA 'bntech\images'
New-Item -ItemType Directory -Force -Path $bnImg | Out-Null
Get-ChildItem $bnImg -File -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue
Copy-Item $scanPng (Join-Path $bnImg 'scan_test.png') -Force
Write-Host "BNTECH_IMAGE_DIR $bnImg files=$((Get-ChildItem $bnImg -File | ForEach-Object { $_.Name }) -join ',')"
Remove-Item (Join-Path $env:LOCALAPPDATA 'VirtualScanner\info.json') -Force -ErrorAction SilentlyContinue
  Remove-Item (Join-Path $env:APPDATA 'bntech\images\info.json') -Force -ErrorAction SilentlyContinue
  $argStr = "/scan `"$src`" /lang English /out `"$out`""
  Write-Host "SCAN_ATTEMPT[$idx] source=[$src] args=$argStr"
  $p = Start-Process -FilePath $ocr -ArgumentList $argStr -PassThru
  $clicked = $false
  $clickCount = 0
  $sw = [System.Diagnostics.Stopwatch]::StartNew()
  while (-not $p.HasExited -and $sw.Elapsed.TotalSeconds -lt 75) {
    Start-Sleep -Milliseconds 300
    if ($sw.Elapsed.TotalSeconds -ge 3 -and $clickCount -lt 2 -and ($clickCount -eq 0 -or $sw.Elapsed.TotalSeconds -ge 7)) {
      [SC32]::ClickAt(598, 430)
      $clickCount++
      $clicked = $true
      Write-Host "STOP_SCANNING_CLICK_$clickCount 598,430 at=$([math]::Round($sw.Elapsed.TotalSeconds,1))s"
      if ($clickCount -eq 1) {
        if (Try-ClickStopScanning) { Write-Host 'STOP_SCANNING_UIA_AVAILABLE' }
      }
    }
  }
  if (-not $p.HasExited) {
    Write-Host "SCAN_ATTEMPT[$idx] TIMEOUT clicked=$clicked"
    try {
      Add-Type -AssemblyName System.Windows.Forms
      Add-Type -AssemblyName System.Drawing
      $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
      $bmpT = New-Object System.Drawing.Bitmap $b.Width, $b.Height
      $gT = [System.Drawing.Graphics]::FromImage($bmpT)
      $gT.CopyFromScreen($b.Left, $b.Top, 0, 0, $bmpT.Size)
      $gT.Dispose(); $bmpT.Save((Join-Path $outDir ("timeout_{0}.png" -f $idx))); $bmpT.Dispose()
      Get-Process | Where-Object { $_.MainWindowTitle } | ForEach-Object { Write-Host ("WINDOW pid={0} name={1} title=[{2}]" -f $_.Id, $_.ProcessName, $_.MainWindowTitle) }
    } catch { Write-Host "TIMEOUT_DIAG_ERR $($_.Exception.Message)" }
    try { $p.Kill() } catch {}
    break
  }
  $exists = Test-Path $out
  $size = if ($exists) { (Get-Item $out).Length } else { 0 }
  $text = if ($exists) { [System.IO.File]::ReadAllText($out, [System.Text.Encoding]::UTF8) } else { '' }
  Write-Host "SCAN_ATTEMPT[$idx] exit=$($p.ExitCode) clicked=$clicked exists=$exists size=$size text=[$($text -replace "`r?`n", ' ')]"
  if ($p.ExitCode -eq 0 -and $exists -and $text -match 'VIRTUAL|SCANNER') {
    $passed = $true; $lastText = $text; break
  }
  if (-not $exists -or $size -eq 0) { continue }
}

if ($passed) {
  Write-Host "VIRTUAL_SCANNER_STATUS=PASS text=[$($lastText -replace "`r?`n", ' ')]"
  exit 0
} else {
  Write-Host 'VIRTUAL_SCANNER_STATUS=FAIL'
  exit 1
}
