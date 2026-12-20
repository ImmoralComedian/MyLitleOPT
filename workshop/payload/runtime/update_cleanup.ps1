param([Parameter(Mandatory=$true)][string]$RequestFile)
$ErrorActionPreference = 'Stop'
$taskFolder = [IO.Path]::GetFullPath([IO.Path]::GetDirectoryName($RequestFile))
$temporaryRoot = [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\')
if ([IO.Path]::GetDirectoryName($taskFolder) -ine $temporaryRoot -or
    -not [IO.Path]::GetFileName($taskFolder).StartsWith('MyLitleOPT-update-') -or
    [IO.Path]::GetFileName($RequestFile) -ne 'request.json') { throw 'Invalid update handoff folder' }
if ((Get-Item -LiteralPath $taskFolder).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Linked handoff folder' }
$resultCode = 1
try {
    & (Join-Path $taskFolder 'UpdateRunner.exe') $RequestFile
    $resultCode = $LASTEXITCODE
} finally {
    Set-Location -LiteralPath $temporaryRoot
    [Environment]::CurrentDirectory = $temporaryRoot
    foreach ($name in @('request.json', 'ready', 'setup.exe', 'UpdateRunner.exe', 'cleanup.ps1')) {
        $targetFile = Join-Path $taskFolder $name
        if (Test-Path -LiteralPath $targetFile) {
            if ((Get-Item -LiteralPath $targetFile).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Linked handoff file' }
            Remove-Item -LiteralPath $targetFile -Force
        }
    }
    if (-not (Get-ChildItem -LiteralPath $taskFolder -Force)) { Remove-Item -LiteralPath $taskFolder }
}
exit $resultCode
