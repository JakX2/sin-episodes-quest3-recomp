<#
Phase1831: owner-only actual Windows Source 2006 hybrid game boot trial.

Requires a backed-up DISPOSABLE original SiN Episodes game copy.
Checks exact whole SHA256 originals and compiled PE32 client/server
proxy images via existing reversible staging script, then launches
the OWNER'S actual original game executable (never guessed).

This script does not use or package original game DLL/asset bytes.
Default leaves the staged test copy intact so a game-launcher child
process is not accidentally disrupted by automatic restoration.
Explicit -RestoreOnExitConfirmed is available ONLY when the owner
is certain the launched game and all child processes have exited.
#>
[CmdletBinding()]
param(
  [Parameter(Mandatory=$true)][string]$GameBin,
  [Parameter(Mandatory=$true)][string]$GameExecutable,
  [Parameter(Mandatory=$true)][string]$ProxyBin,
  [string]$GameArguments='',
  [switch]$UseGameInfoFromGameBin,
  [switch]$DisposableTestCopyConfirmed,
  [switch]$InitWitness,
  [switch]$RecompileClientSlot29,
  [switch]$RecompileClientGetAllClasses,
  [switch]$RecompileServerGetAllClasses,
  [switch]$RecompileServerTickInterval,
  [switch]$RecompileServerIsRestoring,
  [switch]$CaptureClassRegistry,
  [switch]$BuildOwnedClassDescriptors,
  [switch]$BuildOwnedNetworkTableRoots,
  [switch]$CaptureOwnedNetworkProperties,
  [switch]$PublishClientClassList,
  [switch]$PublishServerClassList,
  [switch]$MirrorServerClassIds,
  [switch]$ObservePostAssignmentServerClassIds,
  [switch]$ObserveEngineModules,
  [ValidateRange(1,120)][int]$BootObservationSeconds=15,
  [switch]$RestoreOnExitConfirmed
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest

if ($CaptureOwnedNetworkProperties -and -not $BuildOwnedNetworkTableRoots) {
  throw 'CaptureOwnedNetworkProperties requires BuildOwnedNetworkTableRoots and authenticated class getters before staging'
}
if ($MirrorServerClassIds -and -not $PublishServerClassList) {
  throw 'MirrorServerClassIds requires PublishServerClassList and authenticated class getters before staging'
}
if ($PublishServerClassList -and -not $BuildOwnedNetworkTableRoots) {
  throw 'PublishServerClassList requires BuildOwnedNetworkTableRoots and authenticated class getters before staging'
}
if ($PublishClientClassList -and -not $BuildOwnedNetworkTableRoots) {
  throw 'PublishClientClassList requires BuildOwnedNetworkTableRoots and authenticated class getters before staging'
}
if ($BuildOwnedNetworkTableRoots -and -not $BuildOwnedClassDescriptors) {
  throw 'BuildOwnedNetworkTableRoots requires BuildOwnedClassDescriptors and CaptureClassRegistry with both source-authenticated class getters before staging'
}
if ($BuildOwnedClassDescriptors -and -not $CaptureClassRegistry) {
  throw 'BuildOwnedClassDescriptors requires CaptureClassRegistry with both source-authenticated class getters before staging'
}
if ($ObservePostAssignmentServerClassIds -and
    (-not $CaptureClassRegistry -or -not $ObserveEngineModules)) {
  throw 'ObservePostAssignmentServerClassIds requires CaptureClassRegistry and ObserveEngineModules'
}
if ($CaptureClassRegistry -and
    (-not $InitWitness -or
     -not $RecompileClientGetAllClasses -or
     -not $RecompileServerGetAllClasses)) {
  throw 'CaptureClassRegistry requires InitWitness, RecompileClientGetAllClasses, and RecompileServerGetAllClasses'
}
# Phase1856 already exists in the lower-level runner. Refuse before
# staging anything when its required authenticated Init option is absent.
if ($RecompileServerIsRestoring -and -not $InitWitness) {
  throw 'RecompileServerIsRestoring requires InitWitness: exact original server SHA and slot24 source gate'
}
if ($RecompileServerTickInterval -and -not $InitWitness) {
  throw 'RecompileServerTickInterval requires InitWitness: exact original server SHA and engine CommandLine API must be verified'
}
if ($RecompileServerGetAllClasses -and -not $InitWitness) {
  throw 'RecompileServerGetAllClasses requires InitWitness: exact original server SHA and vtable slot10 must match'
}
if ($RecompileClientGetAllClasses -and -not $InitWitness) {
  throw 'RecompileClientGetAllClasses requires InitWitness: exact original SHA and native slot5 must be verified'
}
if ($RecompileClientSlot29 -and -not $InitWitness) {
  throw 'RecompileClientSlot29 requires InitWitness to preserve original SHA and native vtable gate'
}
if (-not $DisposableTestCopyConfirmed) {
  throw 'Refusing game boot without -DisposableTestCopyConfirmed. Use a separate backed-up game copy, never the retail installation.'
}
$stager=Join-Path $PSScriptRoot 'Prepare-SiNWin32ProxyTest.ps1'
$launcher=Join-Path $PSScriptRoot 'Invoke-OwnerSiNStartupTrace.ps1'
if (!(Test-Path -LiteralPath $stager -PathType Leaf) -or
    !(Test-Path -LiteralPath $launcher -PathType Leaf)) {
  throw 'Missing existing Phase1828 owner staging/launch scripts in this checkout'
}
if (!(Test-Path -LiteralPath $GameExecutable -PathType Leaf) -or
    !($GameExecutable.EndsWith('.exe',
      [System.StringComparison]::OrdinalIgnoreCase))) {
  throw 'GameExecutable must be an existing owner-provided Windows game EXE, not an invented path'
}
if (!(Test-Path -LiteralPath $ProxyBin -PathType Container)) {
  throw 'ProxyBin must point to a directory of independently built Win32 client.dll/server.dll'
}
$proxy=(Resolve-Path -LiteralPath $ProxyBin).ProviderPath
$bin=(Resolve-Path -LiteralPath $GameBin).ProviderPath
if ([string]::Equals($proxy.TrimEnd('\'),$bin.TrimEnd('\'),
    [System.StringComparison]::OrdinalIgnoreCase)) {
  throw 'ProxyBin must differ from GameBin to avoid accidental original-file overwrite'
}

# Start from unmodified verified ORIGINAL DLLs only. Staged
# copies from earlier sessions must be explicitly restored first.
# This prevents accidentally booting old or mixed proxy versions.
$before=@(& $stager -Action Check -GameBin $bin)
$original=@($before | Where-Object { $_ -like 'ORIGINAL:*' })
$alreadyStaged=@($before | Where-Object { $_ -like 'STAGED:*' })
if ($original.Count -ne 2 -or $alreadyStaged.Count -ne 0) {
  throw 'Expected two exact owner ORIGINAL DLL hashes and zero staged proxies; restore your previous disposable test before Phase1831'
}

# Optional exact original SE1 GameInfo mount-mode.
# The owner SE1/GameInfo.txt declares SteamAppId 1300,
# Game |gameinfo_path|. and Game SE1. Never guess a mod path.
$launchArguments=$GameArguments
if ($UseGameInfoFromGameBin) {
  $modRoot=Split-Path -Parent $bin
  $gameInfo=Join-Path $modRoot 'GameInfo.txt'
  if (!(Test-Path -LiteralPath $gameInfo -PathType Leaf)) {
    throw 'SE1 GameInfo.txt not found directly above GameBin; refuse guessing the original Source -game path'
  }
  $gameInfoText=Get-Content -LiteralPath $gameInfo -Raw -ErrorAction Stop
  # The owner's original GameInfo.txt has an inline // comment after
  # SteamAppId 1300, and uses Windows CRLF. Accept plain or quoted
  # KeyValues, but require an exact value on its own complete line.
  if ($gameInfoText -notmatch '(?mi)^[ \t]*"?SteamAppId"?[ \t]+"?1300"?[ \t]*(?://[^\r\n]*)?\r?$' -or
      $gameInfoText -notmatch '(?mi)^[ \t]*"?Game"?[ \t]+"?SE1"?[ \t]*(?://[^\r\n]*)?\r?$') {
    throw 'GameInfo.txt does not match the user-provided original SE1 SteamAppId 1300 + Game SE1 search path'
  }
  $launchArguments=('-game "{0}" {1}' -f $modRoot,$GameArguments).Trim()
  Write-Output 'PHASE1831_GAMEINFO_OK: owner SE1/GameInfo.txt SteamAppId1300 and Game SE1; -game mod path explicitly added'
}

$stagedByThisScript=$false
$launchStarted=$false
try {
  & $stager -Action Install -GameBin $bin -ProxyBin $proxy -DisposableTestCopyConfirmed
  $stagedByThisScript=$true
  $params=@{
    GameBin=$bin
    GameExecutable=$GameExecutable
    GameArguments=$launchArguments
    DisposableTestCopyConfirmed=$true
    BootObservationSeconds=$BootObservationSeconds
  }
  if ($InitWitness) { $params['InitWitness']=$true }
  if ($RecompileClientSlot29) { $params['RecompileClientSlot29']=$true }
  if ($RecompileClientGetAllClasses) { $params['RecompileClientGetAllClasses']=$true }
  if ($RecompileServerGetAllClasses) { $params['RecompileServerGetAllClasses']=$true }
  if ($RecompileServerTickInterval) { $params['RecompileServerTickInterval']=$true }
  if ($RecompileServerIsRestoring) { $params['RecompileServerIsRestoring']=$true }
  if ($CaptureClassRegistry) { $params['CaptureClassRegistry']=$true }
  if ($BuildOwnedClassDescriptors) { $params['BuildOwnedClassDescriptors']=$true }
  if ($BuildOwnedNetworkTableRoots) { $params['BuildOwnedNetworkTableRoots']=$true }
  if ($CaptureOwnedNetworkProperties) { $params['CaptureOwnedNetworkProperties']=$true }
  if ($PublishClientClassList) { $params['PublishClientClassList']=$true }
  if ($PublishServerClassList) { $params['PublishServerClassList']=$true }
  if ($MirrorServerClassIds) { $params['MirrorServerClassIds']=$true }
  if ($ObservePostAssignmentServerClassIds) { $params['ObservePostAssignmentServerClassIds']=$true }
  if ($ObserveEngineModules) { $params['ObserveEngineModules']=$true }
  Write-Output 'PHASE1831_START: owner disposable Windows game copy with independently compiled PE32 proxies'
  $launchStarted=$true
  & $launcher @params
  Write-Output 'PHASE1831_DONE: check same-PID ORIGINAL_INIT_BOTH_OBSERVED and ORIGINAL_ENGINE_MODULES_OBSERVED independently'
} finally {
  if ($stagedByThisScript -and $RestoreOnExitConfirmed) {
    # This restoration is explicit opt-in: it must NOT run while
    # a real game or launched child process is still using proxies.
    & $stager -Action Restore -GameBin $bin -DisposableTestCopyConfirmed
    Write-Output 'PHASE1831_RESTORED: verified originals restored to disposable game copy'
  } elseif ($stagedByThisScript) {
    Write-Warning 'PHASE1831_PROXY_STAGED: original files remain as sin_original_*.dll. Restore manually after ALL original game processes have exited.'
    Write-Output ('OWNER_RESTORE_COMMAND: & "{0}" -Action Restore -GameBin "{1}" -DisposableTestCopyConfirmed' -f $stager,$bin)
  } elseif ($launchStarted) {
    Write-Warning 'PHASE1831: launch attempted without confirmed stage; verify game copy manually'
  }
}
