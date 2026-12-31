$ErrorActionPreference='Continue'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -TypeDefinition @"
using System; using System.Text; using System.Runtime.InteropServices;
public class W11 {
 public delegate bool EnumProc(IntPtr h, IntPtr l);
 [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr l);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
 [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder sb, int max);
 [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
 [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h, int x, int y, int w, int ht, bool repaint);
 [DllImport("user32.dll")] public static extern bool SetCursorPos(int x,int y);
 [DllImport("user32.dll")] public static extern void mouse_event(uint f,uint dx,uint dy,uint d,UIntPtr e);
 public static IntPtr Find(uint pid,string part){ IntPtr found=IntPtr.Zero; EnumWindows(delegate(IntPtr h, IntPtr l){ uint p; GetWindowThreadProcessId(h,out p); if((pid==0||p==pid)&&IsWindowVisible(h)){ StringBuilder s=new StringBuilder(512); GetWindowText(h,s,512); if(s.ToString().IndexOf(part,StringComparison.OrdinalIgnoreCase)>=0){ found=h; return false; } } return true; }, IntPtr.Zero); return found; }
 public static void Click(int x,int y){ SetCursorPos(x,y); System.Threading.Thread.Sleep(180); mouse_event(2,0,0,0,UIntPtr.Zero); System.Threading.Thread.Sleep(70); mouse_event(4,0,0,0,UIntPtr.Zero); }
 [DllImport("user32.dll")] static extern bool ScreenToClient(IntPtr hWnd, ref POINT lpPoint);
 [StructLayout(LayoutKind.Sequential)] struct POINT { public int X; public int Y; }
 [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(POINT pt);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
 public static uint WindowPidAt(int x,int y){ POINT pt; pt.X=x; pt.Y=y; IntPtr h=WindowFromPoint(pt); uint pid=0; GetWindowThreadProcessId(h,out pid); return pid; }
 public static void ClickScreenPoint(IntPtr hWnd,int sx,int sy){ POINT pt; pt.X=sx; pt.Y=sy; ScreenToClient(hWnd,ref pt); IntPtr lp=(IntPtr)(((pt.Y & 0xffff)<<16)|(pt.X & 0xffff)); PostMessage(hWnd,0x0200,IntPtr.Zero,lp); System.Threading.Thread.Sleep(60); PostMessage(hWnd,0x0201,(IntPtr)1,lp); System.Threading.Thread.Sleep(100); PostMessage(hWnd,0x0202,IntPtr.Zero,lp); }
 [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h,uint m,IntPtr w,IntPtr l);
 public static int CloseWindows(string part){ int n=0; EnumWindows(delegate(IntPtr h, IntPtr l){ if(IsWindowVisible(h)){ StringBuilder s=new StringBuilder(512); GetWindowText(h,s,512); if(s.ToString().IndexOf(part,StringComparison.OrdinalIgnoreCase)>=0){ PostMessage(h,0x0010,IntPtr.Zero,IntPtr.Zero); n++; } } return true; }, IntPtr.Zero); return n; }
}
"@

$root = Join-Path $env:GITHUB_WORKSPACE 'test_out'
$shots = Join-Path $root 'hotfolder_shots'
$inDir = Join-Path $root 'hotfolder_in'
$outDir = Join-Path $root 'hotfolder_out'
New-Item -ItemType Directory -Force -Path $shots, $inDir, $outDir | Out-Null
$samples = Join-Path $root 'samples'
foreach ($n in @('page1.png','page2.png','page3.png')) {
  $src = Join-Path $samples $n
  if (-not (Test-Path $src)) { throw "sample missing: $src" }
  Copy-Item $src (Join-Path $inDir $n) -Force
}
Write-Host "INPUT_FILES=$(Get-ChildItem $inDir -File | ForEach-Object { $_.Name } | Out-String)"

function Shot($name){
  $b=[System.Windows.Forms.SystemInformation]::VirtualScreen
  $bm=New-Object System.Drawing.Bitmap $b.Width,$b.Height
  $g=[System.Drawing.Graphics]::FromImage($bm); $g.CopyFromScreen($b.Left,$b.Top,0,0,$bm.Size); $g.Dispose()
  $p=Join-Path $shots $name
  $bm.Save($p,[System.Drawing.Imaging.ImageFormat]::Png); $bm.Dispose(); Write-Host "SHOT $p"; return $p
}
function FindName($rootEl,$name){ foreach($e in $rootEl.FindAll([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.Condition]::TrueCondition)){ try{ if($e.Current.Name -eq $name){ return $e } }catch{} }; return $null }
function ClickName($rootEl,$name){ $e=FindName $rootEl $name; if($e){ $r=$e.Current.BoundingRectangle; Write-Host "CLICK [$name] rect=$r"; [W11]::Click([int]($r.Left+$r.Width/2),[int]($r.Top+$r.Height/2)); return $true }; Write-Host "NOTFOUND [$name]"; return $false }
function SetEditByTop($rootEl,$targetTop,$value,$tag){
  foreach($e in $rootEl.FindAll([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.Condition]::TrueCondition)){
    try{
      $ct=$e.Current.ControlType.ProgrammaticName; $cls=$e.Current.ClassName; $r=$e.Current.BoundingRectangle
      if(($ct -eq 'ControlType.Edit' -or ($ct -eq 'ControlType.Pane' -and $cls -eq 'Edit')) -and $r.Top -ge ($targetTop-25) -and $r.Top -le ($targetTop+25) -and $r.Width -gt 100){
        $done=$false
        try{ $e.GetCurrentPattern([System.Windows.Automation.ValuePattern]::Pattern).SetValue($value); $done=$true }catch{}
        if(-not $done){
          [W11]::Click([int]($r.Left+$r.Width/2),[int]($r.Top+$r.Height/2)); Start-Sleep -Milliseconds 300
          [System.Windows.Forms.SendKeys]::SendWait('^a'); Start-Sleep -Milliseconds 150
          [System.Windows.Forms.SendKeys]::SendWait($value); Start-Sleep -Milliseconds 200
          [System.Windows.Forms.SendKeys]::SendWait('{TAB}'); $done=$true
        }
        Write-Host "SETEDIT $tag type=$ct class=$cls top=$($r.Top) value=$value OK=$done"
        return $done
      }
    }catch{}
  }
  Write-Host "SETEDIT $tag FAILED"; return $false
}

function DumpAllWindows($procId,$tag){
  Write-Host "=== WINDOWS $tag ==="
  try{
    $cond=New-Object System.Windows.Automation.PropertyCondition([System.Windows.Automation.AutomationElement]::ProcessIdProperty,[int]$procId)
    $tops=[System.Windows.Automation.AutomationElement]::RootElement.FindAll([System.Windows.Automation.TreeScope]::Children,$cond)
    foreach($w in $tops){
      try{
        Write-Host "TOPLVL [$($w.Current.ControlType.ProgrammaticName)] name=[$($w.Current.Name)] class=[$($w.Current.ClassName)] rect=$($w.Current.BoundingRectangle) enabled=$($w.Current.IsEnabled) offscreen=$($w.Current.IsOffscreen)"
        $n=0
        foreach($e in $w.FindAll([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.Condition]::TrueCondition)){
          try{ $nm=$e.Current.Name; if($nm){ Write-Host "  EL [$($e.Current.ControlType.ProgrammaticName)] name=[$nm] enabled=$($e.Current.IsEnabled) rect=$($e.Current.BoundingRectangle) offscreen=$($e.Current.IsOffscreen)"; $n++ } }catch{}
          if($n -ge 120){ break }
        }
      }catch{}
    }
  }catch{ Write-Host "DUMPWIN_ERR $($_.Exception.Message)" }
}
function DumpHotFolderLogs($tag){
  Write-Host "=== HF LOGS $tag ==="
  $hfLogDir=Join-Path $env:LOCALAPPDATA 'ABBYY\FineReader\16\HotFolder'
  if(Test-Path $hfLogDir){
    $dest=Join-Path $root 'hotfolder_logs'; New-Item -ItemType Directory -Force -Path $dest | Out-Null
    foreach($f in Get-ChildItem $hfLogDir -Recurse -File -ErrorAction SilentlyContinue){
      Write-Host "HFLOGFILE $($f.FullName) size=$($f.Length)"
      $dst=Join-Path $dest ($tag+'_'+$f.Name); Copy-Item $f.FullName $dst -Force -ErrorAction SilentlyContinue
      if($f.Length -lt 200000){ try{ Write-Host "--- $($f.Name) ---"; Get-Content $f.FullName -Tail 80 -ErrorAction SilentlyContinue }catch{} }
    }
  } else { Write-Host "NO_HF_LOG_DIR $hfLogDir" }
}

Get-Process -Name msedge,HotFolder,FineReader -ErrorAction SilentlyContinue | ForEach-Object { try{$_.Kill()}catch{} }
Start-Sleep -Seconds 1
$p=$null
try {
  $dir=(Get-Content (Join-Path $env:RUNNER_TEMP 'fr_dir.txt') -Raw).Trim()
  $p=Start-Process -FilePath (Join-Path $dir 'HotFolder.exe') -PassThru
  Start-Sleep -Seconds 3
  $p.Refresh(); $h=[W11]::Find([uint32]$p.Id,'ABBYY Hot Folder')
  if($h -eq [IntPtr]::Zero){ Write-Host 'HOTFOLDER_WINDOW_NOT_FOUND'; exit 1 }
  [W11]::MoveWindow($h,0,0,1024,700,$true)|Out-Null; [W11]::ShowWindow($h,3)|Out-Null; [W11]::SetForegroundWindow($h)|Out-Null
  Start-Sleep -Seconds 1
  $rootEl=[System.Windows.Automation.AutomationElement]::FromHandle($h)
  ClickName $rootEl 'New' | Out-Null; Start-Sleep -Seconds 2
  ClickName $rootEl 'Run once' | Out-Null; Start-Sleep -Milliseconds 500
  ClickName $rootEl 'File from folder' | Out-Null; Start-Sleep -Seconds 2
  SetEditByTop $rootEl 298 $inDir 'INPUT_FOLDER' | Out-Null; Start-Sleep -Milliseconds 700
  ClickName $rootEl 'Process document' | Out-Null; Start-Sleep -Seconds 1
  ClickName $rootEl 'Save results' | Out-Null; Start-Sleep -Milliseconds 800
  [W11]::Click(200,583); Start-Sleep -Seconds 2
  SetEditByTop $rootEl 416 $outDir 'OUTPUT_FOLDER' | Out-Null; Start-Sleep -Milliseconds 400
  SetEditByTop $rootEl 489 'HFResult' 'FILE_NAME' | Out-Null; Start-Sleep -Milliseconds 500
  Shot 'hf_config.png' | Out-Null
  $toast=[W11]::CloseWindows('Startup App Notification'); Write-Host "TOAST_CLOSED=$toast"; Start-Sleep -Milliseconds 800
  $clickedCreate=$false
  foreach($e in $rootEl.FindAll([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.Condition]::TrueCondition)){
    try{
      $nm=$e.Current.Name
      if($nm -match '(?i)^Create\s*Task$'){
        $r=$e.Current.BoundingRectangle
        Write-Host "FOUND CreateTask ctrl=$($e.Current.ControlType.ProgrammaticName) rect=$r enabled=$($e.Current.IsEnabled)"
        try{ $inv=$e.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern); $inv.Invoke(); Write-Host 'CLICK CreateTask via UIA Invoke'; $clickedCreate=$true; break }catch{ Write-Host "CREATE_INVOKE_FAIL $($_.Exception.Message)" }
      }
    }catch{}
  }
  if(-not $clickedCreate){
    $safe=$false
    for($wt=0;$wt -lt 45;$wt++){
      $wp=[W11]::WindowPidAt(765,626)
      if($wp -eq [uint32]$p.Id){ $safe=$true; break }
      Write-Host "CREATE_BTN_OVERLAY pid=$wp waitSec=$wt"
      Start-Sleep -Seconds 1
    }
    Write-Host "CREATE_BTN_READY=$safe"
    [W11]::Click(765,626)
    Write-Host 'CLICK CreateTask physical'
  }
  Start-Sleep -Seconds 3
  Shot 'hf_created.png' | Out-Null
  DumpAllWindows $p.Id 'after_create'
  DumpHotFolderLogs 'after_create'
  # 选中新建的任务，若 Start Now 可用则立即运行
  $taskItem=FindName $rootEl 'My Task'
  if($taskItem){ try{ Write-Host "SELECT_TASK rect=$($taskItem.Current.BoundingRectangle)"; $r=$taskItem.Current.BoundingRectangle; [W11]::Click([int]($r.Left+$r.Width/2),[int]($r.Top+$r.Height/2)); Start-Sleep -Seconds 1 }catch{} }
  Write-Host '=== UIA AFTER CREATE ==='
  foreach($e in $rootEl.FindAll([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.Condition]::TrueCondition)){ try{ $nm=$e.Current.Name; if($nm -match 'Start Now|Start on Schedule|My Task|Hot Folder|Run once|Stop|Log|Error'){ Write-Host "UI [$(($e.Current.ControlType.ProgrammaticName))] name=[$nm] rect=$($e.Current.BoundingRectangle) enabled=$($e.Current.IsEnabled)" } }catch{} }
  $sn=FindName $rootEl 'Start Now'
  if($sn -and $sn.Current.IsEnabled){ Write-Host 'START_NOW_ENABLED'; ClickName $rootEl 'Start Now' | Out-Null } else { Write-Host "START_NOW_STATE enabled=$(if($sn){$sn.Current.IsEnabled}else{'missing'})" }
  $found=$null
  for($i=0;$i -lt 60;$i++){
    Start-Sleep -Seconds 1
    $files=@(Get-ChildItem $outDir -Recurse -File -ErrorAction SilentlyContinue)
    if($files.Count -gt 0){ $found=$files; Write-Host "OUTPUT_FOUND_AFTER=${i}s"; break }
    if($i -eq 10 -or $i -eq 30){ Shot ("hf_wait${i}.png") | Out-Null }
  }
  Shot 'hf_final.png' | Out-Null
  DumpAllWindows $p.Id 'final'
  DumpHotFolderLogs 'final'
  Write-Host '=== OUTPUT FILES ==='
  $files=@(Get-ChildItem $outDir -Recurse -File -ErrorAction SilentlyContinue)
  if($files.Count -eq 0){ Write-Host 'NO_OUTPUT_FILES' } else {
    foreach($f in $files){ Write-Host ("OUTFILE {0} size={1}" -f $f.FullName,$f.Length) }
    $docx=$files | Where-Object { $_.Extension -eq '.docx' } | Select-Object -First 1
    if($docx){
      try{
        $zip=[System.IO.Compression.ZipFile]::OpenRead($docx.FullName)
        $entry=$zip.Entries | Where-Object { $_.FullName -eq 'word/document.xml' } | Select-Object -First 1
        $sr=New-Object System.IO.StreamReader($entry.Open())
        [xml]$xml=$sr.ReadToEnd(); $sr.Close(); $zip.Dispose()
        $text=($xml.GetElementsByTagName('w:t') | ForEach-Object { $_.InnerText }) -join ''
        Write-Host "DOCX_TEXT=[$text]"
        if($text -notmatch 'HOTFOLDER|PAGE'){ Write-Host 'HOTFOLDER_TEXT_CHECK_FAIL'; exit 1 }
      }catch{ Write-Host "DOCX_PARSE_ERR $($_.Exception.Message)" }
    }
  }
  Write-Host '=== UIA FINAL ==='
  foreach($e in $rootEl.FindAll([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.Condition]::TrueCondition)){ try{ $nm=$e.Current.Name; if($nm -match 'My Task|Completed|Error|Run|Log|Remaining|stopped|limit|Pages processed'){ Write-Host "UIF [$(($e.Current.ControlType.ProgrammaticName))] name=[$nm] rect=$($e.Current.BoundingRectangle) enabled=$($e.Current.IsEnabled)" } }catch{} }
  if($files.Count -eq 0){ Write-Host 'HOTFOLDER_NO_OUTPUT'; exit 1 }
  exit 0
} finally {
  if($p -and -not $p.HasExited){ try{$p.Kill()}catch{} }
  Get-Process -Name HotFolder -ErrorAction SilentlyContinue | ForEach-Object { try{$_.Kill()}catch{} }
}
