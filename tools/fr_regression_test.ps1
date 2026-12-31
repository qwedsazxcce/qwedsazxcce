$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.IO.Compression.FileSystem

$dir = (Get-Content (Join-Path $env:RUNNER_TEMP 'fr_dir.txt') -Raw).Trim()
$root = Join-Path $env:GITHUB_WORKSPACE 'test_out'
$sdir = Join-Path $root 'samples'
New-Item -ItemType Directory -Force -Path $sdir | Out-Null
$ocr = Join-Path $dir 'FineReaderOCR.exe'
$comp = Join-Path $dir 'Comparator.exe'
$script:fail = 0
function Fail($msg) { Write-Host "TEST_FAIL $msg"; $script:fail++ }
function MakePng($path, $lines) {
  $bmp = New-Object System.Drawing.Bitmap 1400, 520
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.Clear([System.Drawing.Color]::White)
  $font = New-Object System.Drawing.Font('Arial', 40, [System.Drawing.FontStyle]::Bold)
  $y = 40
  foreach ($line in $lines) {
    $g.DrawString($line, $font, [System.Drawing.Brushes]::Black, 40, $y)
    $y += 110
  }
  $g.Dispose()
  $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
  $bmp.Dispose()
  Write-Host "SAMPLE $path size=$((Get-Item $path).Length)"
}
MakePng (Join-Path $sdir 'sample.png') @('HELLO FINEREADER 12.64 TEST', 'OCR WORKS 2026-12-31', 'The quick brown fox jumps over the lazy dog.')
MakePng (Join-Path $sdir 'sample2.png') @('HELLO FINEREADER 12.64 TEST', 'COMPARATOR SECOND DOCUMENT', 'Page one changed line for compare.')
MakePng (Join-Path $sdir 'page1.png') @('HOTFOLDER PAGE 1', 'HELLO HOTFOLDER TEST', 'First page text for export.')
MakePng (Join-Path $sdir 'page2.png') @('HOTFOLDER PAGE 2', 'SECOND PAGE CONTENT', 'Second page text for export.')
MakePng (Join-Path $sdir 'page3.png') @('HOTFOLDER PAGE 3', 'THIRD PAGE CONTENT', 'Third page text for export.')

function RunWait($exe, $argList, $timeoutSec, $tag) {
  $p = Start-Process -FilePath $exe -ArgumentList $argList -PassThru
  $sw = [System.Diagnostics.Stopwatch]::StartNew()
  while (-not $p.HasExited -and $sw.Elapsed.TotalSeconds -lt $timeoutSec) { Start-Sleep -Milliseconds 500 }
  if (-not $p.HasExited) {
    Write-Host "${tag}_TIMEOUT after ${timeoutSec}s"
    try { $p.Kill() } catch {}
    return -999
  }
  Write-Host "${tag}_EXIT=$($p.ExitCode) elapsed=$([int]$sw.Elapsed.TotalSeconds)s"
  return $p.ExitCode
}

# 1) FineReaderOCR text + PDF outputs
$txtOut = Join-Path $sdir 'ocr_out.txt'
Remove-Item -Force $txtOut -ErrorAction SilentlyContinue
RunWait $ocr @((Join-Path $sdir 'sample.png'), '/lang', 'English', '/out', $txtOut, '/report', (Join-Path $sdir 'ocr_report.txt')) 120 'OCR_TXT' | Out-Null
if (-not (Test-Path $txtOut) -or (Get-Item $txtOut).Length -lt 5) { Fail 'OCR text output missing' }
else {
  $txt = (Get-Content $txtOut -Raw -Encoding UTF8).Trim()
  Write-Host "OCR_TEXT=[$($txt -replace "`r?`n", ' | ')]"
  if ($txt -notmatch 'HELLO|FINEREADER|OCR') { Fail 'OCR text content unexpected' }
}
$pdf1 = Join-Path $sdir 'ocr_out.pdf'
$pdf2 = Join-Path $sdir 'ocr_out2.pdf'
Remove-Item -Force $pdf1, $pdf2 -ErrorAction SilentlyContinue
RunWait $ocr @((Join-Path $sdir 'sample.png'), '/lang', 'English', '/out', $pdf1) 120 'OCR_PDF1' | Out-Null
RunWait $ocr @((Join-Path $sdir 'sample2.png'), '/lang', 'English', '/out', $pdf2) 120 'OCR_PDF2' | Out-Null
foreach ($f in @($pdf1, $pdf2)) {
  if (-not (Test-Path $f) -or (Get-Item $f).Length -lt 1000) { Fail "OCR PDF missing/small: $f" } else { Write-Host "PDF_OK $f size=$((Get-Item $f).Length)" }
}

