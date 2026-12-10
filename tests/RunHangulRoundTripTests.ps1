$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere)) {
    throw 'Visual Studio with the C++ build tools is required.'
}
$installation = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$installation) {
    throw 'Visual Studio C++ build tools were not found.'
}
$vcvars = Join-Path $installation 'VC\Auxiliary\Build\vcvars64.bat'
$buildDirectory = Join-Path ([IO.Path]::GetTempPath()) ('morseconverter-tests-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $buildDirectory | Out-Null
try {
    $sources = @(Get-ChildItem (Join-Path $repo 'Source') -Recurse -Filter '*.cpp' |
        Where-Object { $_.Name -ne 'main.cpp' } | ForEach-Object { '"' + $_.FullName + '"' })
    $sources += '"' + (Join-Path $repo 'flutter_interface.cpp') + '"'
    $sources += '"' + (Join-Path $PSScriptRoot 'HangulRoundTripTests.cpp') + '"'
    $command = 'call "' + $vcvars + '" >nul && cd /d "' + $buildDirectory +
        '" && cl /nologo /EHsc /std:c++17 /utf-8 /O2 ' + ($sources -join ' ') +
        ' /Fe:HangulRoundTripTests.exe'
    & $env:ComSpec /d /c $command
    if ($LASTEXITCODE -ne 0) { throw 'Regression test build failed.' }
    Push-Location $repo
    try {
        & (Join-Path $buildDirectory 'HangulRoundTripTests.exe')
        if ($LASTEXITCODE -ne 0) { throw 'Regression tests failed.' }
    }
    finally { Pop-Location }
}
finally {
    Remove-Item -LiteralPath $buildDirectory -Recurse -Force
}
