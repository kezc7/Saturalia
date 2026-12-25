# SPDX-License-Identifier: GPL-3.0-or-later
param(
    [string]$Version = '1.0.0',
    [string]$Config = 'Release'
)
$ErrorActionPreference = 'Stop'

$repo = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$buildDir = Join-Path $repo "build\$Config"
$stageDir = Join-Path $repo "releases\staging"
$zipPath = Join-Path $repo "releases\Saturalia-$Version.zip"

$dll = Join-Path $buildDir 'Saturalia.dll'
$pdb = Join-Path $buildDir 'Saturalia.pdb'
$esp = Join-Path $repo 'assets\Saturalia.esp'
$ini = Join-Path $repo 'config\Saturalia.ini'
$readme = Join-Path $repo 'README.md'
$license = Join-Path $repo 'LICENSE'

foreach ($required in $dll, $esp, $ini, $readme, $license) {
    if (!(Test-Path -LiteralPath $required)) {
        throw "[Saturalia] Missing required release artifact: $required"
    }
}

if (Test-Path -LiteralPath $stageDir) {
    Remove-Item -LiteralPath $stageDir -Recurse -Force
}
if (Test-Path -LiteralPath $zipPath) {
    Remove-Item -LiteralPath $zipPath -Force
}

$pluginsDir = Join-Path $stageDir 'SKSE\Plugins'
New-Item -ItemType Directory -Force -Path $pluginsDir | Out-Null

Copy-Item -LiteralPath $esp -Destination (Join-Path $stageDir 'Saturalia.esp')
Copy-Item -LiteralPath $dll -Destination (Join-Path $pluginsDir 'Saturalia.dll')
if (Test-Path -LiteralPath $pdb) {
    Copy-Item -LiteralPath $pdb -Destination (Join-Path $pluginsDir 'Saturalia.pdb')
}
Copy-Item -LiteralPath $ini -Destination (Join-Path $pluginsDir 'Saturalia.ini')
Copy-Item -LiteralPath $readme -Destination (Join-Path $stageDir 'README.md')
Copy-Item -LiteralPath $license -Destination (Join-Path $stageDir 'LICENSE')

Add-Type -AssemblyName System.IO.Compression.FileSystem
[System.IO.Compression.ZipFile]::CreateFromDirectory($stageDir, $zipPath)
Remove-Item -LiteralPath $stageDir -Recurse -Force

Write-Host "[Saturalia] Packaged MO2-ready release archive: $zipPath"
$zip = [System.IO.Compression.ZipFile]::OpenRead($zipPath)
try {
    foreach ($entry in ($zip.Entries | Sort-Object FullName)) {
        Write-Host ("  {0,-40} {1,10:N0} bytes" -f $entry.FullName, $entry.Length)
    }
} finally {
    $zip.Dispose()
}
