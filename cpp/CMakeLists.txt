cmake_minimum_required(VERSION 3.20)
project(fitness_app CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenCV REQUIRED COMPONENTS core imgproc videoio highgui dnn)

set(ONNXRUNTIME_DIR "" CACHE PATH "Extracted onnxruntime release folder (contains include/ and lib/)")
if(NOT ONNXRUNTIME_DIR)
    message(FATAL_ERROR "Pass -DONNXRUNTIME_DIR=<path to onnxruntime release>")
endif()
find_library(ONNXRUNTIME_LIB onnxruntime PATHS ${ONNXRUNTIME_DIR}/lib NO_DEFAULT_PATH REQUIRED)

add_executable(fitness_app src/main.cpp src/pose_estimator.cpp)
target_include_directories(fitness_app PRIVATE ${ONNXRUNTIME_DIR}/include)
target_link_libraries(fitness_app PRIVATE ${OpenCV_LIBS} ${ONNXRUNTIME_LIB})

if(MSVC)
    target_compile_options(fitness_app PRIVATE /W4 /permissive-)
else()
    target_compile_options(fitness_app PRIVATE -Wall -Wextra)
endif()

# Windows ships an old onnxruntime.dll in System32 - copy ours next to the exe so it wins.
if(WIN32)
    add_custom_command(TARGET fitness_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${ONNXRUNTIME_DIR}/lib/onnxruntime.dll $<TARGET_FILE_DIR:fitness_app>)
endif()
