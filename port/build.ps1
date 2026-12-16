<#
.SYNOPSIS
    Build and check the native port components on Windows.

.DESCRIPTION
    There is no `make` in this environment, so this script mirrors the POSIX
    Makefile targets:

        .\build.ps1 test    build and run the native checks (container + camera
                            orientation/visibility + BSP traversal + level emit
                            S-2 + the portable geometry conversion of Module 3
                            + the test shapes of Module 5A + audio + the
                            real-device backend, which self-skips when no
                            sound device exists + the D3D11 device R-1
                            + the D3D11 vertex/index buffers of Module 3
                            + the offscreen D3D11 draw pipeline of Module 5A)
        .\build.ps1 demo    build sagdump/sagplay and run their synthetic demos
        .\build.ps1 audio   build sagplay and decode the synthetic tone
        .\build.ps1 loop    build gexloop.exe (I-4: window, keyboard, clock)
        .\build.ps1 probe   build and run d3d11probe.exe (R-1 device report)
        .\build.ps1 clean   remove build\ (only what this build produced)

    The compiler is looked up in PATH: clang first, then gcc. Override with
    -Compiler. Nothing here touches the retail executable or its assets.

    The device backends need dsound.h/-ldsound and d3d11.h/-ld3d11, which ship
    with the Windows toolchain (MinGW-w64/llvm-mingw). No third-party
    dependency is downloaded or vendored.
#>

[CmdletBinding()]
param(
    [ValidateSet('test', 'demo', 'audio', 'loop', 'probe', 'clean', 'all')]
    [string]$Target = 'all',
    [string]$Compiler
)

$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot

if (-not $Compiler) {
    foreach ($candidate in @('clang', 'gcc')) {
        $found = Get-Command $candidate -ErrorAction SilentlyContinue
        if ($found) { $Compiler = $candidate; break }
    }
}
if (-not $Compiler) {
    throw 'No C compiler found in PATH (tried clang, gcc). Pass -Compiler <path>.'
}

$buildDir = Join-Path $PSScriptRoot 'build'
$cflags = @('-std=c11', '-O2', '-Wall', '-Wextra', '-Wpedantic', '-Iinclude')
$sagSrc = Join-Path $PSScriptRoot 'src/asset/sag.c'
$audioSrc = @(
    (Join-Path $PSScriptRoot 'src/audio/adpcm.c'),
    (Join-Path $PSScriptRoot 'src/audio/stream.c'),
    (Join-Path $PSScriptRoot 'src/audio/sched.c')
)
$deviceSrc = @((Join-Path $PSScriptRoot 'src/audio/backend_dsound.c'))
$coreSrc = @(
    (Join-Path $PSScriptRoot 'src/core/loop_core.c'),
    (Join-Path $PSScriptRoot 'src/core/frame.c')
)
$cameraSrc = @((Join-Path $PSScriptRoot 'src/camera/camera.c'))
$cameraPathSrc = @((Join-Path $PSScriptRoot 'src/camera/camera_path.c'))
$bspSrc = @((Join-Path $PSScriptRoot 'src/bsp/bsp.c'))
$dfxBspSrc = @((Join-Path $PSScriptRoot 'src/asset/dfx.c'))
$actorSrc = @((Join-Path $PSScriptRoot 'src/asset/actor.c'))
$flameSrc = @((Join-Path $PSScriptRoot 'src/asset/flame.c'))
$vfxSrc = @((Join-Path $PSScriptRoot 'src/asset/vfx.c'), (Join-Path $PSScriptRoot 'src/asset/vfx_decode.c'), (Join-Path $PSScriptRoot 'src/asset/vfx_texture.c'))
$emitSrc = @((Join-Path $PSScriptRoot 'src/emit/emit.c'))
$geometrySrc = @((Join-Path $PSScriptRoot 'src/geometry/geometry.c'))
$shapesSrc = @((Join-Path $PSScriptRoot 'src/geometry/geometry_shapes.c'))
$sceneSrc = @((Join-Path $PSScriptRoot 'src/scene/scene_level.c'), (Join-Path $PSScriptRoot 'src/scene/sky.c'), (Join-Path $PSScriptRoot 'src/scene/menu.c'), (Join-Path $PSScriptRoot 'src/scene/comp2d.c'), (Join-Path $PSScriptRoot 'src/scene/actor_light.c'), (Join-Path $PSScriptRoot 'src/scene/actor_scene.c'), (Join-Path $PSScriptRoot 'src/asset/actor.c'), (Join-Path $PSScriptRoot 'src/asset/flame.c'))
$menuSrc = @((Join-Path $PSScriptRoot 'src/scene/menu.c'))
$comp2dSrc = @((Join-Path $PSScriptRoot 'src/scene/comp2d.c'))
$inputSrc = @((Join-Path $PSScriptRoot 'src/input/key_state.c'))
$renderSrc = @((Join-Path $PSScriptRoot 'src/render/null_renderer.c'))
$d3d11Src = @((Join-Path $PSScriptRoot 'src/render/d3d11_device.c'))
$d3d11SwapSrc = @((Join-Path $PSScriptRoot 'src/render/d3d11_swapchain.c'))
$d3d11RenderSrc = @((Join-Path $PSScriptRoot 'src/render/d3d11_renderer.c'))
$d3d11MeshSrc = @((Join-Path $PSScriptRoot 'src/render/d3d11_mesh.c'))
$d3d11PipelineSrc = @((Join-Path $PSScriptRoot 'src/render/d3d11_pipeline.c'))
$d3d11TextureSrc = @((Join-Path $PSScriptRoot 'src/render/d3d11_texture.c'))
$appSrc = @((Join-Path $PSScriptRoot 'src/app/i4_app.c'))
$clockSrc = @((Join-Path $PSScriptRoot 'src/platform/clock.c'))
$win32TimeSrc = @((Join-Path $PSScriptRoot 'src/platform/win32_time.c'))
$win32WindowSrc = @((Join-Path $PSScriptRoot 'src/platform/win32_window.c'))

