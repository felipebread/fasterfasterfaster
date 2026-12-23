param([ValidateSet('release','test')][string]$Mode='release', [string]$Compiler='')
$ErrorActionPreference='Stop'
if (!$Compiler) { $Compiler=(Get-Command zig -ErrorAction Stop).Source }
$env:ZIG_GLOBAL_CACHE_DIR=Join-Path $PSScriptRoot 'build\zig-global'
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $PSScriptRoot 'build\zig-local'
$target=Join-Path $PSScriptRoot "build\$Mode"
New-Item -ItemType Directory -Force -Path $target | Out-Null
$source=Join-Path $PSScriptRoot 'src\wall.c'
$flags=@('-std=c11','-O2','-fno-strict-aliasing','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-s','-shared','-target','x86-windows-gnu')
Push-Location $target
try {
    if($Mode -eq 'test') {
        $testFlags=@($flags | Where-Object {$_ -ne '-shared'})
        $testSource=Join-Path $PSScriptRoot 'src\options_test.c'
        & $Compiler cc @testFlags $testSource -o 'options_test.exe'
        if ($LASTEXITCODE) { throw "Test build failed with code $LASTEXITCODE" }
        & (Join-Path $target 'options_test.exe')
        if ($LASTEXITCODE) { throw "Tests failed with code $LASTEXITCODE" }
        return
    }
    & $Compiler cc @flags $source -o 'FasterFasterFaster.dll' -luser32 -lbcrypt
    if ($LASTEXITCODE) { throw "Build failed with code $LASTEXITCODE" }
    Copy-Item -LiteralPath '.\FasterFasterFaster.dll' -Destination '.\FasterFasterFaster.asi' -Force
    Get-FileHash -LiteralPath '.\FasterFasterFaster.asi' | Format-List
} finally { Pop-Location }
