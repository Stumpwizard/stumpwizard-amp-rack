[CmdletBinding()]
param([switch]$VerifyOnly)
$ErrorActionPreference = 'Stop'
$name = 'Stumpwizards Guitar Toy Box.exe'
$source = Join-Path $PSScriptRoot $name
$expected = (Get-Content -LiteralPath (Join-Path $PSScriptRoot 'SHA256.txt') -First 1).Split(' ')[0]
if ($expected -notmatch '^[0-9a-f]{64}$' -or (Get-FileHash -LiteralPath $source).Hash -ne $expected) {
    throw 'Incorrect EXE checksum. Extract the original ZIP again.'
}
Write-Output 'Verified Stumpwizards Guitar Toy Box 1.17 executable.'
if ($VerifyOnly) {return}
$folder = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'Programs\Stumpwizards Guitar Toy Box'
$target = Join-Path $folder $name
if ([IO.Path]::GetFullPath($source) -eq [IO.Path]::GetFullPath($target)) {throw 'Already in the installation folder.'}
if (Test-Path -LiteralPath $target) {
    $info = (Get-Item -LiteralPath $target).VersionInfo
    if ($info.ProductName -ne 'Stumpwizards Guitar Toy Box' -or $info.CompanyName -ne 'Stumpwizard Studios') {
        throw 'A different executable occupies the destination.'
    }
}
Write-Output "Destination $folder"
if ((Read-Host 'Close Guitar Toy Box and type INSTALL to continue') -cne 'INSTALL') {return}
New-Item -ItemType Directory -Path $folder -Force | Out-Null
$stage = Join-Path $folder ([guid]::NewGuid().ToString()+'.tmp')
[IO.File]::Copy($source,$stage)
if ((Get-FileHash -LiteralPath $stage).Hash -ne $expected) {throw 'Staged file failed verification.'}
if (Test-Path -LiteralPath $target) {
    $backup = Join-Path $folder ('Guitar Toy Box backup '+[guid]::NewGuid().ToString()+'.exe')
    [IO.File]::Replace($stage,$target,$backup)
    Write-Output "Backup saved to $backup"
} else { [IO.File]::Move($stage,$target) }
Write-Output "Installed $target"
