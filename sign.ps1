$ErrorActionPreference = 'Stop'

$exe = Join-Path $PSScriptRoot 'Vaibo.exe'
$signtool = 'C:\Program Files (x86)\Windows Kits\10\bin\10.0.19041.0\x64\signtool.exe'
$subject = 'CN=Grandisoft'

if (-not (Test-Path $exe)) { throw "Vaibo.exe not found: $exe" }
if (-not (Test-Path $signtool)) { throw "signtool.exe not found: $signtool" }

$cert = Get-ChildItem Cert:\CurrentUser\My | Where-Object { $_.Subject -eq $subject } | Select-Object -First 1
if (-not $cert) {
    $cert = New-SelfSignedCertificate -Type CodeSigningCert -Subject $subject `
        -NotAfter (Get-Date).AddYears(10) -KeyUsage DigitalSignature `
        -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3') `
        -CertStoreLocation Cert:\CurrentUser\My
    Write-Host "Created self-signed certificate: $($cert.Subject)"
}

& $signtool sign /s My /n 'Grandisoft' /fd SHA256 $exe
if ($LASTEXITCODE -ne 0) { throw "signtool sign failed with exit code $LASTEXITCODE" }

$sig = Get-AuthenticodeSignature -FilePath $exe
Write-Host "Signature status: $($sig.Status)"
Write-Host "Signer: $($sig.SignerCertificate.Subject)"
