cmake_minimum_required(VERSION 3.21)
project(fitness_app CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(FITNESS_BUILD_APP "Build the camera app (needs ONNX Runtime)" ON)
option(FITNESS_BUILD_TESTS "Build the unit tests" ON)

set(opencv_components core imgproc)
if(FITNESS_BUILD_APP)
    list(APPEND opencv_components videoio highgui dnn)
endif()
find_package(OpenCV REQUIRED COMPONENTS ${opencv_components})

# Sanitizers and coverage (GCC/Clang). Set before any target so they apply to everything,
# GoogleTest included - mixing instrumented and plain code gives false reports.
set(FITNESS_SANITIZE "" CACHE STRING "Sanitizers to enable, e.g. address,undefined or thread")
option(FITNESS_COVERAGE "Instrument for code coverage (gcov)" OFF)
if((FITNESS_SANITIZE OR FITNESS_COVERAGE) AND MSVC)
    message(FATAL_ERROR "FITNESS_SANITIZE / FITNESS_COVERAGE are supported with GCC or Clang only")
endif()
if(FITNESS_SANITIZE)
    # -fno-sanitize-recover makes every finding fatal, so the test that triggers it fails.
    add_compile_options(-fsanitize=${FITNESS_SANITIZE} -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=${FITNESS_SANITIZE})
endif()
if(FITNESS_COVERAGE)
    add_compile_options(--coverage -O0)
    add_link_options(--coverage)
endif()

function(fitness_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /WX)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
    endif()
endfunction()

# Copy the DLLs a target links against next to it, so it runs from the build folder.
function(fitness_copy_runtime_dlls target)
    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    $<TARGET_RUNTIME_DLLS:${target}> $<TARGET_FILE_DIR:${target}>
            COMMAND_EXPAND_LISTS)
    endif()
endfunction()

# Core: exercise logic and pipeline primitives. No camera, model or ONNX Runtime needed,
# so it builds and tests anywhere.
add_library(fitness_core STATIC src/exercises.cpp src/rep_engine.cpp)
target_include_directories(fitness_core PUBLIC src)
target_link_libraries(fitness_core PUBLIC ${OpenCV_LIBS})
fitness_warnings(fitness_core)

if(FITNESS_BUILD_APP)
    set(ONNXRUNTIME_DIR "" CACHE PATH "Extracted onnxruntime release folder (contains include/ and lib/)")
    if(NOT ONNXRUNTIME_DIR)
        message(FATAL_ERROR "Pass -DONNXRUNTIME_DIR=<path to onnxruntime release> or use a preset")
    endif()
    find_library(ONNXRUNTIME_LIB onnxruntime PATHS ${ONNXRUNTIME_DIR}/lib NO_DEFAULT_PATH REQUIRED)

    add_executable(fitness_app src/main.cpp src/pose_estimator.cpp)
    target_include_directories(fitness_app SYSTEM PRIVATE ${ONNXRUNTIME_DIR}/include)
    target_link_libraries(fitness_app PRIVATE fitness_core ${ONNXRUNTIME_LIB})
    fitness_warnings(fitness_app)
    fitness_copy_runtime_dlls(fitness_app)

    if(WIN32)
        # Windows ships an old onnxruntime.dll in System32 - copy ours next to the exe so it wins.
        # OpenCV loads its FFmpeg video plugin at runtime, so it isn't a link-time DLL either.
        get_target_property(opencv_dll opencv_world IMPORTED_LOCATION_RELEASE)
        get_filename_component(opencv_bin "${opencv_dll}" DIRECTORY)
        file(GLOB opencv_ffmpeg_dll "${opencv_bin}/opencv_videoio_ffmpeg*_64.dll")
        add_custom_command(TARGET fitness_app POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    ${ONNXRUNTIME_DIR}/lib/onnxruntime.dll ${opencv_ffmpeg_dll} $<TARGET_FILE_DIR:fitness_app>)
    endif()
endif()

if(FITNESS_BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/releases/download/v1.15.2/googletest-1.15.2.tar.gz
        URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
        DOWNLOAD_EXTRACT_TIMESTAMP ON)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)  # match the app's /MD runtime on MSVC
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    add_executable(fitness_tests
        tests/test_geometry.cpp
        tests/test_rep_counter.cpp
        tests/test_rep_engine.cpp
        tests/test_frame_queue.cpp)
    target_link_libraries(fitness_tests PRIVATE fitness_core GTest::gtest_main)
    fitness_warnings(fitness_tests)
    fitness_copy_runtime_dlls(fitness_tests)

    include(GoogleTest)
    gtest_discover_tests(fitness_tests DISCOVERY_MODE PRE_TEST)
endif()
