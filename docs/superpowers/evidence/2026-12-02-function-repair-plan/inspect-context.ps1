param(
    [ValidateSet('state', 'checks', 'architecture', 'gdiplus', 'recovery')]
    [string]$Section = 'state'
)

$ErrorActionPreference = 'Stop'
[Console]::InputEncoding = [System.Text.UTF8Encoding]::new($false)
[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
$env:PYTHONUTF8 = '1'
$env:PYTHONIOENCODING = 'utf-8'
$projectRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..\..'))
$workspaceRoot = [IO.Path]::GetFullPath((Join-Path $projectRoot '..'))
$sections = @{
    state = @(
        'README.md', 'docs\PROGRESS.md', 'docs\HANDOFF.md', 'docs\PLAN.md',
        'docs\COVERAGE.md', 'docs\VERIFICATION.md',
        '.scratch\sdd-20261201-gdiplus\progress.md',
        '.scratch\sdd-20261201-gdiplus\followup-survey.md'
    )
    checks = @(
        'tools\build_full_inventory.py', 'tools\check_binary.py',
        'tools\check_coverage.py', 'tools\check_abi.py',
        'tools\check_full_exports.py', 'tools\api_catalog.py',
        'tools\check_preservation.py'
    )
    architecture = @(
        'CMakeLists.txt', 'build.ps1', 'src\object_model.h',
        'src\object_model.cpp', 'src\window_core.cpp',
        'src\draw_core.cpp'
    )
    gdiplus = @(
        'docs\superpowers\specs\2026-12-01-gdiplus-exports-design.md',
        'docs\superpowers\plans\2026-12-01-gdiplus-exports.md',
        'docs\EVIDENCE-XDRAW-GDIPLUS.md',
        '.scratch\sdd-20261201-gdiplus\task-1-report.md',
        '.scratch\sdd-20261201-gdiplus\implementation\tom-progress.md',
        '.scratch\sdd-20261201-gdiplus\task-2-brief.md'
    )
    recovery = @(
        '..\xcgui_recovered\README.md',
        '..\xcgui_recovered\UNRECOVERED.md',
        '..\xcgui_recovered\verify_recovery.py'
    )
}

try {
    foreach ($relativePath in $sections[$Section]) {
        $targetPath = [IO.Path]::GetFullPath((Join-Path $projectRoot $relativePath))
        if (-not $targetPath.StartsWith($workspaceRoot, [StringComparison]::OrdinalIgnoreCase)) {
            throw "Read target escapes workspace: $targetPath"
        }
        Write-Output "FILE: $relativePath"
        if (Test-Path -LiteralPath $targetPath -PathType Leaf) {
            $contentLines = @(Get-Content -LiteralPath $targetPath -Encoding UTF8)
            $lineLimit = switch ($relativePath) {
                'README.md' { 42 }
                'docs\COVERAGE.md' { 36 }
                'docs\VERIFICATION.md' { 72 }
                'src\draw_core.cpp' { 160 }
                default { 260 }
            }
            if ($contentLines.Count -gt $lineLimit) {
                $contentLines | Select-Object -First $lineLimit
                Write-Output "OMITTED: remaining lines ($($contentLines.Count - $lineLimit)); use targeted reads."
            } else {
                $contentLines
            }
        } else {
            Write-Output 'MISSING'
        }
    }
    exit 0
} catch {
    Write-Error $_
    exit 1
}
