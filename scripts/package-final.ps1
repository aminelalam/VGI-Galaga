param([switch]$PublishCopy)
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$bundle = Join-Path $repo 'dist\Galaga3D-Final'
if (!(Test-Path -LiteralPath (Join-Path $bundle 'Galaga3D.exe'))) { throw 'Ejecuta primero build-demo.cmd.' }
$archive = Join-Path $repo 'dist\Galaga3D-Final-Windows.zip'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$stream = [System.IO.File]::Open($archive, [System.IO.FileMode]::Create)
$zip = [System.IO.Compression.ZipArchive]::new($stream, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($file in Get-ChildItem -LiteralPath $bundle -File -Recurse) {
        $relative = $file.FullName.Substring($bundle.Length + 1).Replace('\','/')
        if ($relative -match '^verification/' -or $file.Extension -in @('.log','.tmp') -or $file.Name -eq 'profile.v1') { continue }
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $file.FullName,
            "Galaga3D-Final/$relative", [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
} finally { $zip.Dispose(); $stream.Dispose() }
$hash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
"$hash  Galaga3D-Final-Windows.zip" | Set-Content -LiteralPath ($archive + '.sha256') -Encoding ascii
if ($PublishCopy) {
    $published = Join-Path $repo 'Version_final'
    New-Item -ItemType Directory -Path $published -Force | Out-Null
    Copy-Item -LiteralPath $archive -Destination $published -Force
    Copy-Item -LiteralPath ($archive + '.sha256') -Destination $published -Force
}
Write-Output "Paquete: $archive"
Write-Output "SHA256: $hash"
