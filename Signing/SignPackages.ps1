[CmdletBinding()]
param([ValidateSet('Windows81','UWP','All')][string]$Target='All')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$key=Join-Path $PSScriptRoot 'TombOfTheMask.pfx'
$public=Join-Path $PSScriptRoot 'TombOfTheMask.cer'
$password=ConvertTo-SecureString '123' -AsPlainText -Force
if (-not (Test-Path -LiteralPath $key)) {
    $certificate=New-SelfSignedCertificate -Type Custom -Subject 'CN=TombOfTheMask.Development' `
        -FriendlyName 'Tomb of the Mask local development' -CertStoreLocation 'Cert:\CurrentUser\My' `
        -KeyUsage DigitalSignature -KeyExportPolicy Exportable -HashAlgorithm SHA256 `
        -NotAfter (Get-Date).AddYears(5) `
        -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3','2.5.29.19={text}')
    Export-PfxCertificate -Cert $certificate -FilePath $key -Password $password | Out-Null
    Export-Certificate -Cert $certificate -FilePath $public | Out-Null
}
$signTool=Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10\bin\x86\signtool.exe'
if (-not (Test-Path -LiteralPath $signTool)) { throw 'Windows 10 SDK signtool.exe was not found' }
$targets=if($Target -eq 'All'){@('Windows81','UWP')}else{@($Target)}
foreach($system in $targets) {
    $folder=Join-Path $root "Build\Packages\$system"
    $files=Get-ChildItem -LiteralPath $folder -Recurse -File | Where-Object {
        $_.Name -like 'TombOfTheMask*' -and $_.Extension -in @('.appx','.appxbundle')
    }
    foreach($file in $files) {
        & $signTool sign /fd SHA256 /f $key /p 123 $file.FullName
        if($LASTEXITCODE -ne 0){throw "Signing failed: $($file.FullName)"}
        Copy-Item -LiteralPath $public -Destination (Join-Path $file.DirectoryName 'TombOfTheMask.cer') -Force
    }
}
