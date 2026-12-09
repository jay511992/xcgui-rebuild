[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release',
    [string]$BuildDirectory = (Join-Path $PSScriptRoot '.scratch/public-build')
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
$env:PYTHONUTF8 = '1'
$build = [IO.Path]::GetFullPath($BuildDirectory)
$dist = Join-Path $PSScriptRoot 'dist/x64'
$cmake = (Get-Command cmake.exe -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source

& $cmake -S $PSScriptRoot -B $build -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed ($LASTEXITCODE)." }
& $cmake --build $build --config $Configuration --target xcgui_ordinal_load_test xcgui_ease_test --parallel
if ($LASTEXITCODE -ne 0) { throw "CMake build failed ($LASTEXITCODE)." }

$output = Join-Path $build $Configuration
$smokes = @('xcgui_ordinal_load_test.exe', 'xcgui_ease_test.exe')
New-Item -ItemType Directory -Path $dist -Force | Out-Null
foreach ($name in (@('XCGUI_rebuilt.dll', 'XCGUI_rebuilt.lib') + $smokes)) {
    [IO.File]::Copy((Join-Path $output $name), (Join-Path $dist $name), $true)
}
foreach ($name in @('xcgui_rebuild.h', 'xcgui_temp.h', 'xcgui_undocumented.h')) {
    [IO.File]::Copy((Join-Path $PSScriptRoot "include/$name"), (Join-Path $dist $name), $true)
}
foreach ($name in $smokes) {
    $log = Join-Path $build ([IO.Path]::GetFileNameWithoutExtension($name) + '.log')
    & (Join-Path $dist $name) 2>&1 | Set-Content -LiteralPath $log -Encoding utf8
    if ($LASTEXITCODE -ne 0) { throw "$name failed ($LASTEXITCODE); see $log." }
    Select-String -LiteralPath $log -Pattern '^RESULT=' | ForEach-Object { Write-Host $_.Line }
}
Write-Host "Package: $dist"
