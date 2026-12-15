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
    $consoleSources = @($sources | Where-Object { $_ -notlike '*HangulRoundTripTests.cpp*' })
    $consoleSources += '"' + (Join-Path $repo 'Source\main.cpp') + '"'
    $consoleCommand = 'call "' + $vcvars + '" >nul && cd /d "' + $buildDirectory +
        '" && cl /nologo /EHsc /std:c++17 /utf-8 /O2 ' + ($consoleSources -join ' ') +
        ' /Fe:ConsoleTests.exe'
    & $env:ComSpec /d /c $consoleCommand
    if ($LASTEXITCODE -ne 0) { throw 'Console test build failed.' }

    function Invoke-ConsoleTest([byte[]]$inputBytes) {
        $start = New-Object System.Diagnostics.ProcessStartInfo
        $start.FileName = Join-Path $buildDirectory 'ConsoleTests.exe'
        $start.WorkingDirectory = $repo
        $start.UseShellExecute = $false
        $start.RedirectStandardInput = $true
        $start.RedirectStandardOutput = $true
        $start.RedirectStandardError = $true
        $start.StandardOutputEncoding = New-Object System.Text.UTF8Encoding($false, $true)
        $process = [System.Diagnostics.Process]::Start($start)
        try {
            $process.StandardInput.BaseStream.Write($inputBytes, 0, $inputBytes.Length)
            $process.StandardInput.Close()
            $output = $process.StandardOutput.ReadToEnd()
            $errorOutput = $process.StandardError.ReadToEnd()
            $process.WaitForExit()
            return @{ Output = $output; ErrorOutput = $errorOutput; ExitCode = $process.ExitCode }
        }
        finally { $process.Dispose() }
    }

    $utf8 = New-Object System.Text.UTF8Encoding($false, $true)
    $multiply = [string][char]0x00D7
    $koreanResult = [string][char]0x314B
    $console = Invoke-ConsoleTest ($utf8.GetBytes($multiply + "`n"))
    $output = $console.Output.Replace("`r`n", "`n")
    if ($console.ExitCode -ne 0 -or
        ($output -ne "- . . -`nX`n" -and $output -ne "- . . -`n$koreanResult`n")) {
        throw "UTF-8 console conversion failed: $($console.ErrorOutput)"
    }
    $console = Invoke-ConsoleTest ($utf8.GetBytes("`n"))
    if ($console.ExitCode -ne 0 -or $console.Output.Replace("`r`n", "`n") -ne "`n`n") {
        throw 'Empty console input failed.'
    }
    $console = Invoke-ConsoleTest ([byte[]](0xC3, 0x0A))
    if ($console.ExitCode -eq 0 -or $console.ErrorOutput -notmatch 'Invalid UTF-8') {
        throw 'Invalid UTF-8 console input was not rejected.'
    }
    Write-Output 'PASS: UTF-8 console input, output, empty input, and invalid input.'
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
