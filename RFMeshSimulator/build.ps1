param([ValidateSet('Debug','Release','Both')] [string]$Configuration = 'Both',
      [switch]$Full)
$ErrorActionPreference = 'Stop'
$finder = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = & $finder -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'Install Visual Studio with Desktop development with C++ and MFC.' }
$configs = if ($Configuration -eq 'Both') { 'Debug','Release' } else { $Configuration }
foreach ($config in $configs) {
    & $msbuild "$PSScriptRoot\RFMeshSimulator.sln" /m /verbosity:minimal /nologo /p:Configuration=$config /p:Platform=x64
    if ($LASTEXITCODE) { throw "Build failed ($config)" }
    $bin = "$PSScriptRoot\x64\$config"
    Get-Item "$bin\RFMeshSimulator.exe" | Select-Object FullName,Length
    if (Test-Path "$bin\CoreTests.exe") {
        $options = @()
        if ($Full) { $options += '--full' }
        & "$bin\CoreTests.exe" @options
        if ($LASTEXITCODE) { throw "Tests failed ($config)" }
    }
}