function Build-Exe([string]$source, [string]$name, [string[]]$sources = @(), [string[]]$flags = @()) {
    $out = Join-Path $buildDir $name
    Write-Host "compile $name ($Compiler)"
    & $Compiler @cflags -o $out $source $sagSrc @sources @flags
    if ($LASTEXITCODE -ne 0) { throw "compilation failed: $name" }
    return $out
}

function Run-Check([string]$exe, [string]$label) {
    & $exe
    if ($LASTEXITCODE -ne 0) { throw "$label failed (exit $LASTEXITCODE)" }
}

if ($Target -eq 'clean') {
    if (Test-Path -LiteralPath $buildDir) {
        Remove-Item -LiteralPath $buildDir -Recurse -Force
        Write-Host 'removed build\'
    }
    return
}

New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

if ($Target -in @('test', 'all')) {
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_sag.c') 'test_sag.exe') 'SLAG container checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_camera.c') 'test_camera.exe' ($cameraSrc + $bspSrc) @('-lm')) 'camera orientation + visibility checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_camera_path.c') 'test_camera_path.exe' $cameraPathSrc) 'camera path (S-3) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_camera_path_scene.c') 'test_camera_path_scene.exe' ($sceneSrc + $geometrySrc + $emitSrc + $bspSrc + $cameraSrc + $cameraPathSrc + $dfxBspSrc) @('-lm', ('-I' + (Join-Path $PSScriptRoot 'tests')))) 'camera path scene integration (S-3) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_camera_path_tsv.c') 'test_camera_path_tsv.exe' ($sceneSrc + $geometrySrc + $emitSrc + $bspSrc + $cameraSrc + $cameraPathSrc + $dfxBspSrc) @('-lm', ('-I' + (Join-Path $PSScriptRoot 'tests')))) 'camera path against the measured TSV (S-3) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_camera_path_render.c') 'test_camera_path_render.exe' ($sceneSrc + $geometrySrc + $emitSrc + $bspSrc + $cameraSrc + $cameraPathSrc + $dfxBspSrc + $d3d11Src + $d3d11MeshSrc) @('-ld3d11', '-lm')) 'camera path reaches the D3D11 buffers (S-3) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_bsp.c') 'test_bsp.exe' ($bspSrc + $cameraSrc + $dfxBspSrc) @('-DGEX_BSP_TEST_FAULT_INJECT', '-lm')) 'BSP traversal checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_level_emit.c') 'test_level_emit.exe' ($dfxBspSrc + $bspSrc + $cameraSrc + $emitSrc) @('-lm')) 'level emit (S-2) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_geometry.c') 'test_geometry.exe' ($geometrySrc + $emitSrc + $bspSrc + $cameraSrc + $dfxBspSrc) @('-DGEX_GEOM_TEST_FAULT_INJECT', '-lm')) 'geometry conversion (Module 3) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_geometry_shapes.c') 'test_geometry_shapes.exe' ($shapesSrc + $geometrySrc + $emitSrc + $bspSrc + $cameraSrc + $dfxBspSrc) @('-lm')) 'test shapes (Module 5A) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_scene_level.c') 'test_scene_level.exe' ($sceneSrc + $geometrySrc + $emitSrc + $bspSrc + $cameraSrc + $cameraPathSrc + $dfxBspSrc) @('-lm')) 'level loader (Module 5B) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_sky.c') 'test_sky.exe' (@((Join-Path $PSScriptRoot 'src/scene/sky.c')) + $emitSrc) @('-lm')) 'sky BG bank (S-15) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_vfx.c') 'test_vfx.exe' ($vfxSrc + $emitSrc + $bspSrc + $cameraSrc + $dfxBspSrc) @('-lm')) 'VFX texture container (Module 4A) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_actor.c') 'test_actor.exe' ($actorSrc + $dfxBspSrc)) 'actor class/model reader (S-4) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_actor_light.c') 'test_actor_light.exe' @((Join-Path $PSScriptRoot 'src/scene/actor_light.c'))) 'vertex lighting Q12 (S-31) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_flame.c') 'test_flame.exe' ($flameSrc + $actorSrc + $vfxSrc + $dfxBspSrc)) 'actor flame flipbook (S-17) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_actor_scene.c') 'test_actor_scene.exe' ($sceneSrc + $geometrySrc + $emitSrc + $bspSrc + $cameraSrc + $cameraPathSrc + $dfxBspSrc) @('-DGEX_ACTOR_SCENE_TEST', '-lm')) 'dynamic actor layer (S-18) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_menu.c') 'test_menu.exe' ($menuSrc + $emitSrc)) 'menu scene (S-4) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_comp2d.c') 'test_comp2d.exe' ($comp2dSrc + $emitSrc) @('-lm')) '2D compositor (S-13) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_adpcm.c') 'test_adpcm.exe' $audioSrc) 'ADPCM checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_audio.c') 'test_audio.exe' $audioSrc) 'audio path checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_frame.c') 'test_frame.exe' ($coreSrc + $audioSrc)) 'frame loop checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_input.c') 'test_input.exe' $inputSrc) 'input state checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_app.c') 'test_i4_app.exe' ($appSrc + $inputSrc + $renderSrc + $coreSrc + $audioSrc + $clockSrc + $d3d11Src + $d3d11SwapSrc + $d3d11RenderSrc + $d3d11PipelineSrc) @('-ld3d11', '-luuid')) 'I-4 app checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_win32_time.c') 'test_win32_time.exe' ($clockSrc + $win32TimeSrc)) 'Win32 clock checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_device.c') 'test_device.exe' ($audioSrc + $deviceSrc) @('-ldsound')) 'device backend checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_d3d11_device.c') 'test_d3d11_device.exe' $d3d11Src @('-ld3d11')) 'D3D11 device checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_d3d11_mesh.c') 'test_d3d11_mesh.exe' ($d3d11Src + $d3d11MeshSrc + $geometrySrc + $emitSrc + $bspSrc + $cameraSrc + $dfxBspSrc) @('-ld3d11', '-lm')) 'D3D11 mesh buffer (Module 3) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_d3d11_pipeline.c') 'test_d3d11_pipeline.exe' ($d3d11Src + $d3d11MeshSrc + $d3d11PipelineSrc + $d3d11TextureSrc + $vfxSrc + $d3d11RenderSrc + $geometrySrc + $shapesSrc + $emitSrc + $bspSrc + $cameraSrc + $dfxBspSrc) @('-DGEX_PIPELINE_TEST_FAULT_INJECT', '-ld3d11', '-lm')) 'D3D11 draw pipeline (Module 5A) checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_d3d11_swapchain.c') 'test_d3d11_swapchain.exe' ($d3d11Src + $d3d11SwapSrc + $inputSrc + $win32WindowSrc) @('-ld3d11', '-luuid')) 'D3D11 swapchain checks'
    Run-Check (Build-Exe (Join-Path $PSScriptRoot 'tests/test_d3d11_renderer.c') 'test_d3d11_renderer.exe' ($d3d11Src + $d3d11SwapSrc + $d3d11RenderSrc + $d3d11PipelineSrc + $d3d11TextureSrc + $vfxSrc + $appSrc + $inputSrc + $renderSrc + $coreSrc + $audioSrc + $clockSrc + $win32TimeSrc + $win32WindowSrc) @('-ld3d11', '-luuid', '-luser32', '-lgdi32', '-lwinmm')) 'D3D11 renderer checks'
}

