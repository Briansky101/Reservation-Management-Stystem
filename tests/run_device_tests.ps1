# Run from PowerShell with MinGW g++ on PATH. Each suite has its own main().
param([string]$IncludeDir)

$ErrorActionPreference = 'Stop'
$previousEncoding = [Console]::OutputEncoding
$build = Join-Path ([IO.Path]::GetTempPath()) ("device-check-" + [guid]::NewGuid())
$cases = [ordered]@{
    list  = 'tests/support/device_list_reference.cpp tests/device_list_test.cpp'
    query = 'src/device.cpp tests/device_query_test.cpp'
    edit  = 'src/device.cpp src/device_edit.cpp tests/support/device_list_reference.cpp tests/device_edit_test.cpp'
    sort  = 'src/device.cpp tests/device_sort_test.cpp'
}

Push-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
try {
    [Console]::OutputEncoding = [Text.Encoding]::UTF8
    if (!$IncludeDir) {
        if (Test-Path -LiteralPath 'src/common.h') { $IncludeDir = 'src' }
        else { $IncludeDir = 'tests/support' }
    }
    $header = Get-Item -LiteralPath (Join-Path $IncludeDir 'common.h')
    if ((Test-Path -LiteralPath 'src/common.h') -and
        ($header.FullName -ne (Get-Item -LiteralPath 'src/common.h').FullName)) {
        throw 'Use src/common.h for all modules to avoid mixed definitions.'
    }

    New-Item -ItemType Directory -Path $build | Out-Null
    foreach ($name in $cases.Keys) {
        $exe = Join-Path $build "$name.exe"
        $files = $cases[$name].Split(' ')
        g++ -std=c++11 -Wall -Wextra -Werror -I $IncludeDir @files -o $exe
        if ($LASTEXITCODE -ne 0) { throw "Build failed: $name" }
        & $exe
        if ($LASTEXITCODE -ne 0) { throw "Check failed: $name" }
    }
} finally {
    [Console]::OutputEncoding = $previousEncoding
    Pop-Location
    foreach ($name in $cases.Keys) {
        $exe = Join-Path $build "$name.exe"
        if (Test-Path -LiteralPath $exe) { Remove-Item -LiteralPath $exe }
    }
    if (Test-Path -LiteralPath $build) { [IO.Directory]::Delete($build) }
}
