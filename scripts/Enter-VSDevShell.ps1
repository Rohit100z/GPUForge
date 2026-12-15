param(
    [ValidateSet("x64", "x86")]
    [string]$Architecture = "x64"
)

$vsDevShell = if ($Architecture -eq "x64") {
    "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
} else {
    "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars32.bat"
}

if (-not (Test-Path $vsDevShell)) {
    throw "Visual Studio 2019 Build Tools developer shell was not found at '$vsDevShell'."
}

$vcvarsOutput = & $env:ComSpec /d /c "`"$vsDevShell`" >nul && set"
foreach ($line in $vcvarsOutput) {
    if ($line -match "^([^=]+)=(.*)$") {
        [Environment]::SetEnvironmentVariable($matches[1], $matches[2], "Process")
    }
}

Write-Host "Entered MSVC $Architecture developer environment."