if ($Target -in @('loop', 'all')) {
    $exe = Build-Exe (Join-Path $PSScriptRoot 'src/app/i4_main_win32.c') 'gexloop.exe' ($appSrc + $inputSrc + $renderSrc + $coreSrc + $audioSrc + $clockSrc + $win32TimeSrc + $win32WindowSrc + $d3d11Src + $d3d11SwapSrc + $d3d11RenderSrc + $d3d11PipelineSrc + $d3d11TextureSrc + $d3d11MeshSrc + $vfxSrc + $geometrySrc + $shapesSrc + $sceneSrc + $emitSrc + $bspSrc + $cameraSrc + $cameraPathSrc + $dfxBspSrc) @('-ld3d11', '-luuid', '-luser32', '-lgdi32', '-lwinmm')
    Write-Host "built $exe (run it from a console; Escape or close the window)"
}

if ($Target -in @('probe', 'all')) {
    $exe = Build-Exe (Join-Path $PSScriptRoot 'tools/d3d11probe.c') 'd3d11probe.exe' $d3d11Src @('-ld3d11')
    & $exe
    if ($LASTEXITCODE -ne 0) { throw "d3d11probe failed (exit $LASTEXITCODE)" }
    $exe = Build-Exe (Join-Path $PSScriptRoot 'tools/swapprobe.c') 'swapprobe.exe' ($d3d11Src + $d3d11SwapSrc + $inputSrc + $win32WindowSrc) @('-ld3d11', '-luuid', '-luser32', '-lgdi32')
    & $exe --hardware
    if ($LASTEXITCODE -ne 0) { throw "swapprobe failed (exit $LASTEXITCODE)" }
}

