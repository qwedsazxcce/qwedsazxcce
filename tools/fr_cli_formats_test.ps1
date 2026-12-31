$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.IO.Compression.FileSystem

$dir = (Get-Content (Join-Path $env:RUNNER_TEMP 'fr_dir.txt') -Raw).Trim()
$root = Join-Path $env:GITHUB_WORKSPACE 'test_out'
$sdir = Join-Path $root 'component_samples'
New-Item -ItemType Directory -Force -Path $sdir | Out-Null
$ocr = Join-Path $dir 'FineReaderOCR.exe'
$script:pass = 0
$script:fail = 0

function Report($name, $ok, $detail) {
  if ($ok) { $script:pass++; Write-Host "CLI_TEST $name PASS $detail" }
  else { $script:fail++; Write-Host "CLI_TEST $name FAIL $detail" }
}

function MakePng($path, $text, $fontName, $size) {
  $bmp = New-Object System.Drawing.Bitmap 1600, 420
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.Clear([System.Drawing.Color]::White)
  $font = New-Object System.Drawing.Font($fontName, $size, [System.Drawing.FontStyle]::Bold)
  $g.DrawString($text, $font, [System.Drawing.Brushes]::Black, 30, 60)
  $g.Dispose()
  $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
  $bmp.Dispose()
}

