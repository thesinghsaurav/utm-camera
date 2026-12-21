#Requires -RunAsAdministrator
param([switch]$Uninstall)
$ErrorActionPreference = 'Stop'
if ($env:PROCESSOR_ARCHITECTURE -ne 'ARM64') { throw 'Use native ARM64 PowerShell.' }
$dir = 'C:\Program Files\UTMCamera'
$key = 'HKLM:\SOFTWARE\Classes\CLSID\{03EF30B2-FC14-474D-989B-C2735AD051FD}\InprocServer32'
$dll = Join-Path $dir 'MacCamera.dll'
if ((Test-Path $key) -and ((Get-Item $key).GetValue('') -ne $dll)) {
    throw 'Unexpected COM registration. Stopping.'
}
foreach ($path in @($dir, $dll, "$dir\Receiver.exe", "$dir\session")) {
    if ((Test-Path $path) -and ((Get-Item -Force $path).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Unexpected link at $path"
    }
}
if ($Uninstall) {
    if (Test-Path $key) { Remove-Item -LiteralPath $key }
    foreach ($path in @($dll, "$dir\Receiver.exe", "$dir\session")) {
        if (Test-Path $path -PathType Leaf) { Remove-Item -LiteralPath $path }
    }
    return
}
New-Item -ItemType Directory -Force -Path $dir | Out-Null
foreach ($name in 'MacCamera.dll','Receiver.exe') {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $dir -Force
}
New-Item -Path $key -Force -Value $dll | Out-Null
New-ItemProperty -Path $key -Name ThreadingModel -Value Both -PropertyType String -Force | Out-Null
