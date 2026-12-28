param([Parameter(Mandatory=$true)][string]$Output)
$ErrorActionPreference = 'Stop'
$release = (Resolve-Path -LiteralPath "$PSScriptRoot/../out/release").Path
$root = (New-Item -ItemType Directory -Path $Output).FullName
$portable = Join-Path $root 'Portable preview'
$installed = Join-Path $root 'Extracted preview'
$setup = Join-Path $release 'PistonWorksSetup.exe'
Expand-Archive -LiteralPath "$release/PistonWorks-portable.zip" -DestinationPath $portable
function Invoke-PreviewExtraction {
    $process = Start-Process -FilePath $setup -WindowStyle Hidden -Wait -PassThru -ArgumentList @('--extract',('"' + $installed + '"'))
    return $process.ExitCode
}
if ((Invoke-PreviewExtraction) -ne 0) { throw 'Installer extraction failed' }
if ((Invoke-PreviewExtraction) -eq 0) { throw 'Installer accepted an existing destination' }
$expected = @{
    'PistonWorks.exe' = "$release/PistonWorks.exe"
    'Third-party notices.txt' = "$release/Third-party notices.txt"
    'Getting started.txt' = "$PSScriptRoot/Getting started.txt"
}
foreach ($path in @($portable, $installed)) {
    if (@(Get-ChildItem -Force -LiteralPath $path).Count -ne $expected.Count) { throw 'Unexpected package contents' }
    foreach ($name in $expected.Keys) {
        $item = Join-Path $path $name
        if ((Get-FileHash -LiteralPath $item).Hash -ne (Get-FileHash -LiteralPath $expected[$name]).Hash) {
            throw "Mismatched file in $path / $name"
        }
    }
    Push-Location -LiteralPath $path
    try {
        foreach ($arg in @('--version','--probe','--smoke')) {
            & .\PistonWorks.exe $arg
            if ($LASTEXITCODE -ne 0) { throw "Launch failed for $arg" }
        }
    } finally {
        Pop-Location
    }
}
Write-Output 'Portable and installed files match the build. Startup, graphics and workbench checks passed.'