function RunOcr($inputFile, $lang, $outFile, $tag, $timeoutSec = 150) {
  Remove-Item -Force $outFile -ErrorAction SilentlyContinue
  $argsList = @($inputFile, '/lang', $lang, '/out', $outFile)
  $p = Start-Process -FilePath $ocr -ArgumentList $argsList -PassThru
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

function Get-FileText($path) {
  try { return [System.IO.File]::ReadAllText($path, [System.Text.Encoding]::UTF8) } catch { return '' }
}

function Check-ZipText($path) {
  try {
    $zip = [System.IO.Compression.ZipFile]::OpenRead($path)
    $text = ''
    foreach ($e in $zip.Entries) {
      if ($e.FullName -match '\.(xml|html|xhtml|txt)$') {
        try {
          $sr = New-Object System.IO.StreamReader($e.Open(), [System.Text.Encoding]::UTF8)
          $part = $sr.ReadToEnd(); $sr.Close()
          if ($part.Length -gt 200000) { $part = $part.Substring(0, 200000) }
          $text += " " + $part
        } catch {}
      }
    }
    $zip.Dispose()
    $plain = ($text -replace '<[^>]+>', ' ' -replace '\s+', ' ').Trim()
    return $plain
  } catch {
    Write-Host "ZIP_PARSE_ERR $path $($_.Exception.Message)"
    return ''
  }
}

$enPng = Join-Path $sdir 'cli_en.png'
MakePng $enPng 'HELLO FINEREADER COMPONENT TEST 2026' 'Arial' 40
Write-Host "SAMPLE $enPng size=$((Get-Item $enPng).Length)"

# 1) Export formats from the same English image
$formats = @(
  @{ n = 'txt';  ext = 'txt';  kind = 'text'; min = 10 },
  @{ n = 'pdf';  ext = 'pdf';  kind = 'pdf';  min = 1000 },
  @{ n = 'docx'; ext = 'docx'; kind = 'zip';  min = 1000 },
  @{ n = 'rtf';  ext = 'rtf';  kind = 'text'; min = 100 },
  @{ n = 'xlsx'; ext = 'xlsx'; kind = 'zip';  min = 1000 },
  @{ n = 'pptx'; ext = 'pptx'; kind = 'zip';  min = 1000 },
  @{ n = 'html'; ext = 'html'; kind = 'text'; min = 100 },
  @{ n = 'epub'; ext = 'epub'; kind = 'zip';  min = 1000 },
  @{ n = 'csv';  ext = 'csv';  kind = 'text'; min = 10 },
  @{ n = 'odt';  ext = 'odt';  kind = 'zip';  min = 1000 },
  @{ n = 'fb2';  ext = 'fb2';  kind = 'text'; min = 100 }
)
$pdfOut = $null
foreach ($f in $formats) {
  $out = Join-Path $sdir ("cli_out_{0}.{1}" -f $f.n, $f.ext)
  $code = RunOcr $enPng 'English' $out ("CLI_OUT_" + $f.n)
  $exists = Test-Path $out
  $size = if ($exists) { (Get-Item $out).Length } else { 0 }
  $ok = ($code -eq 0 -and $exists -and $size -ge $f.min)
  $detail = "exit=$code size=$size"
  if ($ok) {
    if ($f.kind -eq 'pdf') {
      $bytes = [System.IO.File]::ReadAllBytes($out)
      $hdr = [System.Text.Encoding]::ASCII.GetString($bytes[0..3])
      if ($hdr -ne '%PDF') { $ok = $false; $detail += " header=$hdr" }
      $pdfOut = $out
    } elseif ($f.kind -eq 'zip') {
      $plain = Check-ZipText $out
      if ($plain -notmatch 'HELLO|FINEREADER') { $ok = $false; $detail += " text_not_found" }
      else { $detail += " text=ok" }
    } else {
      $plain = Get-FileText $out
      if ($plain -notmatch 'HELLO|FINEREADER') { $ok = $false; $detail += " text_not_found" }
      else { $detail += " text=ok" }
    }
  }
  Report ("export_" + $f.n) $ok $detail
}

# 2) Input formats: PNG, JPEG, BMP, TIFF and PDF
$img = [System.Drawing.Image]::FromFile($enPng)
$jpg = Join-Path $sdir 'cli_in.jpg'; $bmp = Join-Path $sdir 'cli_in.bmp'; $tif = Join-Path $sdir 'cli_in.tiff'
$img.Save($jpg, [System.Drawing.Imaging.ImageFormat]::Jpeg)
$img.Save($bmp, [System.Drawing.Imaging.ImageFormat]::Bmp)
$img.Save($tif, [System.Drawing.Imaging.ImageFormat]::Tiff)
$img.Dispose()
foreach ($it in @(@{n='png';p=$enPng}, @{n='jpg';p=$jpg}, @{n='bmp';p=$bmp}, @{n='tiff';p=$tif})) {
  $out = Join-Path $sdir ("cli_in_{0}.txt" -f $it.n)
  $code = RunOcr $it.p 'English' $out ("CLI_IN_" + $it.n)
  $exists = Test-Path $out
  $size = if ($exists) { (Get-Item $out).Length } else { 0 }
  $text = if ($exists) { Get-FileText $out } else { '' }
  $ok = ($code -eq 0 -and $exists -and $text -match 'HELLO|FINEREADER')
  Report ("input_" + $it.n) $ok ("exit=$code size=$size")
}
if ($pdfOut -and (Test-Path $pdfOut)) {
  $out = Join-Path $sdir 'cli_pdf_input.txt'
  $code = RunOcr $pdfOut 'English' $out 'CLI_IN_PDF'
  $exists = Test-Path $out
  $text = if ($exists) { Get-FileText $out } else { '' }
  $size = if ($exists) { (Get-Item $out).Length } else { 0 }
  $ok = ($code -eq 0 -and $exists -and $text -match 'HELLO|FINEREADER')
  Report 'input_pdf' $ok ("exit=$code size=$size")
} else {
  Report 'input_pdf' $false 'no pdf produced'
}

# 3) Chinese Simplified language pack availability
$langOut = Join-Path $sdir 'cli_lang_zh.txt'
$code = RunOcr $enPng 'ChineseSimplified' $langOut 'CLI_LANG_ZH'
$exists = Test-Path $langOut
$size = if ($exists) { (Get-Item $langOut).Length } else { 0 }
$text = if ($exists) { Get-FileText $langOut } else { '' }
$ok = ($code -eq 0 -and $exists -and $size -gt 5)
if ($ok) { Report 'lang_ChineseSimplified_load' $true ("exit=$code size=$size text=" + ($text -replace "`r?`n", ' ')) }
else { Report 'lang_ChineseSimplified_load' $false ("exit=$code size=$size") }

$fonts = @()
try {
  $fc = New-Object System.Drawing.Text.InstalledFontCollection
  $fonts = @($fc.Families | ForEach-Object { $_.Name })
} catch {}
$cjkFont = $fonts | Where-Object { $_ -match '^(Microsoft YaHei|SimSun|NSimSun|Microsoft JhengHei|MingLiU|Yu Gothic|Malgun Gothic)$' } | Select-Object -First 1
if ($cjkFont) {
  $zhText = -join [char[]](0x4E2D,0x6587,0x8BC6,0x522B,0x6D4B,0x8BD5,0x0032,0x0030,0x0032,0x0036)
  $zhPng = Join-Path $sdir 'cli_zh.png'
  MakePng $zhPng $zhText $cjkFont 44
  $zhOut = Join-Path $sdir 'cli_zh_ocr.txt'
  $zcode = RunOcr $zhPng 'ChineseSimplified' $zhOut 'CLI_ZH_IMAGE'
  $zexists = Test-Path $zhOut
  $zsize = if ($zexists) { (Get-Item $zhOut).Length } else { 0 }
  $ztext = if ($zexists) { Get-FileText $zhOut } else { '' }
  $hasCjk = ($ztext -match '[\u4e00-\u9fff]')
  $zok = ($zcode -eq 0 -and $zexists -and $hasCjk)
  Report 'ocr_chinese_simplified_image' $zok ("font=$cjkFont exit=$zcode size=$zsize text=" + ($ztext -replace "`r?`n", ' '))
} else {
  Write-Host 'CLI_TEST ocr_chinese_simplified_image SKIP no CJK font installed on runner'
}

Write-Host "CLI_FORMATS_PASS=$($script:pass) CLI_FORMATS_FAIL=$($script:fail)"
if ($script:fail -eq 0) {
  Write-Host "COMPONENT FineReaderOCR status=PASS pass=$($script:pass) fail=0"
  exit 0
} else {
  Write-Host "COMPONENT FineReaderOCR status=FAIL pass=$($script:pass) fail=$($script:fail)"
  exit 1
}