function TestCompareSave($name, $file1, $file2, $outFile, $mode, $timeoutSec, $required) {
  Remove-Item -Force $outFile -ErrorAction SilentlyContinue
  $args = @('/compare', "/file1:$file1", "/file2:$file2", '/lang:English', '/recMode:AutoChoose', "/saveFile:$outFile", "/saveMode:$mode")
  Write-Host "CMP_${name}_ARGS=$($args -join ' ')"
  $p = Start-Process -FilePath $comp -ArgumentList $args -PassThru
  $seen = $false
  for ($i = 0; $i -lt $timeoutSec; $i++) {
    Start-Sleep -Seconds 1
    if (Test-Path $outFile) { $seen = $true; Start-Sleep -Seconds 1; break }
    if ($p.HasExited) { break }
  }
  $exists = Test-Path $outFile
  $size = if ($exists) { (Get-Item $outFile).Length } else { 0 }
  Write-Host "CMP_${name}_EXISTS=$exists SIZE=$size PROC_EXITED=$($p.HasExited) TITLE=[$($p.MainWindowTitle)]"
  if ($exists -and $size -gt 1000) {
    try {
      $zip = [System.IO.Compression.ZipFile]::OpenRead($outFile)
      $entry = $zip.Entries | Where-Object { $_.FullName -eq 'word/document.xml' } | Select-Object -First 1
      if ($entry) {
        $sr = New-Object System.IO.StreamReader($entry.Open())
        $xml = $sr.ReadToEnd(); $sr.Close(); $zip.Dispose()
        $plain = ($xml -replace '<[^>]+>', ' ' -replace '\s+', ' ').Trim()
        Write-Host "CMP_${name}_DOC_TEXT=[$($plain.Substring(0, [Math]::Min(500, $plain.Length)))]"
        if ($plain -notmatch 'HELLO|FINEREADER|COMPARATOR|OCR') { if ($required) { Fail "Comparator output text unexpected ($name)" } }
      } else { $zip.Dispose() }
    } catch { Write-Host "CMP_${name}_PARSE_ERR $($_.Exception.Message)" }
  } else {
    if ($required) { Fail "Comparator save missing ($name)" } else { Write-Host "CMP_${name}_OPTIONAL_MISSING" }
  }
  Get-Process -Name Comparator -ErrorAction SilentlyContinue | ForEach-Object { try { $_.Kill() } catch {} }
  Start-Sleep -Seconds 1
}

if ((Test-Path $pdf1) -and (Test-Path $pdf2)) {
  TestCompareSave 'word_pdf' $pdf1 $pdf2 (Join-Path $sdir 'compare_word.docx') 'Word' 45 $true
  TestCompareSave 'pdf_pdf' $pdf1 $pdf2 (Join-Path $sdir 'compare.pdf') 'PdfDocument1' 30 $false
}
TestCompareSave 'word_png' (Join-Path $sdir 'sample.png') (Join-Path $sdir 'sample2.png') (Join-Path $sdir 'compare_png.docx') 'Word' 35 $false

Write-Host "REGRESSION_FAILURES=$script:fail"
Get-ChildItem $sdir -File | Select-Object Name, Length | Format-Table -AutoSize
if ($script:fail -gt 0) { exit 1 }
exit 0
