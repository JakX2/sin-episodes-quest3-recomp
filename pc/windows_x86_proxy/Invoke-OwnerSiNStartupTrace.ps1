<#
Runs an owner-provided SiN Windows executable from a *disposable test copy*.
Checks both proxy/original DLL pairs before launch and enables file-backed
CreateInterface traces for the child process. Never mutates game files,
never launches the original retail Steam folder intentionally, and never
calls original virtual methods from this script.
#>
[CmdletBinding()]
param(
  [Parameter(Mandatory=$true)][string]$GameBin,
  [Parameter(Mandatory=$true)][string]$GameExecutable,
  [string]$GameArguments = '',
  [switch]$DisposableTestCopyConfirmed,
  [switch]$GruntBridgeProbe,
  [switch]$GruntNativeHostProbe,
  [switch]$InitWitness,
  [switch]$RecompileClientSlot29,
  [switch]$RecompileClientGetAllClasses,
  [switch]$RecompileServerGetAllClasses,
  [switch]$RecompileServerTickInterval,
  [switch]$CaptureClassRegistry,
  [switch]$BuildOwnedClassDescriptors,
  [switch]$BuildOwnedNetworkTableRoots,
  [switch]$PublishClientClassList,
  [switch]$ObserveEngineModules,
  [switch]$ObservePostAssignmentServerClassIds,
  [ValidateRange(2,50)][int]$ClassIdSamples=20,
  [ValidateRange(100,5000)][int]$ClassIdIntervalMs=750,
  [ValidateRange(1,120)][int]$BootObservationSeconds=15
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

# Phase1843: Keep signed Win32 Process.ExitCode and its exact NTSTATUS bit
# pattern together. This does not identify a faulting DLL, exception time,
# shutdown phase, child process status, or a cause.
function Format-SiNOwnerExitDiagnostic {
  param([int]$ExitCode,[int]$LaunchedPid)
  $exitUnsigned = [BitConverter]::ToUInt32([BitConverter]::GetBytes($ExitCode),0)
  $exitHex = ('0x{0:X8}' -f $exitUnsigned)
  $classification = 'NONZERO_OTHER'
  if ($ExitCode -eq 0) {
    $classification = 'ZERO_EXIT'
  } elseif ($exitUnsigned -eq 3221225477) {
    $classification = 'ACCESS_VIOLATION_NTSTATUS'
  }
  return ('OWNER_PROCESS_EXIT_STATUS: pid={0} signed={1} hex={2} classification={3}; launched PID only, fault module, exit phase and cause UNPROVEN' -f
    $LaunchedPid,$ExitCode,$exitHex,$classification)
}

if ($PublishClientClassList -and -not $BuildOwnedNetworkTableRoots) {
  throw 'PublishClientClassList requires BuildOwnedNetworkTableRoots, BuildOwnedClassDescriptors, CaptureClassRegistry and SHA-verified client getter before launch'
}
if ($BuildOwnedNetworkTableRoots -and -not $BuildOwnedClassDescriptors) {
  throw 'BuildOwnedNetworkTableRoots requires BuildOwnedClassDescriptors, CaptureClassRegistry and both source-authenticated class getters before game startup'
}
if ($BuildOwnedClassDescriptors -and -not $CaptureClassRegistry) {
  throw 'BuildOwnedClassDescriptors requires CaptureClassRegistry with both source-authenticated class getters, before original game startup'
}
if ($ObservePostAssignmentServerClassIds -and
    (-not $CaptureClassRegistry -or -not $ObserveEngineModules)) {
  throw 'ObservePostAssignmentServerClassIds requires CaptureClassRegistry and ObserveEngineModules: source-authenticated server data and live process PID are essential'
}
if ($CaptureClassRegistry -and
    (-not $InitWitness -or
     -not $RecompileClientGetAllClasses -or
     -not $RecompileServerGetAllClasses)) {
  throw 'CaptureClassRegistry requires InitWitness, RecompileClientGetAllClasses, and RecompileServerGetAllClasses: both original SHA-gated linked-list getters must be enabled'
}
if ($RecompileServerTickInterval -and -not $InitWitness) {
  throw 'RecompileServerTickInterval requires InitWitness: original server SHA, exact virtual slot9 and readable engine CommandLine IAT must match'
}
if ($RecompileServerGetAllClasses -and -not $InitWitness) {
  throw 'RecompileServerGetAllClasses requires InitWitness: original server SHA, exact slot10 and readable source global must be verified'
}
if ($RecompileClientGetAllClasses -and -not $InitWitness) {
  throw 'RecompileClientGetAllClasses requires InitWitness: original SHA, exact slot5 and readable source global must be verified'
}
if ($RecompileClientSlot29 -and -not $InitWitness) {
  throw 'RecompileClientSlot29 requires InitWitness: exact original SHA and native slot29 checks must be enabled together'
}
if (-not $DisposableTestCopyConfirmed) {
  throw "Refusing to launch without -DisposableTestCopyConfirmed. Provide a backed-up, disposable game installation copy."
}
if (-not (Test-Path -LiteralPath $GameBin -PathType Container)) {
  throw "GameBin must be an existing game-copy bin directory"
}
if (-not (Test-Path -LiteralPath $GameExecutable -PathType Leaf)) {
  throw "GameExecutable must be an existing .exe file"
}

$bin = (Resolve-Path -LiteralPath $GameBin).ProviderPath.TrimEnd('\')
$exe = (Resolve-Path -LiteralPath $GameExecutable).ProviderPath
# Original SiN layout can put the executable at the game-copy root
# while its game DLLs are inside SE1\bin. The old one-parent rule
# incorrectly rejected that legitimate layout. Retain strict containment:
# only the exact SE1\bin pattern authorizes widening by one parent.
$parent = [System.IO.Path]::GetFullPath((Join-Path $bin '..')).TrimEnd('\')
$root = $parent
$binLeaf = [System.IO.Path]::GetFileName($bin)
$parentLeaf = [System.IO.Path]::GetFileName($parent)
if ([string]::Equals($binLeaf, 'bin', [System.StringComparison]::OrdinalIgnoreCase) -and
    [string]::Equals($parentLeaf, 'SE1', [System.StringComparison]::OrdinalIgnoreCase)) {
  $root = [System.IO.Path]::GetFullPath((Join-Path $parent '..')).TrimEnd('\')
}
$prefix = $root + [System.IO.Path]::DirectorySeparatorChar
if (-not $exe.EndsWith('.exe', [System.StringComparison]::OrdinalIgnoreCase) -or
    -not $exe.StartsWith($prefix, [System.StringComparison]::OrdinalIgnoreCase)) {
  throw "The executable must be a .exe within the selected disposable game-copy root (including SE1\bin layouts)"
}

$stager = Join-Path $PSScriptRoot 'Prepare-SiNWin32ProxyTest.ps1'
$check = @(& $stager -Action Check -GameBin $bin)
$staged = @($check | Where-Object { $_ -like 'STAGED:*' })
if ($staged.Count -ne 2) {
  throw "Expected BOTH x86 proxy modules to be staged alongside SHA256-verified originals. Run the documented Install action first."
}

# Phase1840: external, READ-ONLY class-ID observer. This executable
# only requests PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, validates
# the *actual* loaded original server DLL path against the exact
# SHA-authenticated staged sibling, and never modifies game memory.
$phase1840Observer = $null
if ($ObservePostAssignmentServerClassIds) {
  $phase1840Observer = Join-Path $PSScriptRoot 'proxy\sin_phase1840_server_classid_observer.exe'
  if (-not (Test-Path -LiteralPath $phase1840Observer -PathType Leaf)) {
    throw 'Missing independently built Phase1840 read-only observer in proxy folder. Extract the Phase1840 owner kit first.'
  }
  $phase1840Observer = (Resolve-Path -LiteralPath $phase1840Observer).ProviderPath
}

# The Phase615 bridge is optional. Explicit -GruntBridgeProbe verifies an
# independent PE32 x86 DLL in this already staged, disposable test copy.
# No guesswork about engine-owned NPC instances or 2006 C++ vtable layouts.
if ($GruntBridgeProbe) {
  $bridge = Join-Path $bin 'sin_grunt_behavior_c_abi.dll'
  if (-not (Test-Path -LiteralPath $bridge -PathType Leaf)) {
    throw "Missing Grunt behavior C ABI DLL in the staged game-copy bin: $bridge"
  }
  $item = Get-Item -LiteralPath $bridge -Force
  if (($item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0) {
    throw "Grunt bridge must be a real file, not a symlink/reparse point"
  }
  $stream = [System.IO.File]::OpenRead($bridge)
  $reader = New-Object System.IO.BinaryReader($stream)
  try {
    if ($stream.Length -lt 0x100 -or $reader.ReadUInt16() -ne 0x5a4d) {
      throw "Grunt bridge is not an MZ Windows module"
    }
    [void]$stream.Seek(0x3c, [System.IO.SeekOrigin]::Begin)
    $pe = $reader.ReadUInt32()
    if ($pe -lt 0x40 -or $pe -gt ($stream.Length - 32)) {
      throw "Grunt bridge PE header position invalid"
    }
    [void]$stream.Seek($pe, [System.IO.SeekOrigin]::Begin)
    if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x014c) {
      throw "Grunt bridge must be an Intel x86 PE32, not x64 or Android"
    }
    [void]$stream.Seek($pe + 22, [System.IO.SeekOrigin]::Begin)
    if (($reader.ReadUInt16() -band 0x2000) -eq 0) {
      throw "Grunt bridge lacks Windows DLL image characteristics"
    }
    if ($reader.ReadUInt16() -ne 0x010b) {
      throw "Grunt bridge optional header is not PE32"
    }
  } finally {
    $reader.Dispose()
    $stream.Dispose()
  }
  Write-Output "OWNER_GRUNT_BRIDGE_PE32: verified x86 DLL in disposable game-copy bin"
}


# Phase620: the optional native-host DLL imports the Phase613 behavior DLL.
# Never probe it when the core behavior bridge was not explicitly requested.
if ($GruntNativeHostProbe) {
  if (-not $GruntBridgeProbe) {
    throw "Use -GruntBridgeProbe together with -GruntNativeHostProbe; the native host depends on the original-free behavior DLL"
  }
  $nativeHost = Join-Path $bin 'sin_grunt_native_host_c_abi.dll'
  if (-not (Test-Path -LiteralPath $nativeHost -PathType Leaf)) {
    throw "Missing native-host C ABI DLL in the disposable game-copy bin: $nativeHost"
  }
  $item = Get-Item -LiteralPath $nativeHost -Force
  if (($item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0) {
    throw "Native-host bridge must be a real file, not a symlink/reparse point"
  }
  $stream = [System.IO.File]::OpenRead($nativeHost)
  $reader = New-Object System.IO.BinaryReader($stream)
  try {
    if ($stream.Length -lt 0x100 -or $reader.ReadUInt16() -ne 0x5a4d) {
      throw "Native-host bridge is not an MZ Windows module"
    }
    [void]$stream.Seek(0x3c, [System.IO.SeekOrigin]::Begin)
    $pe = $reader.ReadUInt32()
    if ($pe -lt 0x40 -or $pe -gt ($stream.Length - 32)) {
      throw "Native-host bridge PE header position invalid"
    }
    [void]$stream.Seek($pe, [System.IO.SeekOrigin]::Begin)
    if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x014c) {
      throw "Native-host bridge must be an Intel x86 PE32"
    }
    [void]$stream.Seek($pe + 22, [System.IO.SeekOrigin]::Begin)
    if (($reader.ReadUInt16() -band 0x2000) -eq 0) {
      throw "Native-host bridge lacks Windows DLL characteristics"
    }
    if ($reader.ReadUInt16() -ne 0x010b) {
      throw "Native-host bridge optional header is not PE32"
    }
  } finally {
    $reader.Dispose()
    $stream.Dispose()
  }
  Write-Output "OWNER_GRUNT_NATIVE_HOST_PE32: verified x86 DLL in disposable game-copy bin"
}

$launchedAfter = [DateTime]::UtcNow.AddSeconds(-2)
$previous = [Environment]::GetEnvironmentVariable('SIN_PC_PROXY_TRACE_FILE', 'Process')
$previousGrunt = [Environment]::GetEnvironmentVariable('SIN_PC_GRUNT_BRIDGE_PROBE', 'Process')
$previousNativeHost = [Environment]::GetEnvironmentVariable('SIN_PC_GRUNT_NATIVE_HOST_PROBE', 'Process')
$previousInitWitness = [Environment]::GetEnvironmentVariable('SIN_PC_INIT_WITNESS', 'Process')
$previousRecompileSlot29 = [Environment]::GetEnvironmentVariable('SIN_PC_RECOMPILE_CLIENT_SLOT29', 'Process')
$previousRecompileGetAllClasses = [Environment]::GetEnvironmentVariable('SIN_PC_RECOMPILE_CLIENT_GET_ALL_CLASSES', 'Process')
$previousRecompileServerGetAllClasses = [Environment]::GetEnvironmentVariable('SIN_PC_RECOMPILE_SERVER_GET_ALL_CLASSES', 'Process')
$previousRecompileServerTickInterval = [Environment]::GetEnvironmentVariable('SIN_PC_RECOMPILE_SERVER_TICK_INTERVAL', 'Process')
$previousRegistrySnapshot = [Environment]::GetEnvironmentVariable('SIN_PC_CLASS_REGISTRY_SNAPSHOT', 'Process')
$previousOwnedDescriptors = [Environment]::GetEnvironmentVariable('SIN_PC_OWN_CLASS_DESCRIPTORS', 'Process')
$previousOwnedNetworkRoots = [Environment]::GetEnvironmentVariable('SIN_PC_OWN_NETWORK_ROOTS', 'Process')
$previousPublishedClient = [Environment]::GetEnvironmentVariable('SIN_PC_PUBLISH_CLIENT_CLASSES','Process')
$bridgeSetting = '0'
if ($GruntBridgeProbe) { $bridgeSetting = '1' }
$nativeHostSetting = '0'
if ($GruntNativeHostProbe) { $nativeHostSetting = '1' }
$initWitnessSetting = '0'
if ($InitWitness) { $initWitnessSetting = '1' }
$slot29Setting = '0'
if ($RecompileClientSlot29) { $slot29Setting = '1' }
$getAllClassesSetting='0'
if ($RecompileClientGetAllClasses) { $getAllClassesSetting = '1' }
$getAllServerClassesSetting='0'
if ($RecompileServerGetAllClasses) { $getAllServerClassesSetting = '1' }
$tickIntervalSetting='0'
if ($RecompileServerTickInterval) { $tickIntervalSetting = '1' }
$classRegistrySetting='0'
if ($CaptureClassRegistry) { $classRegistrySetting='1' }
$ownedDescriptorSetting='0'
if ($BuildOwnedClassDescriptors) { $ownedDescriptorSetting='1' }
$ownedNetworkRootsSetting='0'
if ($BuildOwnedNetworkTableRoots) { $ownedNetworkRootsSetting='1' }
$publishedClientSetting='0'
if ($PublishClientClassList) { $publishedClientSetting='1' }
try {
  [Environment]::SetEnvironmentVariable('SIN_PC_PROXY_TRACE_FILE', '1', 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_GRUNT_BRIDGE_PROBE', $bridgeSetting, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_GRUNT_NATIVE_HOST_PROBE', $nativeHostSetting, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_INIT_WITNESS', $initWitnessSetting, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_RECOMPILE_CLIENT_SLOT29', $slot29Setting, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_RECOMPILE_CLIENT_GET_ALL_CLASSES', $getAllClassesSetting, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_RECOMPILE_SERVER_GET_ALL_CLASSES', $getAllServerClassesSetting, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_RECOMPILE_SERVER_TICK_INTERVAL', $tickIntervalSetting, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_CLASS_REGISTRY_SNAPSHOT', $classRegistrySetting, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_OWN_CLASS_DESCRIPTORS', $ownedDescriptorSetting, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_OWN_NETWORK_ROOTS', $ownedNetworkRootsSetting, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_PUBLISH_CLIENT_CLASSES', $publishedClientSetting, 'Process')
  $options = @{
    FilePath = $exe
    WorkingDirectory = [System.IO.Path]::GetDirectoryName($exe)
    PassThru = $true
    Wait = $true
  }
  if (-not [string]::IsNullOrWhiteSpace($GameArguments)) {
    $options['ArgumentList'] = $GameArguments
  }
  Write-Output "Launching owner test copy with factory tracing enabled; no DLL files modified by this launcher."
  if ($ObserveEngineModules) { $options['Wait'] = $false }
  $game = Start-Process @options
  Write-Output ("OWNER_START_PID: {0}" -f $game.Id)
  if ($ObserveEngineModules) {
    # Query loaded MODULE NAMES of the exact newly started PID while
    # the process is still alive. This is a read-only host process
    # inventory, not injection and not a test of original gameplay.
    # Require BOTH named staged DLLs plus engine.dll in ONE PID.
    $sawAll = $false
    $sawEngine = $false
    $sawClient = $false
    $sawServer = $false
    $modulePolls = 0
    $moduleSamples = 0
    $moduleReadErrors = 0
    $moduleEarlyExit = $false
    $expectedClient = [System.IO.Path]::GetFullPath((Join-Path $bin 'client.dll'))
    $expectedServer = [System.IO.Path]::GetFullPath((Join-Path $bin 'server.dll'))
    $rounds = [Math]::Max(1, ($BootObservationSeconds * 4))
    for ($tick = 0; $tick -lt $rounds; ++$tick) {
      ++$modulePolls
      try {
        $game.Refresh()
        if ($game.HasExited) {
          $moduleEarlyExit = $true
          break
        }
        $modules = @($game.Modules)
        ++$moduleSamples
        $sawEngine = $sawEngine -or (@($modules | Where-Object {
          $_.ModuleName -eq 'engine.dll' }).Count -gt 0)
        $sawClient = $sawClient -or (@($modules | Where-Object {
          $_.ModuleName -eq 'client.dll' -and
          [string]::Equals($_.FileName,$expectedClient,
            [System.StringComparison]::OrdinalIgnoreCase) }).Count -gt 0)
        $sawServer = $sawServer -or (@($modules | Where-Object {
          $_.ModuleName -eq 'server.dll' -and
          [string]::Equals($_.FileName,$expectedServer,
            [System.StringComparison]::OrdinalIgnoreCase) }).Count -gt 0)
        if ($sawEngine -and $sawClient -and $sawServer) {
          $sawAll = $true
          break
        }
      } catch {
        # Different bitness, permissions, a racing exit or host .NET
        # exception can prevent read-only enumeration. Report a COUNT,
        # not potentially private exception/path text.
        ++$moduleReadErrors
      }
      Start-Sleep -Milliseconds 250
    }
    if ($sawAll) {
      Write-Output ("ORIGINAL_ENGINE_MODULES_OBSERVED: pid={0} engine.dll=1 staged_client.dll=1 staged_server.dll=1; this is MODULE LOAD, not level spawn or reconstructed Init success" -f $game.Id)
    } else {
      Write-Warning ("ORIGINAL_ENGINE_MODULES_UNPROVEN: pid={0} engine.dll={1} staged_client.dll={2} staged_server.dll={3} polls={4} successful_enumerations={5} enumeration_errors={6} observed_process_exit={7}; read-only module inventory inconclusive, same-PID proxy Init witnesses checked separately" -f
        $game.Id,$sawEngine,$sawClient,$sawServer,$modulePolls,$moduleSamples,$moduleReadErrors,$moduleEarlyExit)
    }
    # Phase1840: observe the SAME game PID after its initial DLL load.
    # This independent x86 helper reads only source ServerClass names
    # and IDs through ReadProcessMemory, without injection, hooks,
    # original virtual calls, suspension or any game-file writes.
    # It requires TWO consecutive 164/164 ID matches after
    # original engine AssignClassIds to report a completed lifecycle.
    if ($ObservePostAssignmentServerClassIds) {
      $originalServer = Join-Path $bin 'sin_original_server.dll'
      Write-Output ("PHASE1840_SERVER_CLASSID_MONITOR: pid={0} samples={1} interval_ms={2}; read-only cross-process metadata, no game modification" -f $game.Id,$ClassIdSamples,$ClassIdIntervalMs)
      & $phase1840Observer --pid ([string]$game.Id) --original-server $originalServer --samples ([string]$ClassIdSamples) --interval-ms ([string]$ClassIdIntervalMs)
      if ($LASTEXITCODE -ne 0) {
        Write-Warning ("PHASE1840_SERVER_CLASSID_UNPROVEN: pid={0} observer_exit={1}; does not imply any gameplay failure" -f $game.Id,$LASTEXITCODE)
      }
    }
    # Keep the owner process alive and observable after the bounded
    # module check. Script does not kill, suspend, or attach a debugger.
    $game.WaitForExit()
    $game.Refresh()
  }
  Write-Output ("Game launcher exit code: {0}" -f $game.ExitCode)
  Write-Output (Format-SiNOwnerExitDiagnostic -ExitCode ([int]$game.ExitCode) -LaunchedPid ([int]$game.Id))
} finally {
  [Environment]::SetEnvironmentVariable('SIN_PC_PROXY_TRACE_FILE', $previous, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_GRUNT_BRIDGE_PROBE', $previousGrunt, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_GRUNT_NATIVE_HOST_PROBE', $previousNativeHost, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_INIT_WITNESS', $previousInitWitness, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_RECOMPILE_CLIENT_SLOT29', $previousRecompileSlot29, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_RECOMPILE_CLIENT_GET_ALL_CLASSES', $previousRecompileGetAllClasses, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_RECOMPILE_SERVER_GET_ALL_CLASSES', $previousRecompileServerGetAllClasses, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_RECOMPILE_SERVER_TICK_INTERVAL', $previousRecompileServerTickInterval, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_CLASS_REGISTRY_SNAPSHOT', $previousRegistrySnapshot, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_OWN_CLASS_DESCRIPTORS', $previousOwnedDescriptors, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_OWN_NETWORK_ROOTS', $previousOwnedNetworkRoots, 'Process')
  [Environment]::SetEnvironmentVariable('SIN_PC_PUBLISH_CLIENT_CLASSES', $previousPublishedClient, 'Process')
}

$folder = [System.IO.Path]::GetTempPath()
$logs = @(Get-ChildItem -LiteralPath $folder -Filter 'sin-pc-proxy-*.log' -File |
  Where-Object { $_.LastWriteTimeUtc -ge $launchedAfter } |
  Sort-Object LastWriteTimeUtc -Descending)
if ($logs.Count -eq 0) {
  Write-Warning "No factory trace file was produced during this launch. The game may have exited before loading the proxies or switched to another process."
} else {
  foreach ($log in $logs) {
    Write-Output ("OWNER_TRACE: {0}" -f $log.FullName)
  }
}
if ($GruntBridgeProbe) {
  # Only the actual launched process PID can prove an in-process bridge load.
  # Other recent log files might belong to an unrelated process.
  $specific = Join-Path $folder ("sin-pc-proxy-{0}.log" -f $game.Id)
  $observed = $false
  if (Test-Path -LiteralPath $specific -PathType Leaf) {
    $info = Get-Item -LiteralPath $specific
    if ($info.LastWriteTimeUtc -ge $launchedAfter) {
      $matched = @(Get-Content -LiteralPath $specific |
        Where-Object { $_.Contains('role=server phase=grunt-bridge-ready') })
      $observed = $matched.Count -gt 0
      $events = @(Get-Content -LiteralPath $specific |
        Where-Object { $_.Contains('role=server phase=grunt-bridge-') })
      foreach ($event in $events) { Write-Output ("OWNER_GRUNT_EVENT: {0}" -f $event) }
    }
  }
  if ($observed) {
    Write-Output "OWNER_GRUNT_BRIDGE: ABI_V1_LOADED_IN_LAUNCHED_PROCESS"
  } else {
    Write-Warning "OWNER_GRUNT_BRIDGE: NOT_PROVEN for the exact launched PID. Inspect the trace file and any child-process logs; do not infer a successful engine load."
  }
}

if ($GruntNativeHostProbe) {
  # Only the exact launched PID qualifies, and only with a fresh server log.
  # This is a DLL + ABI check, NEVER evidence of a native engine NPC.
  $specific = Join-Path $folder ("sin-pc-proxy-{0}.log" -f $game.Id)
  $observedNativeHost = $false
  if (Test-Path -LiteralPath $specific -PathType Leaf) {
    $info = Get-Item -LiteralPath $specific
    if ($info.LastWriteTimeUtc -ge $launchedAfter) {
      $events = @(Get-Content -LiteralPath $specific |
        Where-Object { $_.Contains('role=server phase=grunt-native-host-') })
      foreach ($event in $events) {
        Write-Output ("OWNER_GRUNT_NATIVE_HOST_EVENT: {0}" -f $event)
        if ($event.Contains('role=server phase=grunt-native-host-ready')) {
          $observedNativeHost = $true
        }
      }
    }
  }
  if ($observedNativeHost) {
    Write-Output "OWNER_GRUNT_NATIVE_HOST: ABI_V1_LOADED_IN_LAUNCHED_PROCESS"
  } else {
    Write-Warning "OWNER_GRUNT_NATIVE_HOST: NOT_PROVEN for exact launched PID. Inspect genuine process logs; no native NPC attachment is implied."
  }
}
# Phase1828: original full-SHA-gated native Init slot-zero witness.
# This evidence is stronger than factory-only logs but deliberately
# distinct from successful map load or a reconstructed-game Init.
# Opt-in only. Source engine must invoke ORIGINAL game DLL methods
# inside the SAME concrete PID to claim BOTH original Init booleans.
if ($InitWitness) {
  $bothFound = $false
  foreach ($log in $logs) {
    $filename = $log.Name
    if ($filename -notmatch '^sin-pc-proxy-([0-9]+)[.]log$') {
      continue
    }
    $witnessPid = $Matches[1]
    $logLines = @(Get-Content -LiteralPath $log.FullName -ErrorAction Stop)
    $clientArmed = @($logLines | Where-Object {
      $_.Contains('role=client phase=init-witness-armed') }).Count -gt 0
    $serverArmed = @($logLines | Where-Object {
      $_.Contains('role=server phase=init-witness-armed') }).Count -gt 0
    $clientTrue = @($logLines | Where-Object {
      $_.Contains('role=client phase=client-init-return-true') }).Count -gt 0
    $serverTrue = @($logLines | Where-Object {
      $_.Contains('role=server phase=server-init-return-true') }).Count -gt 0
    $clientFalse = @($logLines | Where-Object {
      $_.Contains('role=client phase=client-init-return-false') }).Count -gt 0
    $serverFalse = @($logLines | Where-Object {
      $_.Contains('role=server phase=server-init-return-false') }).Count -gt 0
    if ($clientArmed -or $serverArmed -or $clientTrue -or $serverTrue -or
        $clientFalse -or $serverFalse) {
      Write-Output ("ORIGINAL_INIT_WITNESS: pid={0} client_armed={1} server_armed={2} client_true={3} server_true={4} client_false={5} server_false={6}" -f
        $witnessPid,$clientArmed,$serverArmed,$clientTrue,$serverTrue,$clientFalse,$serverFalse)
    }
    # Source-authenticated Phase1831 post-original-Init snapshots:
    # 0 = source memory zero, 1 = source memory nonzero,
    # 2 = original global unreadable. No pointers, code or
    # original game memory contents are ever logged.
    $sourceFlags = @($logLines | Where-Object {
      $_.Contains('phase=server-init-state-') -or
      $_.Contains('phase=client-init-state-') })
    foreach ($sourceFlag in $sourceFlags) {
      Write-Output ("ORIGINAL_INIT_SOURCE_STATE: pid={0} {1}" -f $witnessPid,$sourceFlag)
    }
    if ($CaptureClassRegistry) {
      # Phase1839: these are counts/metadata comparisons reported by
      # the proxy's independent in-memory snapshot, NOT original
      # pointers or original DLL byte dumps. Do not equate any source
      # mismatch to a crash, nor a complete native class registry.
      foreach ($registryRole in @('client','server')) {
        $armLines=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-registry-snapshot-armed' -f $registryRole)) })
        $countLines=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-registry-snapshot-count' -f $registryRole)) })
        $matchLines=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-registry-snapshot-source-match' -f $registryRole)) })
        $rejectLines=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-registry-snapshot-rejected' -f $registryRole)) })
        if ($armLines.Count -gt 0 -and $countLines.Count -gt 0 -and $matchLines.Count -gt 0) {
          $capturedCount=[regex]::Match($countLines[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          $manifestMatch=[regex]::Match($matchLines[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          if ($capturedCount.Success -and $manifestMatch.Success) {
            $matchesExpected=($manifestMatch.Groups[1].Value -eq '1')
            Write-Output ("ORIGINAL_{0}_REGISTRY_OWNED_SNAPSHOT: pid={1} class_count={2} source_manifest_match={3}; original class pointers and network tables NOT replaced" -f $registryRole.ToUpperInvariant(),$witnessPid,$capturedCount.Groups[1].Value,$matchesExpected)
          } else {
            Write-Warning ("ORIGINAL_{0}_REGISTRY_SNAPSHOT_UNPARSEABLE: pid={1}" -f $registryRole.ToUpperInvariant(),$witnessPid)
          }
          if ($registryRole -eq 'server') {
            $orderedIds=@($logLines | Where-Object {
              $_.Contains('role=server phase=server-registry-snapshot-ids-sequential') -and
              $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
            Write-Output ("ORIGINAL_SERVER_REGISTRY_IDS_SEQUENTIAL: pid={0} class_ids_sequential={1}" -f $witnessPid,$orderedIds)
          }
        } elseif ($rejectLines.Count -gt 0) {
          Write-Warning ("ORIGINAL_{0}_REGISTRY_SNAPSHOT_REJECTED: pid={1} native reader rejected an unreadable/malformed class chain" -f $registryRole.ToUpperInvariant(),$witnessPid)
        } else {
          Write-Warning ("ORIGINAL_{0}_REGISTRY_SNAPSHOT_UNPROVEN: pid={1} no successful source-authenticated class snapshot observed" -f $registryRole.ToUpperInvariant(),$witnessPid)
        }
      }
    }
    if ($BuildOwnedClassDescriptors) {
      # Phase1841: each DLL builds its own 24B/20B descriptor image.
      # These images have NULL networking tables/creators, so they're
      # NOT safe to publish to the Source engine. Same-PID counts only.
      foreach ($descriptorRole in @('client','server')) {
        $armed=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-descriptor-armed' -f $descriptorRole)) }).Count -gt 0
        $counts=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-descriptor-count' -f $descriptorRole)) })
        $refused=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-descriptor-rejected' -f $descriptorRole)) })
        if ($armed -and $counts.Count -gt 0) {
          $m=[regex]::Match($counts[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          if ($m.Success) {
            $count=[int]$m.Groups[1].Value
            if ($descriptorRole -eq 'client') {
              $paired=@($logLines | Where-Object {
                $_.Contains('role=client phase=client-own-descriptor-candidate-matched') })
              $unmatched=@($logLines | Where-Object {
                $_.Contains('role=client phase=client-own-descriptor-candidate-unmatched') })
              if ($paired.Count -gt 0 -and $unmatched.Count -gt 0) {
                $pm=[regex]::Match($paired[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
                $um=[regex]::Match($unmatched[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
                if ($pm.Success -and $um.Success) {
                  Write-Output ("ORIGINAL_CLIENT_OWN_DESCRIPTOR_IMAGE_BUILT: pid={0} descriptors={1} candidate_server_matches={2} client_only={3} recv_tables_unresolved={1}; independent native 24-byte descriptors, NOT engine-published" -f $witnessPid,$count,$pm.Groups[1].Value,$um.Groups[1].Value)
                } else {
                  Write-Warning ("ORIGINAL_CLIENT_OWN_DESCRIPTOR_IMAGE_UNPROVEN: pid={0} candidate ID diagnostics missing" -f $witnessPid)
                }
              } else {
                Write-Warning ("ORIGINAL_CLIENT_OWN_DESCRIPTOR_IMAGE_UNPROVEN: pid={0} client/server name pairing evidence missing" -f $witnessPid)
              }
            } else {
              Write-Output ("ORIGINAL_SERVER_OWN_DESCRIPTOR_IMAGE_BUILT: pid={0} descriptors={1} modeled_server_ids=0..163 send_tables_unresolved={1}; independent native 20-byte descriptors, NOT engine-published" -f $witnessPid,$count)
            }
          } else {
            Write-Warning ("ORIGINAL_{0}_OWN_DESCRIPTOR_IMAGE_UNPARSEABLE: pid={1}" -f $descriptorRole.ToUpperInvariant(),$witnessPid)
          }
        } elseif ($refused.Count -gt 0) {
          Write-Warning ("ORIGINAL_{0}_OWN_DESCRIPTOR_IMAGE_REJECTED: pid={1} source list incomplete, unsafe or incompatible; game getters unchanged" -f $descriptorRole.ToUpperInvariant(),$witnessPid)
        } else {
          Write-Warning ("ORIGINAL_{0}_OWN_DESCRIPTOR_IMAGE_UNPROVEN: pid={1} no successful source-authenticated independent descriptor construction observed" -f $descriptorRole.ToUpperInvariant(),$witnessPid)
        }
      }
    }
    if ($PublishClientClassList) {
      $armed=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-armed') }).Count -gt 0
      $built=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-built') -and
        $_ -match '(?:^|\s)detail=191\s* }).Count -gt 0
      $borrowed=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-borrowed-recvtables') -and
        $_ -match '(?:^|\s)detail=191\s* }).Count -gt 0
      $returned=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-returned') -and
        $_ -match '(?:^|\s)detail=191\s* }).Count -gt 0
      if ($armed -and $built -and $borrowed -and $returned) {
        Write-Output ("ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED: pid={0} owned_nodes=191 borrowed_original_recvtables=191; native GetAllClasses returns independent class nodes to the REAL engine; original creators and networking BORROWED" -f $witnessPid)
      } elseif (@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-rejected') }).Count -gt 0) {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_REJECTED: pid={0} invalid source data; original class getter pointer retained" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_UNPROVEN: pid={0} missing native 191-node publication witness" -f $witnessPid)
      }
    }
    if ($BuildOwnedNetworkTableRoots) {
      # Phase1842 private 20B RecvTable/SendTable root metadata headers.
      # These contain copied names and SOURCE DECLARED prop counts;
      # NO actual RecvProps/SendProps, proxies or precalculated data.
      # Neither the original class network pointers nor our owned
      # ClassClass/ServerClass descriptor table pointer words change.
      foreach ($rootRole in @('client','server')) {
        $armed=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-armed' -f $rootRole)) }).Count -gt 0
        $counts=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-count' -f $rootRole)) })
        $refused=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-rejected' -f $rootRole)) })
        if ($armed -and $counts.Count -gt 0) {
          $cm=[regex]::Match($counts[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          $suffix=if($rootRole -eq 'client'){'recvprops'}else{'sendprops'}
          $properties=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-declared-{1}' -f $rootRole,$suffix)) })
          $unresolved=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-unresolved-{1}' -f $rootRole,$suffix)) })
          if($cm.Success -and $properties.Count -gt 0 -and $unresolved.Count -gt 0) {
            $pm=[regex]::Match($properties[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            $um=[regex]::Match($unresolved[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            if($pm.Success -and $um.Success) {
              Write-Output ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_BUILT: pid={1} roots={2} source_declared_props={3} unresolved_props={4}; independent native 20-byte table headers, original networking retained, NOT engine-published" -f $rootRole.ToUpperInvariant(),$witnessPid,$cm.Groups[1].Value,$pm.Groups[1].Value,$um.Groups[1].Value)
            } else {
              Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} missing property count evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
            }
          } else {
            Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} incomplete metadata evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
          }
        } elseif ($refused.Count -gt 0) {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_REJECTED: pid={1} source snapshot or private table roots invalid; original networking unaffected" -f $rootRole.ToUpperInvariant(),$witnessPid)
        } else {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} no successful independent table root construction" -f $rootRole.ToUpperInvariant(),$witnessPid)
        }
      }
    }
    if ($RecompileServerTickInterval) {
      $serverTickArmed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-armed') }).Count -gt 0
      $serverTickCalls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-called') })
      if ($serverTickArmed -and $serverTickCalls.Count -gt 0) {
        $usedTickrateOverride = @($serverTickCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_TICK_INTERVAL_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot9 and engine CommandLine IAT verified; independently compiled GetTickInterval invoked by native Source engine; used_tickrate_override={1}; full independent game NOT PROVEN" -f $witnessPid,$usedTickrateOverride)
      } elseif ($serverTickArmed) {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_UNPROVEN: pid={0} no independent tick interval install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileServerGetAllClasses) {
      $serverSlot10Armed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-armed') }).Count -gt 0
      $serverSlot10Calls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-called') })
      if ($serverSlot10Armed -and $serverSlot10Calls.Count -gt 0) {
        $nonNullAtFirstServerCall = @($serverSlot10Calls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot10 verified; native method read the relocated original BSS server-class list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstServerCall)
      } elseif ($serverSlot10Armed) {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllServerClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientGetAllClasses) {
      $recompiledClassGetterArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-armed') }).Count -gt 0
      $classGetterCalls = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-called') })
      if ($recompiledClassGetterArmed -and $classGetterCalls.Count -gt 0) {
        $nonNullAtFirstCall = @($classGetterCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_CLIENT_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA/vtable/slot5 verified; independent native function read relocated original BSS class-list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstCall)
      } elseif ($recompiledClassGetterArmed) {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientSlot29) {
      $recompiledArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-armed') }).Count -gt 0
      $recompiledCalled = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-called') }).Count -gt 0
      if ($recompiledArmed -and $recompiledCalled) {
        Write-Output ("ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA-vtable verified; independent native function returned 48 and was invoked by live engine; full independent game NOT PROVEN" -f $witnessPid)
      } elseif ($recompiledArmed) {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_NOT_CALLED: pid={0} installed but no engine slot29 invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_UNPROVEN: pid={0} no independent slot29 install evidence for this PID" -f $witnessPid)
      }
    }
    if ($clientArmed -and $serverArmed -and $clientTrue -and $serverTrue) {
      Write-Output ("ORIGINAL_INIT_BOTH_OBSERVED: pid={0} both original 2006 PE32 game Init methods returned nonzero; engine map/player and reconstructed replacement boot NOT PROVEN" -f $witnessPid)
      $bothFound = $true
      if ($ObserveEngineModules -and -not $sawAll -and
          $witnessPid -ceq [string]$game.Id) {
        Write-Output ("OWNER_SAME_PID_PROXY_INIT_WITHOUT_MODULE_ENUMERATION: pid={0} both source-authenticated proxy Init witnesses executed; engine.dll path NOT independently enumerated" -f $witnessPid)
      }
    }
  }
  if (-not $bothFound) {
    Write-Warning "ORIGINAL_INIT_BOTH_UNPROVEN: no SAME-PID evidence that both SHA-pinned original game DLL Init calls returned true. Check all launcher/proxy logs. Neither game boot nor the reconstructed replacement is established."
  }
}
Write-Output "The logs stay on this PC. No original DLLs or pseudocode were uploaded."
 }).Count -gt 0
      $borrowed=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-borrowed-recvtables detail=191') }).Count -gt 0
      $returned=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-returned detail=191') }).Count -gt 0
      if ($armed -and $built -and $borrowed -and $returned) {
        Write-Output ("ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED: pid={0} owned_nodes=191 borrowed_original_recvtables=191; native GetAllClasses returns independent class nodes to the REAL engine; original creators and networking BORROWED" -f $witnessPid)
      } elseif (@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-rejected') }).Count -gt 0) {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_REJECTED: pid={0} invalid source data; original class getter pointer retained" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_UNPROVEN: pid={0} missing native 191-node publication witness" -f $witnessPid)
      }
    }
    if ($BuildOwnedNetworkTableRoots) {
      # Phase1842 private 20B RecvTable/SendTable root metadata headers.
      # These contain copied names and SOURCE DECLARED prop counts;
      # NO actual RecvProps/SendProps, proxies or precalculated data.
      # Neither the original class network pointers nor our owned
      # ClassClass/ServerClass descriptor table pointer words change.
      foreach ($rootRole in @('client','server')) {
        $armed=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-armed' -f $rootRole)) }).Count -gt 0
        $counts=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-count' -f $rootRole)) })
        $refused=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-rejected' -f $rootRole)) })
        if ($armed -and $counts.Count -gt 0) {
          $cm=[regex]::Match($counts[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          $suffix=if($rootRole -eq 'client'){'recvprops'}else{'sendprops'}
          $properties=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-declared-{1}' -f $rootRole,$suffix)) })
          $unresolved=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-unresolved-{1}' -f $rootRole,$suffix)) })
          if($cm.Success -and $properties.Count -gt 0 -and $unresolved.Count -gt 0) {
            $pm=[regex]::Match($properties[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            $um=[regex]::Match($unresolved[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            if($pm.Success -and $um.Success) {
              Write-Output ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_BUILT: pid={1} roots={2} source_declared_props={3} unresolved_props={4}; independent native 20-byte table headers, original networking retained, NOT engine-published" -f $rootRole.ToUpperInvariant(),$witnessPid,$cm.Groups[1].Value,$pm.Groups[1].Value,$um.Groups[1].Value)
            } else {
              Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} missing property count evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
            }
          } else {
            Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} incomplete metadata evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
          }
        } elseif ($refused.Count -gt 0) {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_REJECTED: pid={1} source snapshot or private table roots invalid; original networking unaffected" -f $rootRole.ToUpperInvariant(),$witnessPid)
        } else {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} no successful independent table root construction" -f $rootRole.ToUpperInvariant(),$witnessPid)
        }
      }
    }
    if ($RecompileServerTickInterval) {
      $serverTickArmed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-armed') }).Count -gt 0
      $serverTickCalls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-called') })
      if ($serverTickArmed -and $serverTickCalls.Count -gt 0) {
        $usedTickrateOverride = @($serverTickCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_TICK_INTERVAL_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot9 and engine CommandLine IAT verified; independently compiled GetTickInterval invoked by native Source engine; used_tickrate_override={1}; full independent game NOT PROVEN" -f $witnessPid,$usedTickrateOverride)
      } elseif ($serverTickArmed) {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_UNPROVEN: pid={0} no independent tick interval install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileServerGetAllClasses) {
      $serverSlot10Armed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-armed') }).Count -gt 0
      $serverSlot10Calls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-called') })
      if ($serverSlot10Armed -and $serverSlot10Calls.Count -gt 0) {
        $nonNullAtFirstServerCall = @($serverSlot10Calls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot10 verified; native method read the relocated original BSS server-class list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstServerCall)
      } elseif ($serverSlot10Armed) {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllServerClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientGetAllClasses) {
      $recompiledClassGetterArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-armed') }).Count -gt 0
      $classGetterCalls = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-called') })
      if ($recompiledClassGetterArmed -and $classGetterCalls.Count -gt 0) {
        $nonNullAtFirstCall = @($classGetterCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_CLIENT_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA/vtable/slot5 verified; independent native function read relocated original BSS class-list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstCall)
      } elseif ($recompiledClassGetterArmed) {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientSlot29) {
      $recompiledArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-armed') }).Count -gt 0
      $recompiledCalled = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-called') }).Count -gt 0
      if ($recompiledArmed -and $recompiledCalled) {
        Write-Output ("ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA-vtable verified; independent native function returned 48 and was invoked by live engine; full independent game NOT PROVEN" -f $witnessPid)
      } elseif ($recompiledArmed) {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_NOT_CALLED: pid={0} installed but no engine slot29 invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_UNPROVEN: pid={0} no independent slot29 install evidence for this PID" -f $witnessPid)
      }
    }
    if ($clientArmed -and $serverArmed -and $clientTrue -and $serverTrue) {
      Write-Output ("ORIGINAL_INIT_BOTH_OBSERVED: pid={0} both original 2006 PE32 game Init methods returned nonzero; engine map/player and reconstructed replacement boot NOT PROVEN" -f $witnessPid)
      $bothFound = $true
      if ($ObserveEngineModules -and -not $sawAll -and
          $witnessPid -ceq [string]$game.Id) {
        Write-Output ("OWNER_SAME_PID_PROXY_INIT_WITHOUT_MODULE_ENUMERATION: pid={0} both source-authenticated proxy Init witnesses executed; engine.dll path NOT independently enumerated" -f $witnessPid)
      }
    }
  }
  if (-not $bothFound) {
    Write-Warning "ORIGINAL_INIT_BOTH_UNPROVEN: no SAME-PID evidence that both SHA-pinned original game DLL Init calls returned true. Check all launcher/proxy logs. Neither game boot nor the reconstructed replacement is established."
  }
}
Write-Output "The logs stay on this PC. No original DLLs or pseudocode were uploaded."
 }).Count -gt 0
      $returned=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-returned detail=191') }).Count -gt 0
      if ($armed -and $built -and $borrowed -and $returned) {
        Write-Output ("ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED: pid={0} owned_nodes=191 borrowed_original_recvtables=191; native GetAllClasses returns independent class nodes to the REAL engine; original creators and networking BORROWED" -f $witnessPid)
      } elseif (@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-rejected') }).Count -gt 0) {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_REJECTED: pid={0} invalid source data; original class getter pointer retained" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_UNPROVEN: pid={0} missing native 191-node publication witness" -f $witnessPid)
      }
    }
    if ($BuildOwnedNetworkTableRoots) {
      # Phase1842 private 20B RecvTable/SendTable root metadata headers.
      # These contain copied names and SOURCE DECLARED prop counts;
      # NO actual RecvProps/SendProps, proxies or precalculated data.
      # Neither the original class network pointers nor our owned
      # ClassClass/ServerClass descriptor table pointer words change.
      foreach ($rootRole in @('client','server')) {
        $armed=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-armed' -f $rootRole)) }).Count -gt 0
        $counts=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-count' -f $rootRole)) })
        $refused=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-rejected' -f $rootRole)) })
        if ($armed -and $counts.Count -gt 0) {
          $cm=[regex]::Match($counts[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          $suffix=if($rootRole -eq 'client'){'recvprops'}else{'sendprops'}
          $properties=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-declared-{1}' -f $rootRole,$suffix)) })
          $unresolved=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-unresolved-{1}' -f $rootRole,$suffix)) })
          if($cm.Success -and $properties.Count -gt 0 -and $unresolved.Count -gt 0) {
            $pm=[regex]::Match($properties[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            $um=[regex]::Match($unresolved[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            if($pm.Success -and $um.Success) {
              Write-Output ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_BUILT: pid={1} roots={2} source_declared_props={3} unresolved_props={4}; independent native 20-byte table headers, original networking retained, NOT engine-published" -f $rootRole.ToUpperInvariant(),$witnessPid,$cm.Groups[1].Value,$pm.Groups[1].Value,$um.Groups[1].Value)
            } else {
              Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} missing property count evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
            }
          } else {
            Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} incomplete metadata evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
          }
        } elseif ($refused.Count -gt 0) {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_REJECTED: pid={1} source snapshot or private table roots invalid; original networking unaffected" -f $rootRole.ToUpperInvariant(),$witnessPid)
        } else {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} no successful independent table root construction" -f $rootRole.ToUpperInvariant(),$witnessPid)
        }
      }
    }
    if ($RecompileServerTickInterval) {
      $serverTickArmed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-armed') }).Count -gt 0
      $serverTickCalls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-called') })
      if ($serverTickArmed -and $serverTickCalls.Count -gt 0) {
        $usedTickrateOverride = @($serverTickCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_TICK_INTERVAL_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot9 and engine CommandLine IAT verified; independently compiled GetTickInterval invoked by native Source engine; used_tickrate_override={1}; full independent game NOT PROVEN" -f $witnessPid,$usedTickrateOverride)
      } elseif ($serverTickArmed) {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_UNPROVEN: pid={0} no independent tick interval install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileServerGetAllClasses) {
      $serverSlot10Armed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-armed') }).Count -gt 0
      $serverSlot10Calls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-called') })
      if ($serverSlot10Armed -and $serverSlot10Calls.Count -gt 0) {
        $nonNullAtFirstServerCall = @($serverSlot10Calls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot10 verified; native method read the relocated original BSS server-class list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstServerCall)
      } elseif ($serverSlot10Armed) {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllServerClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientGetAllClasses) {
      $recompiledClassGetterArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-armed') }).Count -gt 0
      $classGetterCalls = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-called') })
      if ($recompiledClassGetterArmed -and $classGetterCalls.Count -gt 0) {
        $nonNullAtFirstCall = @($classGetterCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_CLIENT_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA/vtable/slot5 verified; independent native function read relocated original BSS class-list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstCall)
      } elseif ($recompiledClassGetterArmed) {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientSlot29) {
      $recompiledArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-armed') }).Count -gt 0
      $recompiledCalled = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-called') }).Count -gt 0
      if ($recompiledArmed -and $recompiledCalled) {
        Write-Output ("ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA-vtable verified; independent native function returned 48 and was invoked by live engine; full independent game NOT PROVEN" -f $witnessPid)
      } elseif ($recompiledArmed) {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_NOT_CALLED: pid={0} installed but no engine slot29 invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_UNPROVEN: pid={0} no independent slot29 install evidence for this PID" -f $witnessPid)
      }
    }
    if ($clientArmed -and $serverArmed -and $clientTrue -and $serverTrue) {
      Write-Output ("ORIGINAL_INIT_BOTH_OBSERVED: pid={0} both original 2006 PE32 game Init methods returned nonzero; engine map/player and reconstructed replacement boot NOT PROVEN" -f $witnessPid)
      $bothFound = $true
      if ($ObserveEngineModules -and -not $sawAll -and
          $witnessPid -ceq [string]$game.Id) {
        Write-Output ("OWNER_SAME_PID_PROXY_INIT_WITHOUT_MODULE_ENUMERATION: pid={0} both source-authenticated proxy Init witnesses executed; engine.dll path NOT independently enumerated" -f $witnessPid)
      }
    }
  }
  if (-not $bothFound) {
    Write-Warning "ORIGINAL_INIT_BOTH_UNPROVEN: no SAME-PID evidence that both SHA-pinned original game DLL Init calls returned true. Check all launcher/proxy logs. Neither game boot nor the reconstructed replacement is established."
  }
}
Write-Output "The logs stay on this PC. No original DLLs or pseudocode were uploaded."
 }).Count -gt 0
      $borrowed=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-borrowed-recvtables detail=191') }).Count -gt 0
      $returned=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-returned detail=191') }).Count -gt 0
      if ($armed -and $built -and $borrowed -and $returned) {
        Write-Output ("ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED: pid={0} owned_nodes=191 borrowed_original_recvtables=191; native GetAllClasses returns independent class nodes to the REAL engine; original creators and networking BORROWED" -f $witnessPid)
      } elseif (@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-rejected') }).Count -gt 0) {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_REJECTED: pid={0} invalid source data; original class getter pointer retained" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_UNPROVEN: pid={0} missing native 191-node publication witness" -f $witnessPid)
      }
    }
    if ($BuildOwnedNetworkTableRoots) {
      # Phase1842 private 20B RecvTable/SendTable root metadata headers.
      # These contain copied names and SOURCE DECLARED prop counts;
      # NO actual RecvProps/SendProps, proxies or precalculated data.
      # Neither the original class network pointers nor our owned
      # ClassClass/ServerClass descriptor table pointer words change.
      foreach ($rootRole in @('client','server')) {
        $armed=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-armed' -f $rootRole)) }).Count -gt 0
        $counts=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-count' -f $rootRole)) })
        $refused=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-rejected' -f $rootRole)) })
        if ($armed -and $counts.Count -gt 0) {
          $cm=[regex]::Match($counts[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          $suffix=if($rootRole -eq 'client'){'recvprops'}else{'sendprops'}
          $properties=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-declared-{1}' -f $rootRole,$suffix)) })
          $unresolved=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-unresolved-{1}' -f $rootRole,$suffix)) })
          if($cm.Success -and $properties.Count -gt 0 -and $unresolved.Count -gt 0) {
            $pm=[regex]::Match($properties[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            $um=[regex]::Match($unresolved[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            if($pm.Success -and $um.Success) {
              Write-Output ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_BUILT: pid={1} roots={2} source_declared_props={3} unresolved_props={4}; independent native 20-byte table headers, original networking retained, NOT engine-published" -f $rootRole.ToUpperInvariant(),$witnessPid,$cm.Groups[1].Value,$pm.Groups[1].Value,$um.Groups[1].Value)
            } else {
              Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} missing property count evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
            }
          } else {
            Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} incomplete metadata evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
          }
        } elseif ($refused.Count -gt 0) {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_REJECTED: pid={1} source snapshot or private table roots invalid; original networking unaffected" -f $rootRole.ToUpperInvariant(),$witnessPid)
        } else {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} no successful independent table root construction" -f $rootRole.ToUpperInvariant(),$witnessPid)
        }
      }
    }
    if ($RecompileServerTickInterval) {
      $serverTickArmed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-armed') }).Count -gt 0
      $serverTickCalls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-called') })
      if ($serverTickArmed -and $serverTickCalls.Count -gt 0) {
        $usedTickrateOverride = @($serverTickCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_TICK_INTERVAL_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot9 and engine CommandLine IAT verified; independently compiled GetTickInterval invoked by native Source engine; used_tickrate_override={1}; full independent game NOT PROVEN" -f $witnessPid,$usedTickrateOverride)
      } elseif ($serverTickArmed) {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_UNPROVEN: pid={0} no independent tick interval install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileServerGetAllClasses) {
      $serverSlot10Armed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-armed') }).Count -gt 0
      $serverSlot10Calls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-called') })
      if ($serverSlot10Armed -and $serverSlot10Calls.Count -gt 0) {
        $nonNullAtFirstServerCall = @($serverSlot10Calls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot10 verified; native method read the relocated original BSS server-class list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstServerCall)
      } elseif ($serverSlot10Armed) {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllServerClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientGetAllClasses) {
      $recompiledClassGetterArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-armed') }).Count -gt 0
      $classGetterCalls = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-called') })
      if ($recompiledClassGetterArmed -and $classGetterCalls.Count -gt 0) {
        $nonNullAtFirstCall = @($classGetterCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_CLIENT_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA/vtable/slot5 verified; independent native function read relocated original BSS class-list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstCall)
      } elseif ($recompiledClassGetterArmed) {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientSlot29) {
      $recompiledArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-armed') }).Count -gt 0
      $recompiledCalled = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-called') }).Count -gt 0
      if ($recompiledArmed -and $recompiledCalled) {
        Write-Output ("ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA-vtable verified; independent native function returned 48 and was invoked by live engine; full independent game NOT PROVEN" -f $witnessPid)
      } elseif ($recompiledArmed) {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_NOT_CALLED: pid={0} installed but no engine slot29 invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_UNPROVEN: pid={0} no independent slot29 install evidence for this PID" -f $witnessPid)
      }
    }
    if ($clientArmed -and $serverArmed -and $clientTrue -and $serverTrue) {
      Write-Output ("ORIGINAL_INIT_BOTH_OBSERVED: pid={0} both original 2006 PE32 game Init methods returned nonzero; engine map/player and reconstructed replacement boot NOT PROVEN" -f $witnessPid)
      $bothFound = $true
      if ($ObserveEngineModules -and -not $sawAll -and
          $witnessPid -ceq [string]$game.Id) {
        Write-Output ("OWNER_SAME_PID_PROXY_INIT_WITHOUT_MODULE_ENUMERATION: pid={0} both source-authenticated proxy Init witnesses executed; engine.dll path NOT independently enumerated" -f $witnessPid)
      }
    }
  }
  if (-not $bothFound) {
    Write-Warning "ORIGINAL_INIT_BOTH_UNPROVEN: no SAME-PID evidence that both SHA-pinned original game DLL Init calls returned true. Check all launcher/proxy logs. Neither game boot nor the reconstructed replacement is established."
  }
}
Write-Output "The logs stay on this PC. No original DLLs or pseudocode were uploaded."
 }).Count -gt 0
      if ($armed -and $built -and $borrowed -and $returned) {
        Write-Output ("ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED: pid={0} owned_nodes=191 borrowed_original_recvtables=191; native GetAllClasses returns independent class nodes to the REAL engine; original creators and networking BORROWED" -f $witnessPid)
      } elseif (@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-rejected') }).Count -gt 0) {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_REJECTED: pid={0} invalid source data; original class getter pointer retained" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_UNPROVEN: pid={0} missing native 191-node publication witness" -f $witnessPid)
      }
    }
    if ($BuildOwnedNetworkTableRoots) {
      # Phase1842 private 20B RecvTable/SendTable root metadata headers.
      # These contain copied names and SOURCE DECLARED prop counts;
      # NO actual RecvProps/SendProps, proxies or precalculated data.
      # Neither the original class network pointers nor our owned
      # ClassClass/ServerClass descriptor table pointer words change.
      foreach ($rootRole in @('client','server')) {
        $armed=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-armed' -f $rootRole)) }).Count -gt 0
        $counts=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-count' -f $rootRole)) })
        $refused=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-rejected' -f $rootRole)) })
        if ($armed -and $counts.Count -gt 0) {
          $cm=[regex]::Match($counts[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          $suffix=if($rootRole -eq 'client'){'recvprops'}else{'sendprops'}
          $properties=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-declared-{1}' -f $rootRole,$suffix)) })
          $unresolved=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-unresolved-{1}' -f $rootRole,$suffix)) })
          if($cm.Success -and $properties.Count -gt 0 -and $unresolved.Count -gt 0) {
            $pm=[regex]::Match($properties[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            $um=[regex]::Match($unresolved[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            if($pm.Success -and $um.Success) {
              Write-Output ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_BUILT: pid={1} roots={2} source_declared_props={3} unresolved_props={4}; independent native 20-byte table headers, original networking retained, NOT engine-published" -f $rootRole.ToUpperInvariant(),$witnessPid,$cm.Groups[1].Value,$pm.Groups[1].Value,$um.Groups[1].Value)
            } else {
              Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} missing property count evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
            }
          } else {
            Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} incomplete metadata evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
          }
        } elseif ($refused.Count -gt 0) {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_REJECTED: pid={1} source snapshot or private table roots invalid; original networking unaffected" -f $rootRole.ToUpperInvariant(),$witnessPid)
        } else {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} no successful independent table root construction" -f $rootRole.ToUpperInvariant(),$witnessPid)
        }
      }
    }
    if ($RecompileServerTickInterval) {
      $serverTickArmed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-armed') }).Count -gt 0
      $serverTickCalls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-called') })
      if ($serverTickArmed -and $serverTickCalls.Count -gt 0) {
        $usedTickrateOverride = @($serverTickCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_TICK_INTERVAL_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot9 and engine CommandLine IAT verified; independently compiled GetTickInterval invoked by native Source engine; used_tickrate_override={1}; full independent game NOT PROVEN" -f $witnessPid,$usedTickrateOverride)
      } elseif ($serverTickArmed) {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_UNPROVEN: pid={0} no independent tick interval install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileServerGetAllClasses) {
      $serverSlot10Armed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-armed') }).Count -gt 0
      $serverSlot10Calls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-called') })
      if ($serverSlot10Armed -and $serverSlot10Calls.Count -gt 0) {
        $nonNullAtFirstServerCall = @($serverSlot10Calls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot10 verified; native method read the relocated original BSS server-class list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstServerCall)
      } elseif ($serverSlot10Armed) {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllServerClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientGetAllClasses) {
      $recompiledClassGetterArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-armed') }).Count -gt 0
      $classGetterCalls = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-called') })
      if ($recompiledClassGetterArmed -and $classGetterCalls.Count -gt 0) {
        $nonNullAtFirstCall = @($classGetterCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_CLIENT_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA/vtable/slot5 verified; independent native function read relocated original BSS class-list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstCall)
      } elseif ($recompiledClassGetterArmed) {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientSlot29) {
      $recompiledArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-armed') }).Count -gt 0
      $recompiledCalled = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-called') }).Count -gt 0
      if ($recompiledArmed -and $recompiledCalled) {
        Write-Output ("ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA-vtable verified; independent native function returned 48 and was invoked by live engine; full independent game NOT PROVEN" -f $witnessPid)
      } elseif ($recompiledArmed) {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_NOT_CALLED: pid={0} installed but no engine slot29 invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_UNPROVEN: pid={0} no independent slot29 install evidence for this PID" -f $witnessPid)
      }
    }
    if ($clientArmed -and $serverArmed -and $clientTrue -and $serverTrue) {
      Write-Output ("ORIGINAL_INIT_BOTH_OBSERVED: pid={0} both original 2006 PE32 game Init methods returned nonzero; engine map/player and reconstructed replacement boot NOT PROVEN" -f $witnessPid)
      $bothFound = $true
      if ($ObserveEngineModules -and -not $sawAll -and
          $witnessPid -ceq [string]$game.Id) {
        Write-Output ("OWNER_SAME_PID_PROXY_INIT_WITHOUT_MODULE_ENUMERATION: pid={0} both source-authenticated proxy Init witnesses executed; engine.dll path NOT independently enumerated" -f $witnessPid)
      }
    }
  }
  if (-not $bothFound) {
    Write-Warning "ORIGINAL_INIT_BOTH_UNPROVEN: no SAME-PID evidence that both SHA-pinned original game DLL Init calls returned true. Check all launcher/proxy logs. Neither game boot nor the reconstructed replacement is established."
  }
}
Write-Output "The logs stay on this PC. No original DLLs or pseudocode were uploaded."
 }).Count -gt 0
      $borrowed=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-borrowed-recvtables detail=191') }).Count -gt 0
      $returned=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-returned detail=191') }).Count -gt 0
      if ($armed -and $built -and $borrowed -and $returned) {
        Write-Output ("ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED: pid={0} owned_nodes=191 borrowed_original_recvtables=191; native GetAllClasses returns independent class nodes to the REAL engine; original creators and networking BORROWED" -f $witnessPid)
      } elseif (@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-rejected') }).Count -gt 0) {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_REJECTED: pid={0} invalid source data; original class getter pointer retained" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_UNPROVEN: pid={0} missing native 191-node publication witness" -f $witnessPid)
      }
    }
    if ($BuildOwnedNetworkTableRoots) {
      # Phase1842 private 20B RecvTable/SendTable root metadata headers.
      # These contain copied names and SOURCE DECLARED prop counts;
      # NO actual RecvProps/SendProps, proxies or precalculated data.
      # Neither the original class network pointers nor our owned
      # ClassClass/ServerClass descriptor table pointer words change.
      foreach ($rootRole in @('client','server')) {
        $armed=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-armed' -f $rootRole)) }).Count -gt 0
        $counts=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-count' -f $rootRole)) })
        $refused=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-rejected' -f $rootRole)) })
        if ($armed -and $counts.Count -gt 0) {
          $cm=[regex]::Match($counts[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          $suffix=if($rootRole -eq 'client'){'recvprops'}else{'sendprops'}
          $properties=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-declared-{1}' -f $rootRole,$suffix)) })
          $unresolved=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-unresolved-{1}' -f $rootRole,$suffix)) })
          if($cm.Success -and $properties.Count -gt 0 -and $unresolved.Count -gt 0) {
            $pm=[regex]::Match($properties[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            $um=[regex]::Match($unresolved[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            if($pm.Success -and $um.Success) {
              Write-Output ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_BUILT: pid={1} roots={2} source_declared_props={3} unresolved_props={4}; independent native 20-byte table headers, original networking retained, NOT engine-published" -f $rootRole.ToUpperInvariant(),$witnessPid,$cm.Groups[1].Value,$pm.Groups[1].Value,$um.Groups[1].Value)
            } else {
              Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} missing property count evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
            }
          } else {
            Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} incomplete metadata evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
          }
        } elseif ($refused.Count -gt 0) {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_REJECTED: pid={1} source snapshot or private table roots invalid; original networking unaffected" -f $rootRole.ToUpperInvariant(),$witnessPid)
        } else {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} no successful independent table root construction" -f $rootRole.ToUpperInvariant(),$witnessPid)
        }
      }
    }
    if ($RecompileServerTickInterval) {
      $serverTickArmed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-armed') }).Count -gt 0
      $serverTickCalls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-called') })
      if ($serverTickArmed -and $serverTickCalls.Count -gt 0) {
        $usedTickrateOverride = @($serverTickCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_TICK_INTERVAL_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot9 and engine CommandLine IAT verified; independently compiled GetTickInterval invoked by native Source engine; used_tickrate_override={1}; full independent game NOT PROVEN" -f $witnessPid,$usedTickrateOverride)
      } elseif ($serverTickArmed) {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_UNPROVEN: pid={0} no independent tick interval install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileServerGetAllClasses) {
      $serverSlot10Armed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-armed') }).Count -gt 0
      $serverSlot10Calls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-called') })
      if ($serverSlot10Armed -and $serverSlot10Calls.Count -gt 0) {
        $nonNullAtFirstServerCall = @($serverSlot10Calls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot10 verified; native method read the relocated original BSS server-class list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstServerCall)
      } elseif ($serverSlot10Armed) {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllServerClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientGetAllClasses) {
      $recompiledClassGetterArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-armed') }).Count -gt 0
      $classGetterCalls = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-called') })
      if ($recompiledClassGetterArmed -and $classGetterCalls.Count -gt 0) {
        $nonNullAtFirstCall = @($classGetterCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_CLIENT_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA/vtable/slot5 verified; independent native function read relocated original BSS class-list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstCall)
      } elseif ($recompiledClassGetterArmed) {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientSlot29) {
      $recompiledArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-armed') }).Count -gt 0
      $recompiledCalled = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-called') }).Count -gt 0
      if ($recompiledArmed -and $recompiledCalled) {
        Write-Output ("ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA-vtable verified; independent native function returned 48 and was invoked by live engine; full independent game NOT PROVEN" -f $witnessPid)
      } elseif ($recompiledArmed) {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_NOT_CALLED: pid={0} installed but no engine slot29 invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_UNPROVEN: pid={0} no independent slot29 install evidence for this PID" -f $witnessPid)
      }
    }
    if ($clientArmed -and $serverArmed -and $clientTrue -and $serverTrue) {
      Write-Output ("ORIGINAL_INIT_BOTH_OBSERVED: pid={0} both original 2006 PE32 game Init methods returned nonzero; engine map/player and reconstructed replacement boot NOT PROVEN" -f $witnessPid)
      $bothFound = $true
      if ($ObserveEngineModules -and -not $sawAll -and
          $witnessPid -ceq [string]$game.Id) {
        Write-Output ("OWNER_SAME_PID_PROXY_INIT_WITHOUT_MODULE_ENUMERATION: pid={0} both source-authenticated proxy Init witnesses executed; engine.dll path NOT independently enumerated" -f $witnessPid)
      }
    }
  }
  if (-not $bothFound) {
    Write-Warning "ORIGINAL_INIT_BOTH_UNPROVEN: no SAME-PID evidence that both SHA-pinned original game DLL Init calls returned true. Check all launcher/proxy logs. Neither game boot nor the reconstructed replacement is established."
  }
}
Write-Output "The logs stay on this PC. No original DLLs or pseudocode were uploaded."
 }).Count -gt 0
      $returned=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-returned detail=191') }).Count -gt 0
      if ($armed -and $built -and $borrowed -and $returned) {
        Write-Output ("ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED: pid={0} owned_nodes=191 borrowed_original_recvtables=191; native GetAllClasses returns independent class nodes to the REAL engine; original creators and networking BORROWED" -f $witnessPid)
      } elseif (@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-rejected') }).Count -gt 0) {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_REJECTED: pid={0} invalid source data; original class getter pointer retained" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_UNPROVEN: pid={0} missing native 191-node publication witness" -f $witnessPid)
      }
    }
    if ($BuildOwnedNetworkTableRoots) {
      # Phase1842 private 20B RecvTable/SendTable root metadata headers.
      # These contain copied names and SOURCE DECLARED prop counts;
      # NO actual RecvProps/SendProps, proxies or precalculated data.
      # Neither the original class network pointers nor our owned
      # ClassClass/ServerClass descriptor table pointer words change.
      foreach ($rootRole in @('client','server')) {
        $armed=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-armed' -f $rootRole)) }).Count -gt 0
        $counts=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-count' -f $rootRole)) })
        $refused=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-rejected' -f $rootRole)) })
        if ($armed -and $counts.Count -gt 0) {
          $cm=[regex]::Match($counts[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          $suffix=if($rootRole -eq 'client'){'recvprops'}else{'sendprops'}
          $properties=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-declared-{1}' -f $rootRole,$suffix)) })
          $unresolved=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-unresolved-{1}' -f $rootRole,$suffix)) })
          if($cm.Success -and $properties.Count -gt 0 -and $unresolved.Count -gt 0) {
            $pm=[regex]::Match($properties[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            $um=[regex]::Match($unresolved[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            if($pm.Success -and $um.Success) {
              Write-Output ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_BUILT: pid={1} roots={2} source_declared_props={3} unresolved_props={4}; independent native 20-byte table headers, original networking retained, NOT engine-published" -f $rootRole.ToUpperInvariant(),$witnessPid,$cm.Groups[1].Value,$pm.Groups[1].Value,$um.Groups[1].Value)
            } else {
              Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} missing property count evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
            }
          } else {
            Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} incomplete metadata evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
          }
        } elseif ($refused.Count -gt 0) {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_REJECTED: pid={1} source snapshot or private table roots invalid; original networking unaffected" -f $rootRole.ToUpperInvariant(),$witnessPid)
        } else {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} no successful independent table root construction" -f $rootRole.ToUpperInvariant(),$witnessPid)
        }
      }
    }
    if ($RecompileServerTickInterval) {
      $serverTickArmed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-armed') }).Count -gt 0
      $serverTickCalls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-called') })
      if ($serverTickArmed -and $serverTickCalls.Count -gt 0) {
        $usedTickrateOverride = @($serverTickCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_TICK_INTERVAL_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot9 and engine CommandLine IAT verified; independently compiled GetTickInterval invoked by native Source engine; used_tickrate_override={1}; full independent game NOT PROVEN" -f $witnessPid,$usedTickrateOverride)
      } elseif ($serverTickArmed) {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_UNPROVEN: pid={0} no independent tick interval install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileServerGetAllClasses) {
      $serverSlot10Armed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-armed') }).Count -gt 0
      $serverSlot10Calls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-called') })
      if ($serverSlot10Armed -and $serverSlot10Calls.Count -gt 0) {
        $nonNullAtFirstServerCall = @($serverSlot10Calls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot10 verified; native method read the relocated original BSS server-class list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstServerCall)
      } elseif ($serverSlot10Armed) {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllServerClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientGetAllClasses) {
      $recompiledClassGetterArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-armed') }).Count -gt 0
      $classGetterCalls = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-called') })
      if ($recompiledClassGetterArmed -and $classGetterCalls.Count -gt 0) {
        $nonNullAtFirstCall = @($classGetterCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_CLIENT_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA/vtable/slot5 verified; independent native function read relocated original BSS class-list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstCall)
      } elseif ($recompiledClassGetterArmed) {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientSlot29) {
      $recompiledArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-armed') }).Count -gt 0
      $recompiledCalled = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-called') }).Count -gt 0
      if ($recompiledArmed -and $recompiledCalled) {
        Write-Output ("ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA-vtable verified; independent native function returned 48 and was invoked by live engine; full independent game NOT PROVEN" -f $witnessPid)
      } elseif ($recompiledArmed) {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_NOT_CALLED: pid={0} installed but no engine slot29 invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_UNPROVEN: pid={0} no independent slot29 install evidence for this PID" -f $witnessPid)
      }
    }
    if ($clientArmed -and $serverArmed -and $clientTrue -and $serverTrue) {
      Write-Output ("ORIGINAL_INIT_BOTH_OBSERVED: pid={0} both original 2006 PE32 game Init methods returned nonzero; engine map/player and reconstructed replacement boot NOT PROVEN" -f $witnessPid)
      $bothFound = $true
      if ($ObserveEngineModules -and -not $sawAll -and
          $witnessPid -ceq [string]$game.Id) {
        Write-Output ("OWNER_SAME_PID_PROXY_INIT_WITHOUT_MODULE_ENUMERATION: pid={0} both source-authenticated proxy Init witnesses executed; engine.dll path NOT independently enumerated" -f $witnessPid)
      }
    }
  }
  if (-not $bothFound) {
    Write-Warning "ORIGINAL_INIT_BOTH_UNPROVEN: no SAME-PID evidence that both SHA-pinned original game DLL Init calls returned true. Check all launcher/proxy logs. Neither game boot nor the reconstructed replacement is established."
  }
}
Write-Output "The logs stay on this PC. No original DLLs or pseudocode were uploaded."
 }).Count -gt 0
      $borrowed=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-borrowed-recvtables detail=191') }).Count -gt 0
      $returned=@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-returned detail=191') }).Count -gt 0
      if ($armed -and $built -and $borrowed -and $returned) {
        Write-Output ("ORIGINAL_CLIENT_OWN_CLASS_LIST_ENGINE_RETURNED: pid={0} owned_nodes=191 borrowed_original_recvtables=191; native GetAllClasses returns independent class nodes to the REAL engine; original creators and networking BORROWED" -f $witnessPid)
      } elseif (@($logLines | Where-Object {
        $_.Contains('role=client phase=client-published-class-list-rejected') }).Count -gt 0) {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_REJECTED: pid={0} invalid source data; original class getter pointer retained" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_OWN_CLASS_LIST_UNPROVEN: pid={0} missing native 191-node publication witness" -f $witnessPid)
      }
    }
    if ($BuildOwnedNetworkTableRoots) {
      # Phase1842 private 20B RecvTable/SendTable root metadata headers.
      # These contain copied names and SOURCE DECLARED prop counts;
      # NO actual RecvProps/SendProps, proxies or precalculated data.
      # Neither the original class network pointers nor our owned
      # ClassClass/ServerClass descriptor table pointer words change.
      foreach ($rootRole in @('client','server')) {
        $armed=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-armed' -f $rootRole)) }).Count -gt 0
        $counts=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-count' -f $rootRole)) })
        $refused=@($logLines | Where-Object {
          $_.Contains(('role={0} phase={0}-own-network-roots-rejected' -f $rootRole)) })
        if ($armed -and $counts.Count -gt 0) {
          $cm=[regex]::Match($counts[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
          $suffix=if($rootRole -eq 'client'){'recvprops'}else{'sendprops'}
          $properties=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-declared-{1}' -f $rootRole,$suffix)) })
          $unresolved=@($logLines | Where-Object {
            $_.Contains(('role={0} phase={0}-own-network-roots-unresolved-{1}' -f $rootRole,$suffix)) })
          if($cm.Success -and $properties.Count -gt 0 -and $unresolved.Count -gt 0) {
            $pm=[regex]::Match($properties[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            $um=[regex]::Match($unresolved[0], '(?:^|\s)detail=(\d+)(?:\s|$)')
            if($pm.Success -and $um.Success) {
              Write-Output ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_BUILT: pid={1} roots={2} source_declared_props={3} unresolved_props={4}; independent native 20-byte table headers, original networking retained, NOT engine-published" -f $rootRole.ToUpperInvariant(),$witnessPid,$cm.Groups[1].Value,$pm.Groups[1].Value,$um.Groups[1].Value)
            } else {
              Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} missing property count evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
            }
          } else {
            Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} incomplete metadata evidence" -f $rootRole.ToUpperInvariant(),$witnessPid)
          }
        } elseif ($refused.Count -gt 0) {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_REJECTED: pid={1} source snapshot or private table roots invalid; original networking unaffected" -f $rootRole.ToUpperInvariant(),$witnessPid)
        } else {
          Write-Warning ("ORIGINAL_{0}_OWN_NETWORK_ROOTS_UNPROVEN: pid={1} no successful independent table root construction" -f $rootRole.ToUpperInvariant(),$witnessPid)
        }
      }
    }
    if ($RecompileServerTickInterval) {
      $serverTickArmed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-armed') }).Count -gt 0
      $serverTickCalls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot9-recompiled-called') })
      if ($serverTickArmed -and $serverTickCalls.Count -gt 0) {
        $usedTickrateOverride = @($serverTickCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_TICK_INTERVAL_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot9 and engine CommandLine IAT verified; independently compiled GetTickInterval invoked by native Source engine; used_tickrate_override={1}; full independent game NOT PROVEN" -f $witnessPid,$usedTickrateOverride)
      } elseif ($serverTickArmed) {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_TICK_INTERVAL_UNPROVEN: pid={0} no independent tick interval install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileServerGetAllClasses) {
      $serverSlot10Armed = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-armed') }).Count -gt 0
      $serverSlot10Calls = @($logLines | Where-Object {
        $_.Contains('role=server phase=server-slot10-recompiled-called') })
      if ($serverSlot10Armed -and $serverSlot10Calls.Count -gt 0) {
        $nonNullAtFirstServerCall = @($serverSlot10Calls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_SERVER_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original server DLL SHA/vtable/slot10 verified; native method read the relocated original BSS server-class list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstServerCall)
      } elseif ($serverSlot10Armed) {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_SERVER_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllServerClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientGetAllClasses) {
      $recompiledClassGetterArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-armed') }).Count -gt 0
      $classGetterCalls = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot5-recompiled-called') })
      if ($recompiledClassGetterArmed -and $classGetterCalls.Count -gt 0) {
        $nonNullAtFirstCall = @($classGetterCalls | Where-Object {
          $_ -match '(?:^|\s)detail=1\s*$' }).Count -gt 0
        Write-Output ("ORIGINAL_CLIENT_GET_ALL_CLASSES_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA/vtable/slot5 verified; independent native function read relocated original BSS class-list pointer; first_return_nonnull={1}; full independent game NOT PROVEN" -f $witnessPid,$nonNullAtFirstCall)
      } elseif ($recompiledClassGetterArmed) {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_NOT_CALLED: pid={0} installed but no genuine engine virtual invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_GET_ALL_CLASSES_UNPROVEN: pid={0} no independent GetAllClasses install evidence for this PID" -f $witnessPid)
      }
    }
    if ($RecompileClientSlot29) {
      $recompiledArmed = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-armed') }).Count -gt 0
      $recompiledCalled = @($logLines | Where-Object {
        $_.Contains('role=client phase=client-slot29-recompiled-called') }).Count -gt 0
      if ($recompiledArmed -and $recompiledCalled) {
        Write-Output ("ORIGINAL_CLIENT_SLOT29_RECOMPILED_OBSERVED: pid={0} exact original client DLL SHA-vtable verified; independent native function returned 48 and was invoked by live engine; full independent game NOT PROVEN" -f $witnessPid)
      } elseif ($recompiledArmed) {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_NOT_CALLED: pid={0} installed but no engine slot29 invocation observed" -f $witnessPid)
      } else {
        Write-Warning ("ORIGINAL_CLIENT_SLOT29_UNPROVEN: pid={0} no independent slot29 install evidence for this PID" -f $witnessPid)
      }
    }
    if ($clientArmed -and $serverArmed -and $clientTrue -and $serverTrue) {
      Write-Output ("ORIGINAL_INIT_BOTH_OBSERVED: pid={0} both original 2006 PE32 game Init methods returned nonzero; engine map/player and reconstructed replacement boot NOT PROVEN" -f $witnessPid)
      $bothFound = $true
      if ($ObserveEngineModules -and -not $sawAll -and
          $witnessPid -ceq [string]$game.Id) {
        Write-Output ("OWNER_SAME_PID_PROXY_INIT_WITHOUT_MODULE_ENUMERATION: pid={0} both source-authenticated proxy Init witnesses executed; engine.dll path NOT independently enumerated" -f $witnessPid)
      }
    }
  }
  if (-not $bothFound) {
    Write-Warning "ORIGINAL_INIT_BOTH_UNPROVEN: no SAME-PID evidence that both SHA-pinned original game DLL Init calls returned true. Check all launcher/proxy logs. Neither game boot nor the reconstructed replacement is established."
  }
}
Write-Output "The logs stay on this PC. No original DLLs or pseudocode were uploaded."
