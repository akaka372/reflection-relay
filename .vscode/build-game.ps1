$ErrorActionPreference = 'Stop'

$project = Split-Path -Parent $PSScriptRoot
$compiler = (Get-Command g++.exe -CommandType Application).Source
$toolDirectory = (Split-Path -Parent $compiler).Replace('\', '/')
$easyX = 'third_party/easyx'

Push-Location -LiteralPath $project
try {
    $flags = @(
        "-B$toolDirectory/", '-std=c++20', '-O2', '-static', '-mwindows',
        '-DUNICODE', '-D_UNICODE', '-I', "$easyX/include"
    )
    $libraries = @(
        '-L', "$easyX/lib_mingw_ucrt/x64", '-leasyxw', '-lgdi32',
        '-lmsimg32', '-lgdiplus', '-lole32'
    )
    & $compiler @flags 'relay.cpp' @libraries -o 'ReflectionRelay.exe'
    if ($LASTEXITCODE -ne 0) {
        throw "Reflection Relay build failed (g++ exit code $LASTEXITCODE)."
    }
}
finally {
    Pop-Location
}