if ($Target -in @('demo', 'all')) {
    $exe = Build-Exe (Join-Path $PSScriptRoot 'tools/sagdump.c') 'sagdump.exe'
    $fixture = Join-Path $buildDir 'demo.sag'
    node (Join-Path $PSScriptRoot 'tests/make_demo_sag.mjs') $fixture
    if ($LASTEXITCODE -ne 0) { throw 'fixture generation failed' }
    & $exe $fixture
    if ($LASTEXITCODE -ne 0) { throw "sagdump failed (exit $LASTEXITCODE)" }
}

if ($Target -in @('demo', 'all')) {
    $exe = Build-Exe (Join-Path $PSScriptRoot 'tools/framedemo.c') 'framedemo.exe' ($coreSrc + $audioSrc)
    & $exe --frames 4
    if ($LASTEXITCODE -ne 0) { throw "framedemo failed (exit $LASTEXITCODE)" }
    & $exe --decoupled --frames 3 --dt 60000 --audio
    if ($LASTEXITCODE -ne 0) { throw "framedemo --decoupled failed (exit $LASTEXITCODE)" }
}

if ($Target -in @('audio', 'demo', 'all')) {
    $exe = Build-Exe (Join-Path $PSScriptRoot 'tools/sagplay.c') 'sagplay.exe' ($audioSrc + $deviceSrc) @('-lm', '-ldsound')
    & $exe
    if ($LASTEXITCODE -ne 0) { throw "sagplay failed (exit $LASTEXITCODE)" }
}

Write-Host 'ok'
