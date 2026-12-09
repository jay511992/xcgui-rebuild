[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release'
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
$OutputEncoding = [Console]::OutputEncoding
$root = $PSScriptRoot
$workspace = Split-Path -Parent $root
if (-not $env:PI_SCRATCH_DIR -or -not [IO.Path]::IsPathRooted($env:PI_SCRATCH_DIR)) {
    throw 'An absolute PI_SCRATCH_DIR is required; no system temporary fallback is allowed.'
}
$session = [IO.Path]::GetFullPath($env:PI_SCRATCH_DIR)
$scratch = Join-Path $session 'xcgui-rebuild-build'
$build = Join-Path $scratch ('cmake-' + $Configuration.ToLowerInvariant())
$toolTemp = Join-Path $session 'xcgui-tool-temp'
$dist = Join-Path $root 'dist\x64'
$snapshot = Join-Path $session ('xcgui-rebuild-' + $Configuration.ToLowerInvariant() + '-preservation-before.json')
$script:stepResults = New-Object 'System.Collections.Generic.List[object]'
$xmlSource = Join-Path $root 'tests\temp_xml_test.cpp'
$xmlBefore = (Get-FileHash -LiteralPath $xmlSource -Algorithm SHA256).Hash

# Isolated original-DLL comparison inputs. These are read-only; the dedicated
# DPI oracle hashes before loading and is a separate process from the rebuilt test.
$originalDll = Join-Path $workspace 'XCGUI.dll'
$originalDllSha256 = 'fd3e5d32244633d77342265b7e210486678219a06d3fc630049f6dab0e1f880d'

# All rebuilt-DLL test executables (they must import XCGUI_rebuilt.dll).
$rebuiltTests = @('xcgui_temp_test', 'xcgui_xml_test', 'xcgui_utility_test', 'xcgui_ease_test', 'xcgui_loader_path_test', 'xcgui_object_model_test', 'xcgui_font_test', 'xcgui_font_sources_test', 'xcgui_text_measure_test', 'xcgui_anima_lifecycle_test', 'xcgui_anima_state_test', 'xcgui_debug_test', 'xcgui_init_test', 'xcgui_factory_test', 'xcgui_window_test', 'xcgui_window_dpi_test', 'xcgui_draw_test', 'xcgui_draw_gdi_test', 'xcgui_draw_gdiplus_test', 'xcgui_draw_helpers_test', 'xcgui_core_messages_test', 'xcgui_window_timers_test', 'xcgui_window_state_test', 'xcgui_adapter_package_test', 'xcgui_window_ops_link_test', 'xcgui_image_package_test', 'xcgui_image_inputs_package_test')
$loadTests = @('xcgui_default_font_unload_test', 'xcgui_draw_gdiplus_unload_test', 'xcgui_ordinal_load_test', 'xcgui_adapter_data_test', 'xcgui_window_ops_test', 'xcgui_window_lifetime_test', 'xcgui_image_data_test', 'xcgui_image_unload_test', 'xcgui_image_registry_growth_test', 'xcgui_image_inputs_test')
$rebuiltTests += @('xcgui_image_copy_package_test', 'xcgui_adapter_image_package_test', 'xcgui_grouped_package_test', 'xcgui_listview_package_test')
$loadTests += @('xcgui_image_copy_test', 'xcgui_adapter_image_test', 'xcgui_adapter_image_unload_test', 'xcgui_grouped_data_test', 'xcgui_listview_binding_probe', 'xcgui_listview_completion_probe', 'xcgui_listview_unload_test')
$rebuiltTests += @('xcgui_listview_image_package_test')
$loadTests += @('xcgui_listview_image_test', 'xcgui_listview_image_binding_probe')
$rebuiltTests += @('xcgui_image_center_package_test')
$loadTests += @('xcgui_image_center_test')
$loadTests += @('xcgui_image_renderer_test')
$loadTests += @('xcgui_image_draw_modes_test')
$loadTests += @('xcgui_image_adaptive_inputs_test')
$loadTests += @('xcgui_image_extract_icon_test')
$loadTests += @('xcgui_image_size_split_public_probe')
$rebuiltTests += @('xcgui_image_size_split_test')
$loadTests += @('xcgui_image_rotation_public_probe')
$rebuiltTests += @('xcgui_image_rotation_test')
$loadTests += @('xcgui_image_transparent_color_public_probe')
$rebuiltTests += @('xcgui_image_transparent_color_test')
$loadTests += @('xcgui_image_file_inputs_public_probe')
$rebuiltTests += @('xcgui_image_file_inputs_linked_probe', 'xcgui_image_file_inputs_abi_test', 'xcgui_temp_file_inputs_test')
$loadTests += @('xcgui_image_frame_attach_public_probe')
$rebuiltTests += @('xcgui_image_frame_attach_linked_probe', 'xcgui_image_frame_attach_abi_test')
$loadTests += @('fpd', 'fpc', 'fpf', 'fpw')
$rebuiltTests += @('fpl', 'fpa')

New-Item -ItemType Directory -Force -Path $scratch, $toolTemp, $dist | Out-Null
$env:TMP = $toolTemp
$env:TEMP = $toolTemp
$env:TMPDIR = $toolTemp
$env:PYTHONDONTWRITEBYTECODE = '1'
$env:PYTHONPYCACHEPREFIX = Join-Path $session 'xcgui-python-cache'
$env:PYTHONIOENCODING = 'utf-8'

$cmake = (Get-Command cmake.exe -ErrorAction Stop).Source
$ctest = Join-Path (Split-Path -Parent $cmake) 'ctest.exe'
$python = (Get-Command python.exe -ErrorAction Stop).Source
$tools = Join-Path $root 'tools'
$recoveredVerifier = Join-Path $workspace 'xcgui_recovered\verify_recovery.py'
foreach ($required in @($ctest, $recoveredVerifier,
        (Join-Path $tools 'check_preservation.py'), (Join-Path $tools 'check_abi.py'),
        (Join-Path $tools 'check_binary.py'), (Join-Path $tools 'compare_oracle.py'),
        (Join-Path $tools 'compare_window_dpi_oracle.py'),
        (Join-Path $tools 'compare_draw_gdiplus_oracle.py'),
        (Join-Path $tools 'compare_draw_helpers_oracle.py'),
        (Join-Path $tools 'compare_core_messages_oracle.py'),
        (Join-Path $tools 'compare_window_timers_oracle.py'),
        (Join-Path $tools 'compare_window_state_oracle.py'),
        (Join-Path $tools 'compare_adapter_data_oracle.py'),
        (Join-Path $tools 'compare_window_ops_oracle.py'),
        (Join-Path $tools 'compare_image_data_oracle.py'),
        (Join-Path $tools 'compare_image_inputs_oracle.py'),
        (Join-Path $tools 'compare_image_copy_oracle.py'),
        (Join-Path $tools 'compare_image_copy_edge.py'),
        (Join-Path $tools 'compare_listview_images_oracle.py'),
        (Join-Path $tools 'compare_listview_image_binding.py'),
        (Join-Path $tools 'compare_image_center.py'),
        (Join-Path $tools 'compare_image_renderer.py'),
        (Join-Path $tools 'verify_image_center_package.py'),
        (Join-Path $tools 'compare_image_draw_modes.py'),
        (Join-Path $tools 'verify_image_draw_modes_package.py'),
        (Join-Path $tools 'compare_image_adaptive_inputs.py'),
        (Join-Path $tools 'verify_image_adaptive_inputs_package.py'),
        (Join-Path $tools 'compare_image_extract_icon.py'),
        (Join-Path $tools 'verify_image_extract_icon_package.py'),
        (Join-Path $tools 'compare_image_size_split.py'),
        (Join-Path $tools 'verify_image_size_split_package.py'),
        (Join-Path $tools 'compare_image_rotation.py'),
        (Join-Path $tools 'verify_image_rotation_package.py'),
        (Join-Path $tools 'compare_image_transparent_color.py'),
        (Join-Path $tools 'image_transparent_color_inventory.py'),
        (Join-Path $tools 'verify_image_transparent_color_package.py'),
        (Join-Path $tools 'compare_image_file_inputs.py'),
        (Join-Path $tools 'image_file_inputs_inventory.py'),
        (Join-Path $tools 'verify_image_file_inputs_package.py'),
        (Join-Path $tools 'compare_image_frame_attach.py'),
        (Join-Path $tools 'image_frame_attach_inventory.py'),
        (Join-Path $tools 'verify_image_frame_attach_package.py'),
        (Join-Path $tools 'check_private_font_fixture.py'),
        (Join-Path $tools 'check_private_font_paths.py'),
        (Join-Path $tools 'run_private_font_collection.py'),
        (Join-Path $tools 'run_private_font_contract.py'),
        (Join-Path $tools 'run_private_font_scenes.py'),
        (Join-Path $tools 'verify_private_font_package.py'),
        (Join-Path $tools 'verify_completion_package.py'),
        (Join-Path $tools 'generate_coverage.py'), (Join-Path $tools 'check_coverage.py'),
        (Join-Path $tools 'check_font_pixels.py'), (Join-Path $tools 'check_text_records.py'))) {
    if (-not (Test-Path -LiteralPath $required -PathType Leaf)) {
        throw "Required local verification tool is missing: $required"
    }
}

function Invoke-Checked {
    param([string]$Step, [string]$Executable, [string[]]$Arguments)
    Write-Host "`n=== $Step ==="
    & $Executable @Arguments
    $code = $LASTEXITCODE
    $script:stepResults.Add([pscustomobject]@{step=$Step; executable=$Executable; arguments=$Arguments; exitCode=$code})
    Write-Host "EXIT=$code ($Step)"
    if ($code -ne 0) {
        throw "$Step failed with exit code $code"
    }
}

function Copy-Verified {
    param([string]$Source, [string]$Destination)
    if (-not (Test-Path -LiteralPath $Source -PathType Leaf)) {
        throw "Missing delivery artifact: $Source"
    }
    Copy-Item -LiteralPath $Source -Destination $Destination -Force
    if ((Get-FileHash -LiteralPath $Source -Algorithm SHA256).Hash -ne
        (Get-FileHash -LiteralPath $Destination -Algorithm SHA256).Hash) {
        throw "Delivery copy differs from its build/source input: $Destination"
    }
}

Push-Location -LiteralPath $workspace
try {
    Invoke-Checked -Step 'Protected-input baseline (read only)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'check_preservation.py'), '--capture', $snapshot)
    Invoke-Checked -Step 'Existing recovery verifier BEFORE build' -Executable $python -Arguments @(
        '-B', $recoveredVerifier)
    Invoke-Checked -Step 'Official ABI, undocumented-ABI evidence and exact .def' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'check_abi.py'))
    Invoke-Checked -Step 'ImgFrame_Attach target-bound undocumented ABI gate' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'check_pending_abi.py'),
        '--contracts', (Join-Path $root 'docs/pending-abi-contracts.json'),
        '--names', (Join-Path $root 'docs/abi-batches/image-frame-attach.names.txt'))

    if (Test-Path -LiteralPath $build) {
        $resolvedBuild = [IO.Path]::GetFullPath($build)
        $sessionPrefix = $session.TrimEnd([IO.Path]::DirectorySeparatorChar) + [IO.Path]::DirectorySeparatorChar
        if (-not $resolvedBuild.StartsWith($sessionPrefix, [StringComparison]::OrdinalIgnoreCase)) {
            throw "Build cleanup target is outside the session: $resolvedBuild"
        }
        Remove-Item -LiteralPath $build -Recurse -Force
    }
    Write-Host "Clean x64 build directory: $build"
    Invoke-Checked -Step 'Private font Windows executable and case path budget' -Executable $python -Arguments @(
        '-Xutf8', '-B', (Join-Path $tools 'check_private_font_paths.py'), '--project-root', $root,
        '--session', $session, '--build', $build, '--package', $dist,
        '--receipt', (Join-Path $session 'font-paths.json'))
    Invoke-Checked -Step 'Clean MSVC x64 configure' -Executable $cmake -Arguments @(
        '-S', $root, '-B', $build, '-G', 'Visual Studio 17 2022', '-A', 'x64',
        ('-DXCGUI_ORIGINAL_DLL_PATH=' + $originalDll), ('-DXCGUI_FONT_PRIVATE_OUTPUT_ROOT=' + $session))
    Invoke-Checked -Step 'Compile DLL, matching import library and every test' -Executable $cmake -Arguments @(
        '--build', $build, '--config', $Configuration, '--parallel')

    $output = Join-Path $build $Configuration
    foreach ($name in @('XCGUI_rebuilt.dll', 'XCGUI_rebuilt.lib') + (($rebuiltTests + $loadTests) | ForEach-Object { $_ + '.exe' })) {
        Copy-Verified -Source (Join-Path $output $name) -Destination (Join-Path $dist $name)
    }
    # The plug-in fixture is a real LoadLibrary target for XC_LoadDll; both the delivery test and
    # the isolated oracle probe load it from their own directory.
    Copy-Verified -Source (Join-Path $output 'xcgui_load_dll_fixture.dll') -Destination (Join-Path $dist 'xcgui_load_dll_fixture.dll')
    foreach ($header in @('xcgui_rebuild.h', 'xcgui_temp.h', 'xcgui_undocumented.h')) {
        Copy-Verified -Source (Join-Path $root ('include\' + $header)) -Destination (Join-Path $dist $header)
    }
    $fixtureDist = Join-Path $dist 'fixtures'
    New-Item -ItemType Directory -Force -Path $fixtureDist | Out-Null
    foreach ($name in @('tree.xml', 'listbox.xml', 'list.xml', 'listview.xml')) {
        Copy-Verified -Source (Join-Path $root ('tests\fixtures\' + $name)) -Destination (Join-Path $fixtureDist $name)
    }
    foreach ($name in @('adapter_images_expected.json', 'grouped_data_expected.json', 'listview_binding_expected.json')) {
        Copy-Verified -Source (Join-Path $root ('tests\fixtures\' + $name)) -Destination (Join-Path $fixtureDist $name)
    }
    Copy-Verified -Source (Join-Path $root 'tests/image_copy_expected.json') -Destination (Join-Path $fixtureDist 'image_copy_expected.json')
    Copy-Verified -Source (Join-Path $root 'tests/listview_image_expected.json') -Destination (Join-Path $fixtureDist 'listview_image_expected.json')
    Copy-Verified -Source (Join-Path $root 'tests/listview_image_binding_expected.json') -Destination (Join-Path $fixtureDist 'listview_image_binding_expected.json')
    Copy-Verified -Source (Join-Path $root 'tests/image_center_expected.json') -Destination (Join-Path $fixtureDist 'image_center_expected.json')
    Copy-Verified -Source (Join-Path $root 'tests/image_renderer_expected.json') -Destination (Join-Path $fixtureDist 'image_renderer_expected.json')
    Copy-Verified -Source (Join-Path $root 'tests/image_draw_modes_expected.json') -Destination (Join-Path $fixtureDist 'image_draw_modes_expected.json')
    foreach ($name in @('image_adaptive_inputs_expected.json', 'image_adaptive_inputs_clip_expected.json')) {
        Copy-Verified -Source (Join-Path $root ('tests/' + $name)) -Destination (Join-Path $fixtureDist $name)
    }
    Copy-Verified -Source (Join-Path $output 'xcgui_image_inputs_resources.dll') -Destination (Join-Path $dist 'xcgui_image_inputs_resources.dll')
    $imageInputFixtures = Join-Path $fixtureDist 'image-inputs'
    New-Item -ItemType Directory -Force -Path $imageInputFixtures | Out-Null
    foreach ($fixture in Get-ChildItem -LiteralPath (Join-Path $root 'tests/image_inputs_fixtures') -File) {
        Copy-Verified -Source $fixture.FullName -Destination (Join-Path $imageInputFixtures $fixture.Name)
    }
    Copy-Verified -Source (Join-Path $root 'tests/image_extract_icon_expected.json') -Destination (Join-Path $fixtureDist 'image_extract_icon_expected.json')
    foreach ($name in @('extract_icon_groups_exe.exe', 'extract_icon_groups_dll.dll', 'extract_icon_empty_exe.exe', 'extract_icon_empty_dll.dll')) {
        Copy-Verified -Source (Join-Path $output $name) -Destination (Join-Path $dist $name)
    }
    $extractIconFixtures = Join-Path $fixtureDist 'image-extract-icon'
    New-Item -ItemType Directory -Force -Path $extractIconFixtures | Out-Null
    foreach ($fixture in Get-ChildItem -LiteralPath (Join-Path $root 'tests/image_extract_icon_fixtures') -File) {
        Copy-Verified -Source $fixture.FullName -Destination (Join-Path $extractIconFixtures $fixture.Name)
    }
    Copy-Verified -Source (Join-Path $root 'tests/fixtures/image_size_split_expected.json') -Destination (Join-Path $fixtureDist 'image_size_split_expected.json')
    $sizeSplitFixtures = Join-Path $fixtureDist 'image-size-split'
    New-Item -ItemType Directory -Force -Path $sizeSplitFixtures | Out-Null
    foreach ($fixture in Get-ChildItem -LiteralPath (Join-Path $root 'tests/image_size_split_fixtures') -File) {
        Copy-Verified -Source $fixture.FullName -Destination (Join-Path $sizeSplitFixtures $fixture.Name)
    }
    Copy-Verified -Source (Join-Path $root 'tests/fixtures/image_rotation_expected.json') -Destination (Join-Path $fixtureDist 'image_rotation_expected.json')
    $rotationFixtures = Join-Path $fixtureDist 'image-rotation'
    New-Item -ItemType Directory -Force -Path $rotationFixtures | Out-Null
    foreach ($fixture in Get-ChildItem -LiteralPath (Join-Path $root 'tests/image_rotation_fixtures') -File) {
        Copy-Verified -Source $fixture.FullName -Destination (Join-Path $rotationFixtures $fixture.Name)
    }
    Copy-Verified -Source (Join-Path $root 'tests/fixtures/image_transparent_color_expected.json') -Destination (Join-Path $fixtureDist 'image_transparent_color_expected.json')
    $transparentColorFixtures = Join-Path $fixtureDist 'image-transparent-color'
    New-Item -ItemType Directory -Force -Path $transparentColorFixtures | Out-Null
    foreach ($fixture in Get-ChildItem -LiteralPath (Join-Path $root 'tests/image_transparent_color_fixtures') -File) {
        Copy-Verified -Source $fixture.FullName -Destination (Join-Path $transparentColorFixtures $fixture.Name)
    }
    Copy-Verified -Source (Join-Path $root 'tests/image_file_inputs_expected.json') -Destination (Join-Path $fixtureDist 'image_file_inputs_expected.json')
    Copy-Verified -Source (Join-Path $root 'tests/image_frame_attach_expected.json') -Destination (Join-Path $fixtureDist 'image_frame_attach_expected.json')
    $fileInputFixtures = Join-Path $fixtureDist 'image-file-inputs'
    New-Item -ItemType Directory -Force -Path $fileInputFixtures | Out-Null
    foreach ($fixture in Get-ChildItem -LiteralPath (Join-Path $root 'tests/image_file_inputs_fixtures') -File) {
        Copy-Verified -Source $fixture.FullName -Destination (Join-Path $fileInputFixtures $fixture.Name)
    }
    Copy-Verified -Source (Join-Path $output 'xcgui_font_private_resources.dll') -Destination (Join-Path $dist 'xcgui_font_private_resources.dll')
    $fontFixtures = Join-Path $fixtureDist 'font-private'
    New-Item -ItemType Directory -Force -Path $fontFixtures | Out-Null
    foreach ($name in @('private-witness.ttf', 'bad-font.bin', 'truncated-font.ttf', 'fixture.json')) {
        Copy-Verified -Source (Join-Path $build ('font-private-fixtures/' + $name)) -Destination (Join-Path $fontFixtures $name)
    }
    Write-Host 'PASS delivery artifacts/headers/fixtures match their build/source inputs byte-for-byte'

    $testArguments = @()
    foreach ($name in $rebuiltTests) { $testArguments += @('--test', (Join-Path $dist ($name + '.exe'))) }
    foreach ($name in $loadTests) { $testArguments += @('--load-test', (Join-Path $dist ($name + '.exe'))) }
    Invoke-Checked -Step 'Offline PE architecture, exact export set, no forwarders, imports' -Executable $python -Arguments (@(
        '-B', (Join-Path $tools 'check_binary.py'), '--dll', (Join-Path $dist 'XCGUI_rebuilt.dll')) + $testArguments)

    Invoke-Checked -Step 'Original ordinal/name entrypoint equivalence (delivery)' -Executable (Join-Path $dist 'xcgui_ordinal_load_test.exe') -Arguments @()

    Invoke-Checked -Step 'Legacy 265-check template/node regression (delivery)' -Executable (Join-Path $dist 'xcgui_temp_test.exe') -Arguments @()
    Invoke-Checked -Step '2786-check XML-loading regression (delivery)' -Executable (Join-Path $dist 'xcgui_xml_test.exe') -Arguments @()
    Invoke-Checked -Step 'Default-owned native font survives real DLL unload cycles (delivery)' -Executable (Join-Path $dist 'xcgui_default_font_unload_test.exe') -Arguments @()
    Invoke-Checked -Step 'Real-clock animation lifecycle regression (delivery)' -Executable (Join-Path $dist 'xcgui_anima_lifecycle_test.exe') -Arguments @()
    Invoke-Checked -Step 'Debug output capture regression (delivery)' -Executable (Join-Path $dist 'xcgui_debug_test.exe') -Arguments @()
    Invoke-Checked -Step 'Core init state machine / window-class registry (delivery)' -Executable (Join-Path $dist 'xcgui_init_test.exe') -Arguments @()
    Invoke-Checked -Step 'D2D backend queries + plug-in DLL loader (delivery)' -Executable (Join-Path $dist 'xcgui_factory_test.exe') -Arguments @()
    Invoke-Checked -Step 'Window object core (delivery)' -Executable (Join-Path $dist 'xcgui_window_test.exe') -Arguments @()
    Invoke-Checked -Step 'Message bridge owner-thread/reentrancy/quit (delivery)' -Executable (Join-Path $dist 'xcgui_core_messages_test.exe') -Arguments @()
    Invoke-Checked -Step 'Isolated message original/rebuilt/package comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_core_messages_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_core_messages_original_probe.exe'),
        '--rebuilt', (Join-Path $output 'xcgui_core_messages_test.exe'),
        '--original-dll', $originalDll,
        '--evidence-dir', (Join-Path $session 'core-messages-comparison'),
        '--package-smoke', (Join-Path $dist 'xcgui_core_messages_test.exe'))
    Invoke-Checked -Step 'Native window timers (delivery)' -Executable (Join-Path $dist 'xcgui_window_timers_test.exe') -Arguments @()
    Invoke-Checked -Step 'Isolated timer original/rebuilt/package comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_window_timers_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_window_timers_original_probe.exe'),
        '--rebuilt', (Join-Path $output 'xcgui_window_timers_test.exe'),
        '--original-dll', $originalDll,
        '--evidence-dir', (Join-Path $session 'window-timers-comparison'),
        '--package-smoke', (Join-Path $dist 'xcgui_window_timers_test.exe'))
    Invoke-Checked -Step 'Native maximum/restore/topmost (delivery)' -Executable (Join-Path $dist 'xcgui_window_state_test.exe') -Arguments @()
    Invoke-Checked -Step 'Isolated window state original/rebuilt/package comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_window_state_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_window_state_original_probe.exe'),
        '--rebuilt', (Join-Path $output 'xcgui_window_state_test.exe'),
        '--original-dll', $originalDll,
        '--evidence-dir', (Join-Path $session 'window-state-comparison'),
        '--package-smoke', (Join-Path $dist 'xcgui_window_state_test.exe'))
    Invoke-Checked -Step 'Adapter data public header and LIB consumer (delivery)' -Executable (Join-Path $dist 'xcgui_adapter_package_test.exe') -Arguments @()
    Invoke-Checked -Step 'Adapter data original and actual package comparison/unload' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_adapter_data_oracle.py'),
        '--probe', (Join-Path $dist 'xcgui_adapter_data_test.exe'),
        '--original-dll', $originalDll,
        '--rebuilt-dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
        '--evidence-dir', (Join-Path $session 'adapter-data-comparison'))
    Invoke-Checked -Step 'Native window operations public header and LIB consumer (delivery)' -Executable (Join-Path $dist 'xcgui_window_ops_link_test.exe') -Arguments @()
    Invoke-Checked -Step 'External native-window cleanup and live failure/reentry regression (delivery)' -Executable (Join-Path $dist 'xcgui_window_lifetime_test.exe') -Arguments @(
        '--dll', (Join-Path $dist 'XCGUI_rebuilt.dll'))
    Invoke-Checked -Step 'Native window operations original/rebuilt/package comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_window_ops_oracle.py'),
        '--probe', (Join-Path $output 'xcgui_window_ops_test.exe'),
        '--original-dll', $originalDll,
        '--rebuilt-dll', (Join-Path $output 'XCGUI_rebuilt.dll'),
        '--package-dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
        '--package-probe', (Join-Path $dist 'xcgui_window_ops_test.exe'),
        '--evidence-dir', (Join-Path $session 'window-ops-comparison'))
    Invoke-Checked -Step 'Registry allocation failure and high-slot traversal' -Executable (Join-Path $output 'xcgui_registry_growth_test.exe') -Arguments @()
    Invoke-Checked -Step 'Image failed publication preserves caller source' -Executable (Join-Path $output 'xcgui_image_publication_failure_test.exe') -Arguments @()
    foreach ($backend in @('gdi', 'd2d')) {
        Invoke-Checked -Step ("Image data public header and LIB consumer (delivery): " + $backend) -Executable (Join-Path $dist 'xcgui_image_package_test.exe') -Arguments @($backend)
        Invoke-Checked -Step ("Image native ownership through real DLL unload (delivery): " + $backend) -Executable (Join-Path $dist 'xcgui_image_unload_test.exe') -Arguments @(
            (Join-Path $dist 'XCGUI_rebuilt.dll'), $backend)
    }
    foreach ($backend in @('gdi', 'd2d')) {
        Invoke-Checked -Step ("Image registry capacity and unload (delivery): " + $backend) -Executable (Join-Path $dist 'xcgui_image_registry_growth_test.exe') -Arguments @(
            '--rebuilt', (Join-Path $dist 'XCGUI_rebuilt.dll'), $backend)
        Invoke-Checked -Step ("Pinned original image registry capacity: " + $backend) -Executable (Join-Path $output 'xcgui_image_registry_growth_test.exe') -Arguments @(
            '--original', $originalDll, $backend)
    }
    Invoke-Checked -Step 'Image dual-backend original and actual package comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_image_data_oracle.py'),
        '--probe', (Join-Path $dist 'xcgui_image_data_test.exe'),
        '--original-dll', $originalDll,
        '--rebuilt-dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
        '--evidence-dir', (Join-Path $session 'image-data-comparison'))
    Invoke-Checked -Step 'Image input publication failures preserve ownership' -Executable (Join-Path $output 'xcgui_image_inputs_publication_test.exe') -Arguments @()
    Invoke-Checked -Step 'Adaptive input allocation and decode failures preserve native ownership' -Executable (Join-Path $output 'xcgui_image_adaptive_inputs_allocation_test.exe') -Arguments @()
    foreach ($backend in @('gdi', 'wic')) {
        foreach ($suite in @('window', 'resource-unload', 'clip', 'clip-resource-unload')) {
            $expected = 'image_adaptive_inputs_expected.json'
            if ($suite.StartsWith('clip')) { $expected = 'image_adaptive_inputs_clip_expected.json' }
            Invoke-Checked -Step ("Adaptive inputs exact RGB and ownership (delivery): " + $backend + ':' + $suite) -Executable $python -Arguments @(
                '-B', (Join-Path $tools 'compare_image_adaptive_inputs.py'),
                '--probe', (Join-Path $dist 'xcgui_image_adaptive_inputs_test.exe'), '--dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
                '--backend', $backend, '--suite', $suite, '--expected', (Join-Path $fixtureDist $expected),
                '--fixtures', $imageInputFixtures, '--resource-dll', (Join-Path $dist 'xcgui_image_inputs_resources.dll'),
                '--evidence-dir', (Join-Path $session ('image-adaptive-inputs-' + $backend + '-' + $suite)))
        }
    }
    Invoke-Checked -Step 'Fresh public header and LIB adaptive-input package consumers' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'verify_image_adaptive_inputs_package.py'), '--package', $dist,
        '--build-dir', (Join-Path $session 'adaptive-public-build'),
        '--evidence-dir', (Join-Path $session 'image-adaptive-inputs-public-evidence'), '--cmake', $cmake)
    Invoke-Checked -Step 'ExtractIcon allocation, native and publication failures reclaim temporary icons' -Executable (Join-Path $output 'xcgui_image_extract_icon_failure_test.exe') -Arguments @(
        (Join-Path $extractIconFixtures 'group-first.ico'))
    foreach ($backend in @('gdi', 'wic')) {
        foreach ($suite in @('contract', 'window', 'clip')) {
            Invoke-Checked -Step ("ExtractIcon exact RGB and ownership (delivery): " + $backend + ':' + $suite) -Executable $python -Arguments @(
                '-B', (Join-Path $tools 'compare_image_extract_icon.py'),
                '--probe', (Join-Path $dist 'xcgui_image_extract_icon_test.exe'), '--dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
                '--backend', $backend, '--suite', $suite, '--expected', (Join-Path $fixtureDist 'image_extract_icon_expected.json'),
                '--fixtures', $extractIconFixtures, '--modules', $dist,
                '--evidence-dir', (Join-Path $session ('image-extract-icon-' + $backend + '-' + $suite)))
        }
    }
    Invoke-Checked -Step 'Fresh public header and LIB ExtractIcon package consumers' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'verify_image_extract_icon_package.py'), '--package', $dist,
        '--build-dir', (Join-Path $session 'extract-public-build'),
        '--evidence-dir', (Join-Path $session 'image-extract-icon-public-evidence'), '--cmake', $cmake)
    foreach ($backend in @('gdi', 'wic')) {
        Invoke-Checked -Step ("ScaleSize/SplitEqual linked state and no-source contract (delivery): " + $backend) -Executable $python -Arguments @(
            '-B', (Join-Path $tools 'compare_image_size_split.py'),
            '--probe', (Join-Path $dist 'xcgui_image_size_split_test.exe'), '--dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
            '--backend', $backend, '--group', 'state', '--role', 'linked',
            '--expected', (Join-Path $fixtureDist 'image_size_split_expected.json'), '--fixtures', $sizeSplitFixtures,
            '--evidence-dir', (Join-Path $session ('size-split-linked-' + $backend)))
    }
    Invoke-Checked -Step 'Fresh public header and LIB ScaleSize/SplitEqual full package consumers' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'verify_image_size_split_package.py'), '--package', $dist,
        '--build-dir', (Join-Path $session 'size-public-build'),
        '--evidence-dir', (Join-Path $session 'image-size-split-public-evidence'), '--cmake', $cmake)
    foreach ($backend in @('gdi', 'wic')) {
        Invoke-Checked -Step ("Rotation linked float/state contract (delivery): " + $backend) -Executable $python -Arguments @(
            '-B', (Join-Path $tools 'compare_image_rotation.py'),
            '--probe', (Join-Path $dist 'xcgui_image_rotation_test.exe'), '--dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
            '--backend', $backend, '--suite', 'state', '--role', 'linked',
            '--expected', (Join-Path $fixtureDist 'image_rotation_expected.json'), '--fixtures', $rotationFixtures,
            '--evidence-dir', (Join-Path $session ('rotation-linked-' + $backend)))
    }
    Invoke-Checked -Step 'Fresh public header and LIB rotation full package consumers' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'verify_image_rotation_package.py'), '--package', $dist,
        '--build-dir', (Join-Path $session 'rotate-public-build'),
        '--evidence-dir', (Join-Path $session 'image-rotation-public-evidence'), '--cmake', $cmake)
    Invoke-Checked -Step 'Fresh public header and LIB transparent-color full package consumers' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'verify_image_transparent_color_package.py'), '--package', $dist,
        '--build-dir', (Join-Path $session 'trancolor-build'),
        '--evidence-dir', (Join-Path $session 'image-transparent-color-public-evidence'), '--cmake', $cmake)
    Invoke-Checked -Step 'File inputs pre-Init template regression (delivery)' -Executable (Join-Path $dist 'xcgui_temp_file_inputs_test.exe') -Arguments @(
        (Join-Path $session 'file-template-regression'))
    Invoke-Checked -Step 'Fresh public header and LIB file-input complete package consumers' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'verify_image_file_inputs_package.py'), '--package', $dist,
        '--build-dir', (Join-Path $session 'file-public-build'),
        '--evidence-dir', (Join-Path $session 'image-file-inputs-public-evidence'), '--cmake', $cmake)
    Invoke-Checked -Step 'Fresh public header and LIB ImgFrame_Attach complete package consumers' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'verify_image_frame_attach_package.py'), '--package', $dist,
        '--build-dir', (Join-Path $session 'attach-public-build'),
        '--evidence-dir', (Join-Path $session 'image-frame-attach-public-evidence'), '--cmake', $cmake)
    Invoke-Checked -Step 'Uninstalled private-font witness SFNT validation' -Executable $python -Arguments @(
        '-Xutf8', '-B', (Join-Path $tools 'check_private_font_fixture.py'), '--fixtures', $fontFixtures,
        '--receipt', (Join-Path $session 'font/fixture.json'))
    Invoke-Checked -Step 'System-only private collection cleanup matrix before XCGUI private probes' -Executable $python -Arguments @(
        '-Xutf8', '-B', (Join-Path $tools 'run_private_font_collection.py'), '--probe', (Join-Path $dist 'fpc.exe'),
        '--font', (Join-Path $fontFixtures 'private-witness.ttf'), '--evidence-dir', (Join-Path $session 'font/0'))
    foreach ($suite in @('contract', 'scenes')) {
        $fontSuiteIndex = $(if ($suite -eq 'contract') { '1' } else { '2' })
        Invoke-Checked -Step ('Private font original and actual package ' + $suite) -Executable $python -Arguments @(
            '-Xutf8', '-B', (Join-Path $tools ('run_private_font_' + $suite + '.py')),
            '--original-probe', (Join-Path $output 'fpo.exe'), '--candidate-probe', (Join-Path $dist 'fpd.exe'),
            '--candidate-dll', (Join-Path $dist 'XCGUI_rebuilt.dll'), '--fixtures', $fontFixtures,
            '--resource-module', (Join-Path $dist 'xcgui_font_private_resources.dll'),
            '--evidence-dir', (Join-Path $session ('font/' + $fontSuiteIndex)))
    }
    Invoke-Checked -Step 'Fresh private-font public header and LIB consumers compile' -Executable $python -Arguments @(
        '-Xutf8', '-B', (Join-Path $tools 'verify_private_font_package.py'), '--package', $dist,
        '--build-dir', (Join-Path $session 'fb'), '--evidence-dir', (Join-Path $session 'font/3'),
        '--cmake', $cmake, '--output-root', $session, '--compile-only')
    Invoke-Checked -Step 'Fresh private-font dynamic and linked complete package consumers' -Executable $python -Arguments @(
        '-Xutf8', '-B', (Join-Path $tools 'verify_private_font_package.py'), '--package', $dist,
        '--build-dir', (Join-Path $session 'fb'), '--evidence-dir', (Join-Path $session 'font/4'),
        '--cmake', $cmake, '--output-root', $session, '--run-only',
        '--expected', (Join-Path $session 'font/2/scene-receipt.json'),
        '--contract-expected', (Join-Path $session 'font/1/contract-receipt.json'))
    foreach ($backend in @('gdi', 'dwrite')) {
        $fontBackendDir = $(if ($backend -eq 'gdi') { 'g' } else { 'd' })
        Invoke-Checked -Step ('Private font publication/allocation rollback, pixels and file release: ' + $backend) -Executable $python -Arguments @(
            '-Xutf8', '-B', (Join-Path $tools 'run_private_font_failure.py'), '--probe', (Join-Path $dist 'fpf.exe'),
            '--fixtures', $fontFixtures, '--evidence-dir', (Join-Path $session ('font/5/' + $fontBackendDir)), '--backend', $backend)
    }
    Invoke-Checked -Step 'Private DirectWrite loader/native failure recovery' -Executable (Join-Path $dist 'fpw.exe') -Arguments @(
        (Join-Path $fontFixtures 'private-witness.ttf'))
    foreach ($backend in @('gdi', 'd2d')) {
        Invoke-Checked -Step ("Image inputs public header and LIB consumer (delivery): " + $backend) -Executable (Join-Path $dist 'xcgui_image_inputs_package_test.exe') -Arguments @(
            $backend, $imageInputFixtures, (Join-Path $dist 'xcgui_image_inputs_resources.dll'))
        foreach ($mode in @('unload', 'retained-unload')) {
            Invoke-Checked -Step ("Image inputs actual DLL lifetime (delivery): " + $backend + ':' + $mode) -Executable (Join-Path $dist 'xcgui_image_inputs_test.exe') -Arguments @(
                '--rebuilt', (Join-Path $dist 'XCGUI_rebuilt.dll'), $backend, $imageInputFixtures,
                (Join-Path $dist 'xcgui_image_inputs_resources.dll'), $mode)
        }
    }
    Invoke-Checked -Step 'Image inputs original and actual package comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_image_inputs_oracle.py'),
        '--probe', (Join-Path $dist 'xcgui_image_inputs_test.exe'),
        '--original-dll', $originalDll, '--rebuilt-dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
        '--fixtures', $imageInputFixtures, '--resource-dll', (Join-Path $dist 'xcgui_image_inputs_resources.dll'),
        '--evidence-dir', (Join-Path $session 'image-inputs-comparison'))
    Invoke-Checked -Step 'Image copy publication rollback' -Executable (Join-Path $output 'xcgui_image_copy_publication_test.exe') -Arguments @(
        (Join-Path $imageInputFixtures 'pixels.png'))
    Invoke-Checked -Step 'Image-cell allocation rollback' -Executable (Join-Path $output 'xcgui_adapter_image_failure_test.exe') -Arguments @()
    foreach ($backend in @('gdi', 'd2d')) {
        Invoke-Checked -Step ("Image copy public header and LIB consumer: " + $backend) -Executable (Join-Path $dist 'xcgui_image_copy_package_test.exe') -Arguments @(
            (Join-Path $dist 'XCGUI_rebuilt.dll'), $backend, (Join-Path $imageInputFixtures 'pixels.png'), 'contract', 'rebuilt')
        foreach ($mode in @('unload', 'retained-unload')) {
            Invoke-Checked -Step ("Image copy actual DLL lifetime: " + $backend + ':' + $mode) -Executable (Join-Path $dist 'xcgui_image_copy_test.exe') -Arguments @(
                (Join-Path $dist 'XCGUI_rebuilt.dll'), $backend, (Join-Path $imageInputFixtures 'pixels.png'), $mode, 'rebuilt')
        }
    }
    Invoke-Checked -Step 'Image crop/copy original and delivery comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_image_copy_oracle.py'),
        '--probe', (Join-Path $dist 'xcgui_image_copy_test.exe'), '--original-dll', $originalDll,
        '--rebuilt-dll', (Join-Path $dist 'XCGUI_rebuilt.dll'), '--fixture', (Join-Path $imageInputFixtures 'pixels.png'),
        '--expected', (Join-Path $fixtureDist 'image_copy_expected.json'), '--evidence-dir', (Join-Path $session 'image-copy-comparison'))
    Invoke-Checked -Step 'Invalid GDI+ Bitmap original and delivery boundary comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_image_copy_edge.py'),
        '--probe', (Join-Path $dist 'xcgui_image_copy_test.exe'), '--original-dll', $originalDll,
        '--rebuilt-dll', (Join-Path $dist 'XCGUI_rebuilt.dll'), '--fixture', (Join-Path $imageInputFixtures 'pixels.png'),
        '--evidence-dir', (Join-Path $session 'image-copy-edge-comparison'))
    Invoke-Checked -Step 'ListView image/text original and actual delivery comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_listview_images_oracle.py'),
        '--probe', (Join-Path $dist 'xcgui_listview_image_test.exe'),
        '--original-dll', $originalDll, '--rebuilt-dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
        '--expected', (Join-Path $fixtureDist 'listview_image_expected.json'),
        '--linked-probe', (Join-Path $dist 'xcgui_listview_image_package_test.exe'),
        '--evidence-dir', (Join-Path $session 'listview-images-comparison'))
    Invoke-Checked -Step 'ListView image allocation rollback in real bound/unbound controls' -Executable (Join-Path $output 'xcgui_listview_image_allocation_test.exe') -Arguments @()
    foreach ($backend in @('gdi', 'wic')) {
        Invoke-Checked -Step ("Image center pinned original contract: " + $backend) -Executable $python -Arguments @(
            '-B', (Join-Path $tools 'compare_image_center.py'),
            '--probe', (Join-Path $dist 'xcgui_image_center_test.exe'), '--dll', $originalDll,
            '--backend', $backend, '--role', 'original',
            '--expected', (Join-Path $fixtureDist 'image_center_expected.json'),
            '--evidence-dir', (Join-Path $session ('image-center-original-' + $backend)))
        Invoke-Checked -Step ("Image renderer alpha and outer clip from actual package: " + $backend) -Executable $python -Arguments @(
            '-B', (Join-Path $tools 'compare_image_renderer.py'),
            '--probe', (Join-Path $dist 'xcgui_image_renderer_test.exe'), '--dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
            '--backend', $backend, '--role', 'rebuilt',
            '--expected', (Join-Path $fixtureDist 'image_renderer_expected.json'),
            '--evidence-dir', (Join-Path $session ('image-renderer-delivery-' + $backend)))
    }
    Invoke-Checked -Step 'Image center and renderer fresh public headers and LIB consumers' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'verify_image_center_package.py'), '--package', $dist,
        '--cmake', $cmake, '--build-dir', (Join-Path $session 'image-center-public-build'),
        '--evidence-dir', (Join-Path $session 'image-center-public-smoke'))
    foreach ($backend in @('gdi', 'wic')) {
        foreach ($suite in @('legacy', 'supplement', 'geometry', 'origin', 'origin-controls')) {
            Invoke-Checked -Step ("Six image modes exact original RGB: " + $backend + ' ' + $suite) -Executable $python -Arguments @(
                '-B', (Join-Path $tools 'compare_image_draw_modes.py'),
                '--probe', (Join-Path $dist 'xcgui_image_draw_modes_test.exe'), '--dll', (Join-Path $dist 'XCGUI_rebuilt.dll'),
                '--backend', $backend, '--suite', $suite,
                '--expected', (Join-Path $fixtureDist 'image_draw_modes_expected.json'),
                '--evidence-dir', (Join-Path $session ('image-draw-modes-' + $backend + '-' + $suite)))
        }
    }
    Invoke-Checked -Step 'Six image modes fresh public headers and LIB consumers' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'verify_image_draw_modes_package.py'), '--package', $dist,
        '--cmake', $cmake, '--build-dir', (Join-Path $session 'image-draw-modes-public-build'),
        '--evidence-dir', (Join-Path $session 'image-draw-modes-public-smoke'))
    Invoke-Checked -Step 'Image cells and live grouped binding from actual package' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'verify_completion_package.py'), '--package', $dist, '--evidence', (Join-Path $session 'completion-package'))
    Invoke-Checked -Step 'Four DPI APIs and window geometry integration (delivery)' -Executable (Join-Path $dist 'xcgui_window_dpi_test.exe') -Arguments @()
    Invoke-Checked -Step 'Isolated DPI original/rebuilt/package comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_window_dpi_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_window_dpi_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_window_dpi_test.exe'),
        '--original-dll', $originalDll,
        '--evidence-dir', (Join-Path $session 'window-dpi-comparison'),
        '--package-smoke', (Join-Path $dist 'xcgui_window_dpi_test.exe'))
    Invoke-Checked -Step 'Draw canvas core (delivery)' -Executable (Join-Path $dist 'xcgui_draw_test.exe') -Arguments @()
    Invoke-Checked -Step 'GDI full-buffer pixels/state/ownership/lifecycle (delivery)' -Executable (Join-Path $dist 'xcgui_draw_gdi_test.exe') -Arguments @()

    # Isolated comparison gate: the original image must be byte-identical to the
    # approved baseline before any probe process is allowed to load it.
    $originalHash = (Get-FileHash -LiteralPath $originalDll -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($originalHash -ne $originalDllSha256) {
        throw "original XCGUI.dll SHA-256 differs from the approved baseline: $originalHash"
    }
    Write-Host "PASS original XCGUI.dll SHA-256 verified before isolated comparison: $originalHash"

    Invoke-Checked -Step 'Coordinate helpers original/rebuilt full caller-buffer comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_draw_helpers_oracle.py'),
        '--original', (Join-Path $output 'xcgui_draw_helpers_original_probe.exe'),
        '--rebuilt', (Join-Path $output 'xcgui_draw_helpers_test.exe'),
        '--original-dll', $originalDll, '--case', 'coords',
        '--evidence-dir', (Join-Path $session 'draw-helpers-comparison'))
    Invoke-Checked -Step 'Coordinate helper guards/state/caller ownership (delivery)' -Executable (Join-Path $dist 'xcgui_draw_helpers_test.exe') -Arguments @(
        '--case', 'coords', '--evidence-dir', (Join-Path $session 'draw-helpers-package'))

    Invoke-Checked -Step 'Color fills original/rebuilt full-buffer and persistent-brush comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_draw_helpers_oracle.py'),
        '--original', (Join-Path $output 'xcgui_draw_helpers_original_probe.exe'),
        '--rebuilt', (Join-Path $output 'xcgui_draw_helpers_test.exe'),
        '--original-dll', $originalDll, '--case', 'fill-color',
        '--evidence-dir', (Join-Path $session 'draw-fill-color-comparison'))
    Invoke-Checked -Step 'Color-fill pixels/brush/ownership (delivery)' -Executable (Join-Path $dist 'xcgui_draw_helpers_test.exe') -Arguments @(
        '--case', 'fill-color', '--evidence-dir', (Join-Path $session 'draw-fill-color-package'))

    Invoke-Checked -Step 'GDI+ full-buffer original/rebuilt/native/package comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_draw_gdiplus_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_draw_gdiplus_original_probe.exe'),
        '--rebuilt', (Join-Path $output 'xcgui_draw_gdiplus_test.exe'),
        '--native', (Join-Path $output 'xcgui_draw_gdiplus_native_probe.exe'),
        '--original-dll', $originalDll,
        '--evidence-dir', (Join-Path $session 'draw-gdiplus-comparison'),
        '--package-smoke', (Join-Path $dist 'xcgui_draw_gdiplus_test.exe'))
    Invoke-Checked -Step 'GDI+ canvas lifecycle through real DLL load/unload (delivery)' -Executable (Join-Path $dist 'xcgui_draw_gdiplus_unload_test.exe') -Arguments @()

    Invoke-Checked -Step 'Utility exports vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_utility_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_utility_test.exe'),
        '--label', 'XC_* utility 26 exports')
    Invoke-Checked -Step 'Easing exports vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_ease_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_ease_test.exe'),
        '--label', 'XEase_* 12 exports')
    Invoke-Checked -Step 'All registered CTest tests' -Executable $ctest -Arguments @(
        '--test-dir', $build, '-C', $Configuration, '--output-on-failure')

    Invoke-Checked -Step 'Loader/path exports vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_loader_path_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_loader_path_test.exe'),
        '--label', 'XC_Load*/XC_MakeFullPath 4 exports')
    Invoke-Checked -Step 'Handle table / type queries / animation vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_object_model_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_object_model_test.exe'),
        '--label', 'object model + XAnima_* 33 exports')
    Invoke-Checked -Step 'Animation lifecycle/group/item vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_anima_state_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_anima_state_test.exe'),
        '--label', 'XAnima_* lifecycle/group/item 16 exports')
    Invoke-Checked -Step 'Font exports vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_font_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_font_test.exe'),
        '--label', 'XFont_* 13 exports')
    Invoke-Checked -Step 'Debug output vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_debug_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_debug_test.exe'),
        '--label', 'XDebug_* 4 exports')
    # XInitXCGUI/XExitXCGUI cannot run their init path inside this headless host on
    # the original image (the first call blocks past 120 s), so the isolated probe
    # only compares XC_IsInit state and the XC_RegisterWindowClassName registry.
    Invoke-Checked -Step 'Init state/class registry vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_init_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_init_test.exe'),
        '--label', 'XInitXCGUI core 4 exports (full state machine)')
    Invoke-Checked -Step 'D2D backend queries + XC_LoadDll vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_factory_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_factory_test.exe'),
        '--label', 'D2D backend queries + XC_LoadDll 5 exports')
    Invoke-Checked -Step 'Window object core vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_window_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_window_test.exe'),
        '--label', 'XWnd_* window core 18 exports')
    Invoke-Checked -Step 'Draw canvas core vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_draw_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_draw_test.exe'),
        '--label', 'XDraw_* canvas core 8 exports')
    Invoke-Checked -Step 'GDI pixels/state/ownership vs isolated original DLL (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_draw_gdi_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_draw_gdi_test.exe'),
        '--label', 'XDraw_GDI_* 20 exports real BGRA/state/lifecycle')
    Invoke-Checked -Step 'Native Font/query/clone ownership vs isolated original' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_font_sources_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_font_sources_test.exe'),
        '--label', 'XFont_GetFont/CreateFromFont normal families')
    Invoke-Checked -Step 'Byte-exact native font canvas comparison' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'check_font_pixels.py'))
    Invoke-Checked -Step 'Text sizes/default reference vs isolated original (delivery)' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'compare_oracle.py'),
        '--oracle', (Join-Path $output 'xcgui_text_measure_original_probe.exe'),
        '--rebuilt', (Join-Path $dist 'xcgui_text_measure_test.exe'),
        '--label', 'Text/default font 6 exports')
    Invoke-Checked -Step 'Byte-exact text size records' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'check_text_records.py'))
    Invoke-Checked -Step 'Existing recovery verifier AFTER execution' -Executable $python -Arguments @(
        '-B', $recoveredVerifier)
    Invoke-Checked -Step 'Protected originals/recovery/legacy source unchanged' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'check_preservation.py'), '--check', $snapshot)
    if ((Get-FileHash -LiteralPath $xmlSource -Algorithm SHA256).Hash -ne $xmlBefore) {
        throw 'The protected 2786-check XML regression source changed.'
    }
    Write-Host 'PASS protected 2786-check XML source unchanged'

    # Never label APIs implemented merely because source or export names exist.
    # Generate the verified-delivery ledger only after all actual checks above pass.
    Invoke-Checked -Step 'Generate verified 2006-export coverage ledger' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'generate_coverage.py'))
    Invoke-Checked -Step 'Independently check coverage counts, identity and taxonomy' -Executable $python -Arguments @(
        '-B', (Join-Path $tools 'check_coverage.py'))

    Write-Host "`nPASS clean $Configuration MSVC x64 build and verified-subset checks; NOT final 2006-export acceptance"
    Write-Host "Artifacts: $dist"
    Write-Host "Intermediates: $build"
    Write-Host "Protection snapshot: $snapshot"
}
finally {
    $script:stepResults | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath (Join-Path $session 'xcgui-acceptance-steps.json') -Encoding UTF8
    Pop-Location
}


