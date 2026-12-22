cmake_minimum_required(VERSION 4.2)

project(DisDorktion VERSION 0.1.1 LANGUAGES CXX)

include(CTest)
include(cmake/Dependencies.cmake)

option(DISDORKTION_BUILD_PLUGIN "Build the VST3 and Standalone plugin targets" ON)
option(DISDORKTION_BUILD_AUDITION_APP "Build the development audition application" ${DISDORKTION_BUILD_PLUGIN})

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(JUCE_WEB_BROWSER 0 CACHE BOOL "Disable JUCE web browser support" FORCE)
set(JUCE_USE_CURL 0 CACHE BOOL "Disable JUCE curl support" FORCE)
set(JUCE_VST3_CAN_REPLACE_VST2 0 CACHE BOOL "Disable VST2 replacement support" FORCE)
set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "Do not build JUCE extras" FORCE)
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "Do not build JUCE examples" FORCE)

disdorktion_fetch_dependencies()

add_library(disdorktion_dsp STATIC
    src/dsp/ReferenceGain.cpp
    src/dsp/Gain.cpp
    src/dsp/InputSection.cpp
    src/dsp/FullChain.cpp
    src/dsp/OutputSection.cpp
    src/dsp/BitCrusher.cpp
    src/dsp/TanhSaturation.cpp
    src/dsp/WaveFolder.cpp
    src/dsp/MiddleSection.cpp
    src/dsp/AdaaWaveFolder.cpp
)
target_include_directories(disdorktion_dsp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_features(disdorktion_dsp PUBLIC cxx_std_20)
target_include_directories(disdorktion_dsp PUBLIC "${JUCE_MODULES_DIR}")
target_compile_definitions(disdorktion_dsp PUBLIC
    JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1
    JUCE_MODULE_AVAILABLE_juce_core=1
    JUCE_MODULE_AVAILABLE_juce_dsp=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(disdorktion_dsp
    PUBLIC juce::juce_recommended_config_flags
    PRIVATE juce::juce_dsp juce::juce_core
)

if(DISDORKTION_BUILD_PLUGIN)
    juce_add_binary_data(DisDorktionFaceplate
        HEADER_NAME DisDorktionFaceplateData.h
        NAMESPACE DisDorktionFaceplateData
        SOURCES references/faceplate@4x.png references/knob_atlas@4x.png references/layout.json)
endif()

if(BUILD_TESTING)
    # Discover against the configuration selected by CTest. POST_BUILD shares
    # one test list across VS configurations and can run Debug for Release.
    set(CMAKE_CATCH_DISCOVER_TESTS_DISCOVERY_MODE PRE_TEST)
    include(Catch)

    add_executable(disdorktion_dsp_tests
        tests/ModuleContractTests.cpp
        tests/ReferenceGainTests.cpp
        tests/GainTests.cpp
        tests/InputSectionTests.cpp
        tests/FullChainTests.cpp
        tests/DriverRoutingTests.cpp
        tests/OutputSectionTests.cpp
        tests/OutputSectionQualificationTests.cpp
        tests/OutputBenchmarkTests.cpp
        tests/BitCrusherTests.cpp
        tests/TanhSaturationTests.cpp
        tests/WaveFolderTests.cpp
        tests/MiddleSectionTests.cpp
        tests/MiddleSectionQualificationTests.cpp
        tests/AdaaWaveFolderTests.cpp
        tests/CutoffFilterTests.cpp
        tests/ResonantCombTests.cpp
        tests/FrequencyDispersionTests.cpp
        tests/ToneTests.cpp
        tests/ToneSignalTests.cpp
        tests/BenchmarkSamplingTests.cpp
    )
    target_link_libraries(disdorktion_dsp_tests PRIVATE disdorktion_dsp Catch2::Catch2WithMain)
    # The full independent response matrix also runs the warm bypass stages;
    # allow its unoptimized Debug workload without relaxing numeric gates.
    catch_discover_tests(disdorktion_dsp_tests TEST_PREFIX "dsp::" PROPERTIES TIMEOUT 300)

    add_executable(disdorktion_realtime_tests
        tests/RealtimeSafetyTests.cpp
        tests/GainRealtimeTests.cpp
        tests/InputSectionRealtimeTests.cpp
        tests/FullChainRealtimeTests.cpp
        tests/OutputSectionRealtimeTests.cpp
        tests/BitCrusherRealtimeTests.cpp
        tests/TanhSaturationRealtimeTests.cpp
        tests/WaveFolderRealtimeTests.cpp
        tests/MiddleSectionRealtimeTests.cpp
        tests/CutoffFilterRealtimeTests.cpp
        tests/ResonantCombRealtimeTests.cpp
        tests/FrequencyDispersionRealtimeTests.cpp
        tests/ToneRealtimeTests.cpp
        tests/AllocationTracking.cpp
    )
    target_link_libraries(disdorktion_realtime_tests PRIVATE disdorktion_dsp Catch2::Catch2WithMain)
    catch_discover_tests(disdorktion_realtime_tests TEST_PREFIX "rt::" PROPERTIES TIMEOUT 30)

    if(DISDORKTION_BUILD_PLUGIN)
        add_executable(disdorktion_adapter_tests
            tests/PluginAdapterTests.cpp
            tests/FullChainPluginTests.cpp
            tests/PluginPresetTests.cpp
            tests/PresetManagerTests.cpp
            tests/PluginPresetMeasurementTests.cpp
            tests/PluginEditorTests.cpp
            tests/AllocationTracking.cpp
            src/plugin/PluginProcessor.cpp
            src/plugin/PluginPresentation.cpp
            src/plugin/PresetManager.cpp
            src/plugin/PluginEditor.cpp
            src/plugin/FaceplateLayout.cpp
        )
        target_include_directories(disdorktion_adapter_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
        target_link_libraries(disdorktion_adapter_tests PRIVATE disdorktion_dsp DisDorktionFaceplate Catch2::Catch2WithMain juce::juce_audio_processors)
        target_compile_definitions(disdorktion_adapter_tests PRIVATE
            JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
        # Includes the complete deterministic preset/transition measurement grid.
        catch_discover_tests(disdorktion_adapter_tests TEST_PREFIX "adapter::" PROPERTIES TIMEOUT 300)
    endif()
endif()

if(DISDORKTION_BUILD_PLUGIN)
    juce_add_plugin(DisDorktion
        VERSION ${PROJECT_VERSION}
        COMPANY_NAME LordZordack
        BUNDLE_ID com.DisDorktion.DisDorktion
        PLUGIN_MANUFACTURER_CODE Dsdk
        PLUGIN_CODE Dsdk
        FORMATS VST3 Standalone
        PRODUCT_NAME DisDorktion
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
    )
    target_sources(DisDorktion PRIVATE src/plugin/PluginProcessor.cpp
        src/plugin/PluginPresentation.cpp src/plugin/PresetManager.cpp src/plugin/PluginEditor.cpp
        src/plugin/FaceplateLayout.cpp)
    target_include_directories(DisDorktion PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(DisDorktion PRIVATE disdorktion_dsp DisDorktionFaceplate juce::juce_audio_utils)
    target_compile_definitions(DisDorktion PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
endif()

add_executable(disdorktion_reference_gain_benchmark
    benchmarks/ReferenceGainBenchmark.cpp
)
target_link_libraries(disdorktion_reference_gain_benchmark PRIVATE disdorktion_dsp)
add_executable(disdorktion_gain_benchmark benchmarks/ReferenceGainBenchmark.cpp)
add_executable(disdorktion_driver_calibration tools/DriverCalibrationMain.cpp)
target_link_libraries(disdorktion_driver_calibration PRIVATE disdorktion_dsp)
target_link_libraries(disdorktion_gain_benchmark PRIVATE disdorktion_dsp)
target_compile_definitions(disdorktion_gain_benchmark PRIVATE DISDORKTION_PRODUCTION_GAIN_BENCHMARK=1)
add_executable(disdorktion_input_benchmark benchmarks/ReferenceGainBenchmark.cpp)
target_link_libraries(disdorktion_input_benchmark PRIVATE disdorktion_dsp)
target_compile_definitions(disdorktion_input_benchmark PRIVATE DISDORKTION_INPUT_SECTION_BENCHMARK=1)
add_executable(disdorktion_output_benchmark benchmarks/ReferenceGainBenchmark.cpp)
target_link_libraries(disdorktion_output_benchmark PRIVATE disdorktion_dsp juce::juce_cryptography)
target_compile_definitions(disdorktion_output_benchmark PRIVATE
    DISDORKTION_OUTPUT_SECTION_BENCHMARK=1 DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(disdorktion_bit_crusher_benchmark benchmarks/ReferenceGainBenchmark.cpp)
target_link_libraries(disdorktion_bit_crusher_benchmark PRIVATE disdorktion_dsp)
target_compile_definitions(disdorktion_bit_crusher_benchmark PRIVATE DISDORKTION_BIT_CRUSHER_BENCHMARK=1)
add_executable(disdorktion_tanh_saturation_benchmark benchmarks/ReferenceGainBenchmark.cpp)
target_link_libraries(disdorktion_tanh_saturation_benchmark PRIVATE disdorktion_dsp)
target_compile_definitions(disdorktion_tanh_saturation_benchmark PRIVATE DISDORKTION_TANH_SATURATION_BENCHMARK=1)
add_executable(disdorktion_wave_folder_benchmark benchmarks/ReferenceGainBenchmark.cpp)
target_link_libraries(disdorktion_wave_folder_benchmark PRIVATE disdorktion_dsp)
target_compile_definitions(disdorktion_wave_folder_benchmark PRIVATE DISDORKTION_WAVE_FOLDER_BENCHMARK=1)
if(WIN32)
    target_link_libraries(disdorktion_output_benchmark PRIVATE PowrProf)
    target_compile_definitions(disdorktion_output_benchmark PRIVATE
        DISDORKTION_WINDOWS_SDK_VERSION="${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
    target_link_libraries(disdorktion_input_benchmark PRIVATE PowrProf)
    target_compile_definitions(disdorktion_input_benchmark PRIVATE
        DISDORKTION_WINDOWS_SDK_VERSION=\"${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}\")
    target_link_libraries(disdorktion_wave_folder_benchmark PRIVATE PowrProf)
    target_compile_definitions(disdorktion_wave_folder_benchmark PRIVATE
        DISDORKTION_WINDOWS_SDK_VERSION=\"${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}\")
    target_link_libraries(disdorktion_tanh_saturation_benchmark PRIVATE PowrProf)
    target_compile_definitions(disdorktion_tanh_saturation_benchmark PRIVATE
        DISDORKTION_WINDOWS_SDK_VERSION=\"${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}\")
    target_link_libraries(disdorktion_bit_crusher_benchmark PRIVATE PowrProf)
    target_compile_definitions(disdorktion_bit_crusher_benchmark PRIVATE
        DISDORKTION_WINDOWS_SDK_VERSION=\"${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}\")
    target_link_libraries(disdorktion_gain_benchmark PRIVATE PowrProf)
    target_compile_definitions(disdorktion_gain_benchmark PRIVATE
        DISDORKTION_WINDOWS_SDK_VERSION=\"${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}\")
    target_link_libraries(disdorktion_reference_gain_benchmark PRIVATE PowrProf)
    target_compile_definitions(disdorktion_reference_gain_benchmark PRIVATE
        DISDORKTION_WINDOWS_SDK_VERSION=\"${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}\")
endif()

# Harness sources and offline tools are available without GUI/device modules.
execute_process(COMMAND git rev-parse --short HEAD
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    OUTPUT_VARIABLE DISDORKTION_REVISION OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(NOT DISDORKTION_REVISION)
    set(DISDORKTION_REVISION "unknown")
endif()
target_compile_definitions(disdorktion_input_benchmark PRIVATE
    DISDORKTION_BUILD_ID="${PROJECT_VERSION}-${DISDORKTION_REVISION}-$<CONFIG>")
target_compile_definitions(disdorktion_output_benchmark PRIVATE
    DISDORKTION_BUILD_ID="${PROJECT_VERSION}-${DISDORKTION_REVISION}-$<CONFIG>")
add_library(disdorktion_harness STATIC
    src/harness/AuditionEngine.cpp
    src/harness/SignalSource.cpp
    src/harness/SineVoice.cpp
    src/harness/LoopSource.cpp
    src/harness/ExperimentRecord.cpp
    src/harness/OfflineRender.cpp
)
target_link_libraries(disdorktion_harness PUBLIC disdorktion_dsp
    PRIVATE juce::juce_audio_formats juce::juce_cryptography)
target_compile_definitions(disdorktion_harness PUBLIC
    DISDORKTION_BUILD_ID="${PROJECT_VERSION}-${DISDORKTION_REVISION}-$<CONFIG>"
    JUCE_MODULE_AVAILABLE_juce_audio_formats=1
    JUCE_MODULE_AVAILABLE_juce_cryptography=1)

add_executable(disdorktion_render tools/RenderMain.cpp)
add_executable(disdorktion_comb_measurements tools/ResonantCombMeasureMain.cpp)
add_executable(disdorktion_dispersion_measurements tools/FrequencyDispersionMeasureMain.cpp)
add_executable(disdorktion_dispersion_benchmark tools/FrequencyDispersionBenchmarkMain.cpp)
add_executable(disdorktion_tone_measurements tools/ToneMeasureMain.cpp)
add_executable(disdorktion_tone_benchmark tools/ToneBenchmarkMain.cpp)
foreach(tone_target disdorktion_tone_measurements disdorktion_tone_benchmark)
    target_link_libraries(${tone_target} PRIVATE disdorktion_dsp juce::juce_cryptography)
    target_compile_definitions(${tone_target} PRIVATE DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
endforeach()
if(WIN32)
    target_link_libraries(disdorktion_tone_benchmark PRIVATE PowrProf)
    target_compile_definitions(disdorktion_tone_benchmark PRIVATE DISDORKTION_WINDOWS_SDK_VERSION="${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
endif()
target_link_libraries(disdorktion_dispersion_benchmark PRIVATE disdorktion_dsp juce::juce_cryptography)
target_compile_definitions(disdorktion_dispersion_benchmark PRIVATE DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(disdorktion_dispersion_measurements PRIVATE disdorktion_dsp juce::juce_cryptography juce::juce_audio_formats)
target_compile_definitions(disdorktion_dispersion_measurements PRIVATE DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_link_libraries(disdorktion_dispersion_benchmark PRIVATE PowrProf)
    target_compile_definitions(disdorktion_dispersion_benchmark PRIVATE DISDORKTION_WINDOWS_SDK_VERSION="${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
    target_link_libraries(disdorktion_dispersion_measurements PRIVATE PowrProf)
    target_compile_definitions(disdorktion_dispersion_measurements PRIVATE DISDORKTION_WINDOWS_SDK_VERSION="${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
endif()
add_executable(disdorktion_comb_benchmark benchmarks/ResonantCombBenchmark.cpp)
foreach(comb_target disdorktion_comb_measurements disdorktion_comb_benchmark)
    target_link_libraries(${comb_target} PRIVATE disdorktion_dsp juce::juce_cryptography)
    target_compile_definitions(${comb_target} PRIVATE DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
endforeach()
if(WIN32)
    target_link_libraries(disdorktion_comb_benchmark PRIVATE PowrProf)
    target_compile_definitions(disdorktion_comb_benchmark PRIVATE
        DISDORKTION_WINDOWS_SDK_VERSION="${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
endif()
add_executable(disdorktion_full_chain_measurements tools/FullChainMeasureMain.cpp)
target_link_libraries(disdorktion_full_chain_measurements PRIVATE disdorktion_dsp juce::juce_cryptography)
target_compile_definitions(disdorktion_full_chain_measurements PRIVATE DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(disdorktion_full_chain_benchmark benchmarks/FullChainBenchmark.cpp)

add_executable(disdorktion_expanded_chain_qualification tools/ExpandedChainQualification.cpp)
add_executable(disdorktion_middle_cpu benchmarks/MiddleSectionBenchmark.cpp)
target_link_libraries(disdorktion_middle_cpu PRIVATE disdorktion_dsp juce::juce_cryptography)
target_compile_definitions(disdorktion_middle_cpu PRIVATE DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}" DISDORKTION_CMAKE_CACHE="${CMAKE_BINARY_DIR}/CMakeCache.txt")
if(BUILD_TESTING)
    add_test(NAME middle_cpu_schedule COMMAND disdorktion_middle_cpu --self-test)
endif()
if(WIN32)
    target_link_libraries(disdorktion_middle_cpu PRIVATE PowrProf)
    target_compile_definitions(disdorktion_middle_cpu PRIVATE DISDORKTION_WINDOWS_SDK_VERSION="${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
endif()
add_executable(disdorktion_expanded_chain_profile tools/ExpandedChainProfile.cpp)
add_executable(disdorktion_expanded_chain_golden tools/ExpandedChainGolden.cpp)
foreach(cpu_research_target disdorktion_expanded_chain_profile disdorktion_expanded_chain_golden)
    target_link_libraries(${cpu_research_target} PRIVATE disdorktion_dsp juce::juce_cryptography)
    target_compile_definitions(${cpu_research_target} PRIVATE DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    if(WIN32)
        target_link_libraries(${cpu_research_target} PRIVATE PowrProf)
        target_compile_definitions(${cpu_research_target} PRIVATE DISDORKTION_WINDOWS_SDK_VERSION="${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
    endif()
endforeach()
target_link_libraries(disdorktion_expanded_chain_qualification PRIVATE disdorktion_dsp juce::juce_cryptography)
target_compile_definitions(disdorktion_expanded_chain_qualification PRIVATE DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_link_libraries(disdorktion_expanded_chain_qualification PRIVATE PowrProf)
    target_compile_definitions(disdorktion_expanded_chain_qualification PRIVATE DISDORKTION_WINDOWS_SDK_VERSION="${CMAKE_VS_WINDOWS_TARGET_PLATFORM_VERSION}")
endif()
target_link_libraries(disdorktion_full_chain_benchmark PRIVATE disdorktion_dsp juce::juce_cryptography)
target_compile_definitions(disdorktion_full_chain_benchmark PRIVATE DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(disdorktion_render PRIVATE disdorktion_harness)
add_executable(disdorktion_gain_transitions tools/GainTransitionMain.cpp)
target_link_libraries(disdorktion_gain_transitions PRIVATE disdorktion_harness)
add_executable(disdorktion_input_measurements tools/InputSectionMeasureMain.cpp)
target_link_libraries(disdorktion_input_measurements PRIVATE disdorktion_harness)
target_compile_definitions(disdorktion_input_measurements PRIVATE DISDORKTION_GIT_REVISION="${DISDORKTION_REVISION}")
add_executable(disdorktion_bit_crusher_measurements tools/BitCrusherMeasureMain.cpp)
target_link_libraries(disdorktion_bit_crusher_measurements PRIVATE disdorktion_harness)
add_executable(disdorktion_tanh_saturation_measurements tools/TanhSaturationMeasureMain.cpp)
target_link_libraries(disdorktion_tanh_saturation_measurements PRIVATE disdorktion_harness)
add_executable(disdorktion_wave_folder_measurements tools/WaveFolderMeasureMain.cpp)
target_link_libraries(disdorktion_wave_folder_measurements PRIVATE disdorktion_harness)
add_executable(disdorktion_cutoff_filter_measurements tools/CutoffFilterMeasureMain.cpp)
target_link_libraries(disdorktion_cutoff_filter_measurements PRIVATE disdorktion_harness)
add_executable(disdorktion_output_measurements tools/OutputSectionMeasureMain.cpp)
target_link_libraries(disdorktion_output_measurements PRIVATE disdorktion_harness juce::juce_cryptography)
target_compile_definitions(disdorktion_output_measurements PRIVATE
    DISDORKTION_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
    DISDORKTION_BUILD_ID="${DISDORKTION_REVISION}")
add_executable(disdorktion_middle_measurements tools/MiddleSectionMeasureMain.cpp)
target_link_libraries(disdorktion_middle_measurements PRIVATE disdorktion_harness)
target_compile_definitions(disdorktion_middle_measurements PRIVATE DISDORKTION_GIT_REVISION="${DISDORKTION_REVISION}")
add_executable(disdorktion_middle_listening tools/MiddleSectionListenMain.cpp)
target_link_libraries(disdorktion_middle_listening PRIVATE disdorktion_harness juce::juce_cryptography)
target_compile_definitions(disdorktion_middle_listening PRIVATE DISDORKTION_GIT_REVISION="${DISDORKTION_REVISION}")
target_compile_definitions(disdorktion_wave_folder_measurements PRIVATE DISDORKTION_GIT_REVISION="${DISDORKTION_REVISION}")

if(BUILD_TESTING)
    add_executable(disdorktion_harness_tests
        tests/FullChainHarnessTests.cpp
        tests/MiddleSectionHarnessTests.cpp
        tests/OutputSectionHarnessTests.cpp
        tests/InputSectionHarnessTests.cpp
        tests/HarnessEngineTests.cpp
        tests/CutoffHarnessTests.cpp
        tests/ResonantCombHarnessTests.cpp
        tests/FrequencyDispersionHarnessTests.cpp
        tests/ToneHarnessTests.cpp
        tests/ToneQualificationTests.cpp
        tests/SignalSourceTests.cpp
        tests/SineVoiceTests.cpp
        tests/LoopSourceTests.cpp
        tests/ExperimentRecordTests.cpp
        tests/OfflineRenderTests.cpp)
    target_link_libraries(disdorktion_harness_tests PRIVATE disdorktion_harness Catch2::Catch2WithMain)
    target_compile_definitions(disdorktion_harness_tests PRIVATE DISDORKTION_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    catch_discover_tests(disdorktion_harness_tests TEST_PREFIX "harness::" PROPERTIES TIMEOUT 30)
    add_executable(disdorktion_harness_realtime_tests
        tests/FullChainHarnessRealtimeTests.cpp
        tests/MiddleSectionHarnessRealtimeTests.cpp
        tests/OutputSectionHarnessRealtimeTests.cpp
        tests/InputSectionHarnessRealtimeTests.cpp
        tests/CutoffHarnessRealtimeTests.cpp
        tests/ResonantCombHarnessRealtimeTests.cpp
        tests/FrequencyDispersionHarnessRealtimeTests.cpp
        tests/HarnessRealtimeTests.cpp tests/AllocationTracking.cpp)
    target_link_libraries(disdorktion_harness_realtime_tests PRIVATE disdorktion_harness Catch2::Catch2WithMain)
    catch_discover_tests(disdorktion_harness_realtime_tests TEST_PREFIX "harness-rt::" PROPERTIES TIMEOUT 30)
    if(DISDORKTION_BUILD_AUDITION_APP)
        add_executable(disdorktion_audition_tests
            tests/AudioDeviceControllerTests.cpp tests/AllocationTracking.cpp
            src/audition/AudioDeviceController.cpp)
        target_link_libraries(disdorktion_audition_tests PRIVATE disdorktion_harness
            Catch2::Catch2WithMain juce::juce_audio_utils)
        catch_discover_tests(disdorktion_audition_tests TEST_PREFIX "audition::" PROPERTIES TIMEOUT 30)
    endif()
endif()

if(DISDORKTION_BUILD_AUDITION_APP)
    juce_add_gui_app(DisDorktionAudition PRODUCT_NAME "DisDorktion Audition")
    target_sources(DisDorktionAudition PRIVATE
        src/audition/Main.cpp src/audition/MainComponent.cpp
        src/audition/AudioDeviceController.cpp)
    target_link_libraries(DisDorktionAudition PRIVATE disdorktion_harness juce::juce_audio_utils)
endif()
