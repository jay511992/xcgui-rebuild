param([ValidateSet('census', 'checks', 'assign', 'validate')][string]$Mode = 'census')
$ErrorActionPreference = 'Stop'
[Console]::InputEncoding = [System.Text.UTF8Encoding]::new($false)
[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
$env:PYTHONUTF8 = '1'
$env:PYTHONIOENCODING = 'utf-8'
$env:PYTHONDONTWRITEBYTECODE = '1'
$auditPython = 'C:\Program Files\Python314\python.exe'
if (-not (Test-Path -LiteralPath $auditPython -PathType Leaf)) {
    throw "Verified local Python is missing: $auditPython"
}
if ($Mode -eq 'assign') {
    & $auditPython -B (Join-Path $PSScriptRoot 'assign-backlog.py')
} elseif ($Mode -eq 'validate') {
    & $auditPython -B (Join-Path $PSScriptRoot 'validate-plan.py')
} else {
    & $auditPython -B (Join-Path $PSScriptRoot 'audit-state.py') $Mode
}
exit $LASTEXITCODE
