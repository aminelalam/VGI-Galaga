param([switch]$PublishCopy)
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$distribution = Join-Path $repo 'dist'
$bundleName = 'Galaga3D-TrabajoFinal'
$bundle = Join-Path $distribution $bundleName
$archiveName = "$bundleName-Windows.zip"
$archive = Join-Path $distribution $archiveName

foreach ($required in @('Galaga3D.exe','INICIAR.cmd','LEEME.md','Capturas_final\render-report.txt')) {
    if (!(Test-Path -LiteralPath (Join-Path $bundle $required) -PathType Leaf)) {
        throw "Falta $required en la demo. Ejecuta primero build-demo.cmd."
    }
}

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
# El ZIP anterior sigue disponible si se interrumpe la compresion del nuevo.
$temporary = Join-Path $distribution ([IO.Path]::GetRandomFileName())
try {
    $zip = [IO.Compression.ZipFile]::Open($temporary, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($file in Get-ChildItem -LiteralPath $bundle -File -Recurse) {
            $relative = $file.FullName.Substring($bundle.Length + 1).Replace('\','/')
            if ($relative -like 'verification/*' -or $file.Extension -in @('.log','.tmp') -or $file.Name -eq 'profile.v1') { continue }
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $file.FullName,
                "$bundleName/$relative", [IO.Compression.CompressionLevel]::Optimal) | Out-Null
        }
    } finally { $zip.Dispose() }
    Move-Item -LiteralPath $temporary -Destination $archive -Force
} finally {
    if (Test-Path -LiteralPath $temporary) { Remove-Item -LiteralPath $temporary -Force }
}

$hash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  $archiveName" | Set-Content -LiteralPath ($archive + '.sha256') -Encoding ascii
if ($PublishCopy) {
    $published = Join-Path $repo 'TrabajoFinal'
    [void][IO.Directory]::CreateDirectory($published)
    Copy-Item -LiteralPath $archive -Destination (Join-Path $published $archiveName) -Force
    Copy-Item -LiteralPath ($archive + '.sha256') -Destination (Join-Path $published "$archiveName.sha256") -Force
}
Write-Output "Paquete del trabajo final: $archive"
Write-Output "SHA256: $hash"
