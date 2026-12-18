param(
    [ValidateSet("arm64-v8a", "armeabi-v7a", "all")]
    [string]$Abi = "arm64-v8a",

    [string]$BuildRoot = "build",

    [string]$AndroidPlatform = "android-28",

    [string]$NdkHome = "",

    [string]$Generator = "Ninja"
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = (Resolve-Path (Join-Path $scriptDir "..")).Path

# ==================================================
# RUN NATIVE COMMAND SAFELY
# ==================================================

function Invoke-CMake {
    param(
        [Parameter(Mandatory = $true)]
        [string[]]$Arguments
    )

    Write-Host ""
    Write-Host "Running: cmake $($Arguments -join ' ')" -ForegroundColor Cyan

    & cmake @Arguments 2>&1 |
        ForEach-Object {
            Write-Host $_
        }

    $exitCode = $LASTEXITCODE

    if ($exitCode -ne 0) {
        throw "CMake failed with exit code $exitCode"
    }
}

# ==================================================
# RESOLVE AND VALIDATE ANDROID NDK
# ==================================================

function Resolve-NdkHome {

    if (-not [string]::IsNullOrWhiteSpace($NdkHome)) {

        if (-not (Test-Path $NdkHome)) {
            throw "Specified NDK directory does not exist: $NdkHome"
        }

        return (Resolve-Path $NdkHome).Path
    }

    $sdkRoots = @(
        $env:ANDROID_HOME,
        $env:ANDROID_SDK_ROOT
    )

    foreach ($sdkRoot in $sdkRoots) {

        if ([string]::IsNullOrWhiteSpace($sdkRoot)) {
            continue
        }

        $preferredNdk = Join-Path $sdkRoot "ndk/28.2.13676358"

        if (Test-Path $preferredNdk) {
            return (Resolve-Path $preferredNdk).Path
        }

        $ndkRoot = Join-Path $sdkRoot "ndk"

        if (Test-Path $ndkRoot) {

            $candidate = Get-ChildItem -Path $ndkRoot -Directory |
                Sort-Object Name -Descending |
                Select-Object -First 1

            if ($candidate) {
                return $candidate.FullName
            }
        }
    }

    if (
        -not [string]::IsNullOrWhiteSpace($env:ANDROID_NDK_HOME) -and
        (Test-Path $env:ANDROID_NDK_HOME)
    ) {
        return (Resolve-Path $env:ANDROID_NDK_HOME).Path
    }

    throw "Android NDK not found. Install NDK or set ANDROID_HOME / ANDROID_NDK_HOME."
}

# ==================================================
# GENERATE CONFIGURATION
# ==================================================

function Invoke-ConfigGeneration {

    $configBuildDir = Join-Path $repoRoot "$BuildRoot-config"

    Write-Host ""
    Write-Host "Generating Emily configuration..." -ForegroundColor Cyan

    Invoke-CMake @(
        "-S", $repoRoot,
        "-B", $configBuildDir,
        "-G", $Generator
    )

    Invoke-CMake @(
        "--build", $configBuildDir,
        "--target", "levi_generate_config"
    )

    $generatedConfigDir = Join-Path $configBuildDir "generated-config"

    if (-not (Test-Path $generatedConfigDir -PathType Container)) {
        throw "Generated config directory was not created: $generatedConfigDir"
    }

    $configJson = Join-Path $generatedConfigDir "config.json"
    $configSchema = Join-Path $generatedConfigDir "config.schema.json"

    if (-not (Test-Path $configJson)) {
        throw "Generated config.json is missing."
    }

    if (-not (Test-Path $configSchema)) {
        throw "Generated config.schema.json is missing."
    }

    Write-Host "Emily configuration generated successfully." -ForegroundColor Green

    return (Resolve-Path $generatedConfigDir).Path
}

# ==================================================
# BUILD ONE ANDROID ABI
# ==================================================

function Invoke-ModBuild {

    param(
        [Parameter(Mandatory = $true)]
        [string]$TargetAbi
    )

    Write-Host ""
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host "Building Emily for $TargetAbi" -ForegroundColor Cyan
    Write-Host "========================================" -ForegroundColor Cyan

    $ndkHome = Resolve-NdkHome

    $toolchain = Join-Path $ndkHome "build/cmake/android.toolchain.cmake"

    if (-not (Test-Path $toolchain)) {
        throw "Android CMake toolchain not found: $toolchain"
    }

    $buildDir = Join-Path $repoRoot "$BuildRoot-$TargetAbi"

    $generatedConfigDir = Invoke-ConfigGeneration

    Invoke-CMake @(
        "-S", $repoRoot,
        "-B", $buildDir,
        "-G", $Generator,
        "-DCMAKE_TOOLCHAIN_FILE=$toolchain",
        "-DANDROID_ABI=$TargetAbi",
        "-DANDROID_PLATFORM=$AndroidPlatform",
        "-DANDROID_STL=c++_shared",
        "-DLEVI_PACKAGE_CONFIG_DIR=$generatedConfigDir"
    )

    Invoke-CMake @(
        "--build", $buildDir,
        "--target", "levi_package"
    )

    $packageFile = Join-Path $buildDir "emily-1.0.0-$TargetAbi.levipack"

    if (-not (Test-Path $packageFile)) {
        throw "Emily package was not created: $packageFile"
    }

    Write-Host ""
    Write-Host "BUILD SUCCESS: $packageFile" -ForegroundColor Green
}

# ==================================================
# MAIN
# ==================================================

try {

    Write-Host "Emily Android Build System" -ForegroundColor Cyan
    Write-Host "Project: $repoRoot"

    if ($Abi -eq "all") {
        Invoke-ModBuild "arm64-v8a"
        Invoke-ModBuild "armeabi-v7a"
    }
    else {
        Invoke-ModBuild $Abi
    }

    Write-Host ""
    Write-Host "ALL BUILDS COMPLETED SUCCESSFULLY!" -ForegroundColor Green

}
catch {

    Write-Host ""
    Write-Host "EMILY BUILD FAILED!" -ForegroundColor Red
    Write-Host $_.Exception.Message -ForegroundColor Red

    exit 1
}
