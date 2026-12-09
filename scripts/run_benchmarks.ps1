# ============================================================================
# run_benchmarks.ps1
# Programmer: Michael Soto
# Date: November 18, 2026
# Version: 2.4.4
# Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
#
# Intent:
#   Run every measurement program and save the results under docs/evidence, so each number
#   in the README and the narrative can be traced to a file and regenerated.
#
# Decision:
#   The script only runs programs that the msvc-release and msvc-debug presets already
#   built; it does not build anything itself, so it never needs the compiler environment.
#   The recursion probe runs once per chain length as its own process, because a stack
#   overflow ends the process and its exit code is the result being recorded.
#
# Usage (from the repository root, after building both presets):
#   powershell -ExecutionPolicy Bypass -File scripts\run_benchmarks.ps1
# ============================================================================
# Stop at the first error, and find every folder from the repository root.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$release = Join-Path $root 'build\msvc-release'
$debug = Join-Path $root 'build\msvc-debug'
$evidence = Join-Path $root 'docs\evidence'
New-Item -ItemType Directory -Force $evidence | Out-Null

# Write text with LF line endings and no byte order mark, matching the rest of the repository.
function Save-Text([string]$Path, [string[]]$Lines) {
    $text = ($Lines -join "`n") + "`n"
    [System.IO.File]::WriteAllText($Path, $text, (New-Object System.Text.UTF8Encoding($false)))
}

# The three timing programs print CSV or JSON; each output is saved as one evidence file.
Write-Host 'Data structure benchmark (about two minutes)...'
Save-Text (Join-Path $evidence 'benchmark_structures.csv') (& (Join-Path $release 'structures.exe'))

Write-Host 'Graph scaling benchmark...'
Save-Text (Join-Path $evidence 'benchmark_graph.csv') (& (Join-Path $release 'graph_scaling.exe'))

Write-Host 'Semester plan quality (216,000 catalogs)...'
Save-Text (Join-Path $evidence 'plan_quality.json') (& (Join-Path $release 'plan_quality.exe'))

Write-Host 'Recursion probe...'
# The probe's result is its exit code, so it runs once per chain length in each build.
$probe = @('# Recursive three-color DFS on a chain of N courses, one process per run.',
           '# Exit code 0x00000000 = finished; 0xC00000FD = stack overflow (Windows, 1 MiB default stack).',
           'build,chain_length,exit_code')
foreach ($build in @(@{ Name = 'Debug'; Dir = $debug }, @{ Name = 'Release'; Dir = $release })) {
    $exe = Join-Path $build.Dir 'recursion_probe.exe'
    foreach ($n in 1000, 5000, 10000, 15000, 20000, 25000, 30000, 50000, 100000) {
        # Discard the probe's output; only the exit code is recorded, in hexadecimal.
        & $exe $n *> $null
        $probe += ('{0},{1},0x{2:X8}' -f $build.Name, $n, $LASTEXITCODE)
    }
}
Save-Text (Join-Path $evidence 'recursion_probe.csv') $probe

# Record the machine the numbers came from, since timings only compare on the same machine.
$cpu = (Get-CimInstance Win32_Processor).Name.Trim()
$memory = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB)
$os = (Get-CimInstance Win32_OperatingSystem).Caption
Save-Text (Join-Path $evidence 'machine.txt') @(
    "Measured on: $(Get-Date -Format 'yyyy-MM-dd')",
    "Processor: $cpu",
    "Memory: $memory GB",
    "Operating system: $os",
    'Build: msvc-release preset (MSVC, /O2), one thread')
Write-Host "Saved to $evidence"
