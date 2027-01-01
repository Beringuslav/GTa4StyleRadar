cmake_minimum_required(VERSION 3.24)

project(GTa4StyleRadar VERSION 0.1.0 LANGUAGES CXX)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

if(NOT WIN32)
    message(FATAL_ERROR "GTa4StyleRadar currently targets Windows only.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "GTa4StyleRadar must be built for 64-bit Windows (x64).")
endif()

add_library(GTa4StyleRadar SHARED
    src/dllmain.cpp
    src/ring_geometry.cpp
    src/circular_clip_geometry.cpp
    src/build_identity.cpp
    src/pattern_scan.cpp
    src/bigmap_state_reader.cpp
    src/minimap_component_controller.cpp
    src/special_ability_meter_reader.cpp
    src/radar_mask_policy.cpp
    src/runtime_diagnostics.cpp
    src/scripthookv_runtime_probe.cpp
    src/scripthookv_api.cpp
    src/blip_snapshot.cpp
    src/blip_pool_reader.cpp
    src/scaleform_runtime_probe.cpp
    src/scaleform_native_calls.cpp
    src/radar_asset_paths.cpp
    src/radar_texture_asset.cpp
    src/d3d11_context_state_guard.cpp
    src/d3d11_ring_renderer.cpp
    src/radar_overlay_runtime.cpp
)
target_include_directories(GTa4StyleRadar PRIVATE include)
target_compile_features(GTa4StyleRadar PRIVATE cxx_std_17)
target_link_libraries(GTa4StyleRadar PRIVATE d3d11 dxgi Version windowscodecs ole32)

include(CTest)
if(BUILD_TESTING)
    add_executable(GTa4StyleRadarTests
        tests/ring_geometry_tests.cpp
        src/ring_geometry.cpp
        src/circular_clip_geometry.cpp
    )
    target_include_directories(GTa4StyleRadarTests PRIVATE include)
    target_compile_features(GTa4StyleRadarTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.RingGeometry COMMAND GTa4StyleRadarTests)

    add_executable(GTa4StyleRadarCircularClipTests
        tests/circular_clip_geometry_tests.cpp
        src/circular_clip_geometry.cpp
    )
    target_include_directories(GTa4StyleRadarCircularClipTests PRIVATE include)
    target_compile_features(GTa4StyleRadarCircularClipTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.CircularClipGeometry COMMAND GTa4StyleRadarCircularClipTests)

    add_executable(GTa4StyleRadarBuildIdentityTests
        tests/build_identity_tests.cpp
        src/build_identity.cpp
    )
    target_include_directories(GTa4StyleRadarBuildIdentityTests PRIVATE include)
    target_link_libraries(GTa4StyleRadarBuildIdentityTests PRIVATE Version)
    target_compile_features(GTa4StyleRadarBuildIdentityTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.BuildIdentity COMMAND GTa4StyleRadarBuildIdentityTests)

    add_executable(GTa4StyleRadarPatternScanTests
        tests/pattern_scan_tests.cpp
        src/pattern_scan.cpp
        src/build_identity.cpp
    )
    target_include_directories(GTa4StyleRadarPatternScanTests PRIVATE include)
    target_link_libraries(GTa4StyleRadarPatternScanTests PRIVATE Version)
    target_compile_features(GTa4StyleRadarPatternScanTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.PatternScan COMMAND GTa4StyleRadarPatternScanTests)

    add_executable(GTa4StyleRadarMaskPolicyTests
        tests/radar_mask_policy_tests.cpp
        src/radar_mask_policy.cpp
    )
    target_include_directories(GTa4StyleRadarMaskPolicyTests PRIVATE include)
    target_compile_features(GTa4StyleRadarMaskPolicyTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.MaskPolicy COMMAND GTa4StyleRadarMaskPolicyTests)

    add_executable(GTa4StyleRadarRuntimeDiagnosticsTests
        tests/runtime_diagnostics_tests.cpp
        src/runtime_diagnostics.cpp
        src/scripthookv_runtime_probe.cpp
        src/scripthookv_api.cpp
        src/blip_snapshot.cpp
        src/scaleform_runtime_probe.cpp
        src/scaleform_native_calls.cpp
        src/build_identity.cpp
        src/pattern_scan.cpp
        src/bigmap_state_reader.cpp
        src/minimap_component_controller.cpp
        src/special_ability_meter_reader.cpp
        src/radar_asset_paths.cpp
        src/radar_texture_asset.cpp
        src/radar_overlay_runtime.cpp
        src/d3d11_pixel_readback.cpp
        src/meter_pixel_sampler.cpp
        src/d3d11_ring_renderer.cpp
        src/d3d11_context_state_guard.cpp
        src/ring_geometry.cpp
    )
    target_include_directories(GTa4StyleRadarRuntimeDiagnosticsTests PRIVATE include)
    target_compile_definitions(GTa4StyleRadarRuntimeDiagnosticsTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
    target_link_libraries(GTa4StyleRadarRuntimeDiagnosticsTests PRIVATE Version d3d11 dxgi windowscodecs ole32)
    target_compile_features(GTa4StyleRadarRuntimeDiagnosticsTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.RuntimeDiagnostics COMMAND GTa4StyleRadarRuntimeDiagnosticsTests)

    add_executable(GTa4StyleRadarScaleformNativeCallsTests
        tests/scaleform_native_calls_tests.cpp
        src/scaleform_native_calls.cpp
        src/scripthookv_api.cpp
    )
    target_include_directories(GTa4StyleRadarScaleformNativeCallsTests PRIVATE include)
    target_compile_features(GTa4StyleRadarScaleformNativeCallsTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.ScaleformNativeCalls COMMAND GTa4StyleRadarScaleformNativeCallsTests)

    add_library(GTa4StyleRadarScriptHookVApiFixture SHARED
        tests/scripthookv_api_fixture.cpp
    )
    target_compile_features(GTa4StyleRadarScriptHookVApiFixture PRIVATE cxx_std_17)
    set_target_properties(GTa4StyleRadarScriptHookVApiFixture PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>"
    )

    add_executable(GTa4StyleRadarScriptHookVApiTests
        tests/scripthookv_api_tests.cpp
        src/scripthookv_api.cpp
    )
    target_include_directories(GTa4StyleRadarScriptHookVApiTests PRIVATE include)
    add_dependencies(GTa4StyleRadarScriptHookVApiTests GTa4StyleRadarScriptHookVApiFixture)
    target_compile_features(GTa4StyleRadarScriptHookVApiTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.ScriptHookVApi COMMAND GTa4StyleRadarScriptHookVApiTests)

    add_executable(GTa4StyleRadarBlipPoolReaderTests
        tests/blip_pool_reader_tests.cpp
        src/blip_pool_reader.cpp
        src/pattern_scan.cpp
        src/build_identity.cpp
    )
    target_include_directories(GTa4StyleRadarBlipPoolReaderTests PRIVATE include)
    target_link_libraries(GTa4StyleRadarBlipPoolReaderTests PRIVATE Version)
    target_compile_features(GTa4StyleRadarBlipPoolReaderTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.BlipPoolReader COMMAND GTa4StyleRadarBlipPoolReaderTests)

    add_executable(GTa4StyleRadarBlipSnapshotTests
        tests/blip_snapshot_tests.cpp
        src/blip_snapshot.cpp
        src/scripthookv_api.cpp
    )
    target_include_directories(GTa4StyleRadarBlipSnapshotTests PRIVATE include)
    target_compile_features(GTa4StyleRadarBlipSnapshotTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.BlipSnapshot COMMAND GTa4StyleRadarBlipSnapshotTests)

    add_executable(GTa4StyleRadarMeterPixelSamplerTests
        tests/meter_pixel_sampler_tests.cpp
        src/meter_pixel_sampler.cpp
    )
    target_include_directories(GTa4StyleRadarMeterPixelSamplerTests PRIVATE include)
    target_compile_features(GTa4StyleRadarMeterPixelSamplerTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.MeterPixelSampler COMMAND GTa4StyleRadarMeterPixelSamplerTests)


    add_executable(GTa4StyleRadarSpecialAbilityMeterTests
        tests/special_ability_meter_reader_tests.cpp
        src/special_ability_meter_reader.cpp
        src/pattern_scan.cpp
        src/build_identity.cpp
    )
    target_include_directories(GTa4StyleRadarSpecialAbilityMeterTests PRIVATE include)
    target_link_libraries(GTa4StyleRadarSpecialAbilityMeterTests PRIVATE Version)
    target_compile_features(GTa4StyleRadarSpecialAbilityMeterTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.SpecialAbilityMeter COMMAND GTa4StyleRadarSpecialAbilityMeterTests)

    add_executable(GTa4StyleRadarHealthMeterColorTests
        tests/radar_meter_color_tests.cpp
    )
    target_include_directories(GTa4StyleRadarHealthMeterColorTests PRIVATE include)
    target_compile_features(GTa4StyleRadarHealthMeterColorTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.HealthMeterColor COMMAND GTa4StyleRadarHealthMeterColorTests)

    add_executable(GTa4StyleRadarAssetPathTests
        tests/radar_asset_paths_tests.cpp
        src/radar_asset_paths.cpp
    )
    target_include_directories(GTa4StyleRadarAssetPathTests PRIVATE include)
    target_compile_features(GTa4StyleRadarAssetPathTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.AssetPaths COMMAND GTa4StyleRadarAssetPathTests)

    add_executable(GTa4StyleRadarTextureAssetTests
        tests/radar_texture_asset_tests.cpp
        src/radar_texture_asset.cpp
        src/ring_geometry.cpp
    )
    target_include_directories(GTa4StyleRadarTextureAssetTests PRIVATE include)
    target_compile_features(GTa4StyleRadarTextureAssetTests PRIVATE cxx_std_17)
    target_compile_definitions(GTa4StyleRadarTextureAssetTests PRIVATE
        GT4SR_TEST_PNG_PATH="${CMAKE_CURRENT_SOURCE_DIR}/tests/assets/radardisc_alpha_test.png"
        GT4SR_TEST_RADARDISC_PATH="${CMAKE_CURRENT_SOURCE_DIR}/assets/radardisc.png"
        GT4SR_TEST_ALTERNATE_RADARDISC_PATH="${CMAKE_CURRENT_SOURCE_DIR}/assets/ALTERNATE radardisc/1/radardisc.png"
    )
    target_link_libraries(GTa4StyleRadarTextureAssetTests PRIVATE windowscodecs ole32)
    add_test(NAME GTa4StyleRadar.TextureAsset COMMAND GTa4StyleRadarTextureAssetTests)

    add_executable(GTa4StyleRadarD3D11ReadbackTests
        tests/d3d11_pixel_readback_tests.cpp
        src/d3d11_pixel_readback.cpp
        src/d3d11_context_state_guard.cpp
        src/d3d11_ring_renderer.cpp
        src/ring_geometry.cpp
        src/meter_pixel_sampler.cpp
    )
    target_include_directories(GTa4StyleRadarD3D11ReadbackTests PRIVATE include)
    target_compile_features(GTa4StyleRadarD3D11ReadbackTests PRIVATE cxx_std_17)
    target_compile_definitions(GTa4StyleRadarD3D11ReadbackTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(GTa4StyleRadarD3D11ReadbackTests PRIVATE d3d11 dxgi)
    add_test(NAME GTa4StyleRadar.D3D11PixelReadback COMMAND GTa4StyleRadarD3D11ReadbackTests)

    add_executable(GTa4StyleRadarBigMapStateTests
        tests/bigmap_state_reader_tests.cpp
        src/bigmap_state_reader.cpp
        src/pattern_scan.cpp
        src/build_identity.cpp
    )
    target_include_directories(GTa4StyleRadarBigMapStateTests PRIVATE include)
    target_link_libraries(GTa4StyleRadarBigMapStateTests PRIVATE Version)
    target_compile_features(GTa4StyleRadarBigMapStateTests PRIVATE cxx_std_17)
    add_test(NAME GTa4StyleRadar.BigMapState COMMAND GTa4StyleRadarBigMapStateTests)
endif()
target_compile_definitions(GTa4StyleRadar PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

set_target_properties(GTa4StyleRadar PROPERTIES
    OUTPUT_NAME "GTa4StyleRadar"
    PREFIX ""
    SUFFIX ".asi"
)

add_custom_command(TARGET GTa4StyleRadar POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/GTa4StyleRadar.ini.example"
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/GTa4StyleRadar.ini"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/radardisc"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/radardisc.png"
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/radardisc/radardisc.png"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/radarringback.png"
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/radardisc/radarringback.png"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/radardisc/alternatives"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/ALTERNATE radardisc/1/radarringback.png"
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/radardisc/alternatives/radarringback_option_2.png"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/game-assets/scaleform_minimap"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/game-assets/graphics_ytd"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/minimap.gfx"
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/game-assets/scaleform_minimap/minimap.gfx"
    COMMAND ${Python3_EXECUTABLE}
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/patch_minimap_gfx_asset_catalog.py"
        --input "${CMAKE_CURRENT_SOURCE_DIR}/assets/minimap.gfx"
        --output "$<TARGET_FILE_DIR:GTa4StyleRadar>/game-assets/scaleform_minimap/minimap.gfx"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/radarmasksm.png"
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/game-assets/graphics_ytd/radarmasksm.png"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/radarmasklg.png"
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/game-assets/graphics_ytd/radarmasklg.png"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/GAME_ASSET_INSTALLATION.txt"
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/game-assets/README.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/RELEASE_README.txt"
        "$<TARGET_FILE_DIR:GTa4StyleRadar>/README.txt"
    COMMENT "Packaging both supported radar backing options, modified minimap GFX, gameplay masks, and user instructions"
    VERBATIM
)

if(MSVC)
    target_compile_options(GTa4StyleRadar PRIVATE /W4 /permissive- /EHsc)
endif()
