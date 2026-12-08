#Requires -Version 5.1
[CmdletBinding()]
param(
    [switch] $Force
)

$ErrorActionPreference = "Stop"

$Root      = Split-Path -Parent $PSScriptRoot
$VendorDir = Join-Path $Root "vendor"

# Helpers

function Get-Dependency {
    param(
        [Parameter(Mandatory)] [string] $Name,
        [Parameter(Mandatory)] [string] $Url,
        [Parameter(Mandatory)] [string] $Ref,
        [switch] $Recursive,
        [switch] $Shallow
    )

    $target = Join-Path $VendorDir $Name
    $marker = Join-Path $target ".niix-ref"

    if ((Test-Path $marker) -and ((Get-Content $marker -TotalCount 1) -eq $Ref) -and -not $Force) {
        Write-Host "[skip] vendor/$Name is at $Ref" -ForegroundColor DarkGray
        return
    }

    if (Test-Path $target) {
        Write-Host "[update] vendor/$Name -> $Ref" -ForegroundColor Cyan
        Remove-Item -Recurse -Force $target
    }
    else {
        Write-Host "[clone] vendor/$Name ($Ref)" -ForegroundColor Cyan
    }

    if ($Shallow) {
        git -c advice.detachedHead=false clone --quiet --depth 1 --branch $Ref $Url $target
        if ($LASTEXITCODE -ne 0) { throw "Could not clone $Url ($Ref)" }
    }
    else {
        git clone --quiet $Url $target
        if ($LASTEXITCODE -ne 0) { throw "Could not clone $Url" }

        git -C $target -c advice.detachedHead=false checkout --quiet $Ref
        if ($LASTEXITCODE -ne 0) { throw "Could not check out $Ref in vendor/$Name" }
    }

    if ($Recursive) {
        git -C $target submodule update --init --recursive --depth 1
        if ($LASTEXITCODE -ne 0) { throw "Could not fetch the submodules of vendor/$Name" }
    }

    Set-Content -Path $marker -Value $Ref
}

# Sources

if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    throw "git is required but was not found on PATH."
}

New-Item -ItemType Directory -Force -Path $VendorDir | Out-Null

foreach ($stale in @("antlr4", "crashpad")) {
    $path = Join-Path $VendorDir $stale
    if (Test-Path $path) { Remove-Item -Recurse -Force $path }
}

Get-Dependency -Name "wx"    -Url "https://github.com/wxWidgets/wxWidgets" -Ref "v3.3.4" -Recursive -Shallow
Get-Dependency -Name "vcpkg" -Url "https://github.com/microsoft/vcpkg"     -Ref "495a4b641d9d16a5c3f9fda6e1f34cba8785db75"

# vcpkg

$vcpkgExe = Join-Path $VendorDir "vcpkg/vcpkg.exe"
if (-not (Test-Path $vcpkgExe)) {
    Write-Host "[vcpkg] bootstrapping" -ForegroundColor Cyan
    & (Join-Path $VendorDir "vcpkg/bootstrap-vcpkg.bat") -disableMetrics
    if ($LASTEXITCODE -ne 0) { throw "vcpkg could not be bootstrapped." }
}

Write-Host ""
Write-Host "All dependencies are ready. Next:  .\build.ps1" -ForegroundColor Green
