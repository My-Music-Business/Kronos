[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$SourceMarkdown,
    [Parameter(Mandatory = $true)]
    [string]$OutputDir,
    [string]$ProductName = "Kronos",
    [string]$GuidePdf = $env:KRONOS_USER_GUIDE_PDF,
    [string]$GuidePdfSha = $env:KRONOS_USER_GUIDE_PDF_SHA256
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

if (-not (Test-Path $SourceMarkdown)) {
    throw "User guide source not found: $SourceMarkdown"
}

if ($guidePdf -or $guidePdfSha) {
    if (-not $guidePdf -or $guidePdfSha -cnotmatch '^[a-f0-9]{64}$' -or
        -not (Test-Path -LiteralPath $guidePdf -PathType Leaf)) {
        throw "Provide the reviewed guide PDF and its lowercase SHA-256 together."
    }
    if ((Get-FileHash -LiteralPath $guidePdf -Algorithm SHA256).Hash.ToLowerInvariant() -cne $guidePdfSha) {
        throw "Reviewed guide PDF checksum mismatch."
    }
}

$sourceDirectory = Split-Path -Parent ((Resolve-Path $SourceMarkdown).Path)
$OutputDir = [System.IO.Path]::GetFullPath($OutputDir)
New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null

$markdownTarget = Join-Path $OutputDir ("{0} User Guide.md" -f $ProductName)
$htmlTarget = Join-Path $OutputDir ("{0} User Guide.html" -f $ProductName)
$textTarget = Join-Path $OutputDir ("{0} User Guide.txt" -f $ProductName)

Copy-Item -Path $SourceMarkdown -Destination $markdownTarget -Force
if ($guidePdf) {
    $pdfTarget = Join-Path $OutputDir ("{0} User Guide.pdf" -f $ProductName)
    Copy-Item -LiteralPath $guidePdf -Destination $pdfTarget -Force
    if ((Get-FileHash -LiteralPath $pdfTarget -Algorithm SHA256).Hash.ToLowerInvariant() -cne $guidePdfSha) {
        throw "Staged guide PDF checksum mismatch."
    }
    # The reviewed PDF is the guide; the old Markdown manual is not shipped beside it.
    Remove-Item -LiteralPath $markdownTarget -Force
    Write-Host "Staged the reviewed user guide PDF."
    return
}

$pandoc = Get-Command pandoc -ErrorAction SilentlyContinue
if ($null -ne $pandoc) {
    & $pandoc.Source $SourceMarkdown "-s" "-o" $htmlTarget
    if ($LASTEXITCODE -ne 0) {
        throw "pandoc failed with exit code $LASTEXITCODE"
    }
}
else {
    Copy-Item -Path $SourceMarkdown -Destination $textTarget -Force

    $sourceText = Get-Content -Raw -Path $SourceMarkdown
    $escaped = [System.Net.WebUtility]::HtmlEncode($sourceText)
    $html = @"
<!doctype html>
<html>
<head>
  <meta charset="utf-8">
  <title>$ProductName User Guide</title>
</head>
<body>
  <pre>$escaped</pre>
</body>
</html>
"@

    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($htmlTarget, $html, $utf8NoBom)
}

$manualScreenshotsSource = Join-Path $sourceDirectory "manual_screenshots"
if (Test-Path $manualScreenshotsSource) {
    $manualScreenshotsTarget = Join-Path $OutputDir "manual_screenshots"
    if (Test-Path $manualScreenshotsTarget) {
        Remove-Item -Recurse -Force -Path $manualScreenshotsTarget
    }

    New-Item -ItemType Directory -Path $manualScreenshotsTarget -Force | Out-Null
    $allowedExtensions = @(".png", ".jpg", ".jpeg", ".gif", ".svg", ".webp")
    Get-ChildItem -Path $manualScreenshotsSource -File -Recurse | Where-Object {
        $allowedExtensions -contains $_.Extension.ToLowerInvariant()
    } | ForEach-Object {
        Copy-Item -Path $_.FullName -Destination (Join-Path $manualScreenshotsTarget $_.Name) -Force
    }
}

Write-Host "Rendered user guide assets in: $OutputDir"
