$ErrorActionPreference = 'Stop'
[Console]::InputEncoding = [System.Text.UTF8Encoding]::new($false)
[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
$planScriptNames = @('inspect-context.ps1', 'run-audit.ps1', 'validate-powershell.ps1')
$planScriptResults = @()
foreach ($planScriptName in $planScriptNames) {
    $planScriptPath = Join-Path $PSScriptRoot $planScriptName
    $planTokens = $null
    $planErrors = $null
    [System.Management.Automation.Language.Parser]::ParseFile($planScriptPath, [ref]$planTokens, [ref]$planErrors) | Out-Null
    if ($planErrors.Count -ne 0) {
        $planErrors | ForEach-Object { Write-Error $_.Message }
        exit 1
    }
    $planScriptResults += [PSCustomObject]@{
        script = $planScriptName
        parse_errors = 0
        sha256 = (Get-FileHash -LiteralPath $planScriptPath -Algorithm SHA256).Hash.ToLowerInvariant()
    }
}
$planSyntaxReport = [PSCustomObject]@{
    status = 'PASS'
    checked_at = [DateTimeOffset]::Now.ToString('o')
    scripts = $planScriptResults
}
$planSyntaxJson = $planSyntaxReport | ConvertTo-Json -Depth 5
[IO.File]::WriteAllText((Join-Path $PSScriptRoot 'powershell-validation.json'), $planSyntaxJson + [Environment]::NewLine, [Text.UTF8Encoding]::new($false))
Write-Output "PASS PowerShell syntax: $($planScriptNames.Count) saved scripts, 0 errors"
exit 0
