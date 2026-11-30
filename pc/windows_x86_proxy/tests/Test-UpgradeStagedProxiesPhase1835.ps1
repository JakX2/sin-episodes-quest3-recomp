<#
Phase1835: actual transactional staged-proxy upgrade in synthetic Windows files.
The production script is copied into an isolated temporary directory and
its exact original SHA constants are replaced ONLY in that private TEST copy
with the hashes of our synthetic original-free fake DLLs.
The actual production script remains strict and untouched.
No executable is launched. No commercial SiN game binaries used.
#>
[CmdletBinding()]
param(
  [Parameter(Mandatory=$true)][string]$ProxyBin,
  [Parameter(Mandatory=$true)][string]$ScriptPath
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
function Assert([bool]$ok,[string]$message) {
  if (-not $ok) { throw "Phase1835 synthetic upgrade test FAIL: $message" }
}
function Sha([string]$p) {
  $algorithm=[System.Security.Cryptography.SHA256]::Create()
  $stream=[System.IO.File]::OpenRead($p)
  try {
    return [System.BitConverter]::ToString($algorithm.ComputeHash($stream)).Replace('-','').ToLowerInvariant()
  } finally { $stream.Dispose();$algorithm.Dispose() }
}
function ChangeDosStubByte([string]$path) {
  $bytes=[System.IO.File]::ReadAllBytes($path)
  Assert ($bytes.Length -gt 256 -and $bytes[0] -eq 0x4d -and $bytes[1] -eq 0x5a) 'Invalid synthetic PE32 test file'
  $bytes[0x20]=$bytes[0x20] -bxor 1
  [System.IO.File]::WriteAllBytes($path,$bytes)
}
function ExpectReject([scriptblock]$body,[string]$contains) {
  $caught=$null
  try { & $body | Out-Null } catch { $caught=$_.Exception.Message }
  Assert (-not [string]::IsNullOrWhiteSpace($caught)) 'Expected upgrade failure'
  Assert ($caught.Contains($contains)) ("Wrong upgrade refusal: "+$caught)
}
$srcDir=(Resolve-Path -LiteralPath $ProxyBin).ProviderPath
$scratch=Join-Path ([System.IO.Path]::GetTempPath()) ('sin-phase1835-upgrade-'+[guid]::NewGuid().ToString('N'))
$gameBin=Join-Path $scratch 'Owner Fake Copy/SE1/bin'
$rebuilt=Join-Path $scratch 'New Proxy Builds'
$stager=Join-Path $scratch 'Prepare-SiNWin32ProxyTest.ps1'
try {
  [void](New-Item -ItemType Directory -Force -Path $gameBin,$rebuilt)
  $originalHashes=@{}
  $oldHashes=@{}
  foreach($role in @('server','client')) {
    $filename="$role.dll"
    $fake=Join-Path $srcDir "sin_original_$role.dll"
    $built=Join-Path $srcDir $filename
    Assert ((Test-Path -LiteralPath $fake -PathType Leaf) -and
            (Test-Path -LiteralPath $built -PathType Leaf)) "Missing synthetic CI DLL pair for $role"
    $sibling=Join-Path $gameBin "sin_original_$role.dll"
    $live=Join-Path $gameBin $filename
    Copy-Item -LiteralPath $fake -Destination $sibling
    Copy-Item -LiteralPath $built -Destination $live
    ChangeDosStubByte $live
    Copy-Item -LiteralPath $built -Destination (Join-Path $rebuilt $filename)
    $originalHashes[$role]=Sha $sibling
    $oldHashes[$role]=Sha $live
    Assert ($oldHashes[$role] -ne (Sha (Join-Path $rebuilt $filename))) 'Old proxy did not differ from new synthetic build'
  }

  # Exercise the REAL script's control flow against fake file contents,
  # changing only full-original expected SHA constants in this temporary
  # test copy, NOT in repository sources or the owner's Windows installation.
  $source=Get-Content -LiteralPath $ScriptPath -Raw
  $source=$source.Replace(
    '568a0086fde607345adf31d7cfb2a5bf4e4efe9a86f416faa97076ddf9d97650',
    $originalHashes['server']).Replace(
    '6535f13e3c5d8f0205b5d198a3124d3b99971404de30c3fdacaf0f8728e1841d',
    $originalHashes['client'])
  Assert (($source.Contains($originalHashes['server'])) -and
          ($source.Contains($originalHashes['client']))) 'Test fake original SHA patch not applied'
  Set-Content -LiteralPath $stager -Encoding utf8 -Value $source

  ExpectReject {
    & $stager -Action Upgrade -GameBin $gameBin -ProxyBin $rebuilt -DisposableTestCopyConfirmed
  } 'AllGameProcessesExitedConfirmed'
  foreach($role in @('server','client')) {
    Assert ((Sha (Join-Path $gameBin "$role.dll")) -eq $oldHashes[$role]) 'Unsafe upgrade changed proxy without exit confirmation'
  }

  # Wrong original backup must fail closed BEFORE any proxy swap.
  $fakeSibling=Join-Path $gameBin 'sin_original_server.dll'
  ChangeDosStubByte $fakeSibling
  ExpectReject {
    & $stager -Action Upgrade -GameBin $gameBin -ProxyBin $rebuilt -DisposableTestCopyConfirmed -AllGameProcessesExitedConfirmed
  } 'SHA256 mismatch'
  Copy-Item -LiteralPath (Join-Path $srcDir 'sin_original_server.dll') -Destination $fakeSibling -Force
  foreach($role in @('server','client')) {
    Assert ((Sha (Join-Path $gameBin "$role.dll")) -eq $oldHashes[$role]) 'Wrong original verification mutated live proxy'
  }

  $upgrade=@(& $stager -Action Upgrade -GameBin $gameBin -ProxyBin $rebuilt -DisposableTestCopyConfirmed -AllGameProcessesExitedConfirmed)
  Assert ((@($upgrade | Where-Object { $_ -like 'UPGRADED:*' })).Count -eq 2) 'Expected exact paired upgrade verdicts'
  foreach($role in @('server','client')) {
    $live=Join-Path $gameBin "$role.dll"
    $sibling=Join-Path $gameBin "sin_original_$role.dll"
    Assert ((Sha $live) -eq (Sha (Join-Path $rebuilt "$role.dll"))) 'New independent proxy was not installed exactly'
    Assert ((Sha $sibling) -eq $originalHashes[$role]) 'Original backup changed after proxy upgrade'
    $backups=@(Get-ChildItem -LiteralPath $gameBin -Filter "$role.dll.sin-proxy-backup-*")
    Assert ($backups.Count -eq 1) 'Expected exactly one previous-proxy backup'
    Assert ((Sha $backups[0].FullName) -eq $oldHashes[$role]) 'Previous-proxy backup SHA mismatch'
  }

  # Restoring original owner sibling remains possible after upgrade.
  & $stager -Action Restore -GameBin $gameBin -DisposableTestCopyConfirmed | Out-Null
  foreach($role in @('server','client')) {
    Assert ((Sha (Join-Path $gameBin "$role.dll")) -eq $originalHashes[$role]) 'Restore did not reinstate original fake DLL after upgrade'
  }
  ExpectReject {
    & $stager -Action Upgrade -GameBin $gameBin -ProxyBin $rebuilt -DisposableTestCopyConfirmed -AllGameProcessesExitedConfirmed
  } 'never the original files'

  Write-Host 'PASS Phase1835 original-free Windows atomic staged-proxy upgrade: explicit exit, wrong-original SHA refusal, 2 real PE32 swaps, 2 old-proxy backups, original siblings untouched, restoration'
} finally {
  if (Test-Path -LiteralPath $scratch) {
    Remove-Item -LiteralPath $scratch -Recurse -Force
  }
}
