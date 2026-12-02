cmake_minimum_required(VERSION 3.16)
project(vision_gm LANGUAGES CXX)

set(CMAKE_PREFIX_PATH "C:/Qt/6.12.0/msvc2022_64")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

option(USE_CUDA "Enable OpenCV CUDA acceleration for the per-pixel pipeline" OFF)
option(USE_AVX2 "Enable AVX2 optimized codegen" ON)

if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "32-bit (x86) build detected, but OpenCV libs are x64.")
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(OpenCV_DIR "C:/Users/Admin/Downloads/opencv/build" CACHE PATH "OpenCV package directory")

set(OpenCV_REQUIRED_COMPONENTS core imgproc imgcodecs)
if(USE_CUDA)
    list(APPEND OpenCV_REQUIRED_COMPONENTS cudaimgproc cudafilters cudawarping cudaarithm)
endif()

find_package(OpenCV REQUIRED COMPONENTS ${OpenCV_REQUIRED_COMPONENTS})

set(Qt6_DIR "C:/Qt/6.12.0/msvc2022_64/lib/cmake/Qt6" CACHE PATH "Qt6 cmake config directory" FORCE)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

add_executable(geometric_gui
    src/main1.cpp
    src/canvas.cpp
    include/canvas.hpp
    src/MainWindow.cpp
    include/MainWindow.hpp
    src/PatternMatchController.cpp
    include/PatternMatchController.hpp
    src/GeometricEngine1.cpp
    include/GeometricEngine1.hpp
)

target_include_directories(geometric_gui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${OpenCV_INCLUDE_DIRS})
target_link_libraries(geometric_gui PRIVATE ${OpenCV_LIBS} Qt6::Widgets)

if(USE_CUDA)
    target_compile_definitions(geometric_gui PRIVATE USE_CUDA)
endif()

if(USE_AVX2)
    target_compile_options(geometric_gui PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/arch:AVX2>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-mavx2;-O3;-march=native;-ffast-math>)
else()
    target_compile_options(geometric_gui PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/arch:SSE2>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-O2>)
endif()

target_compile_options(geometric_gui PRIVATE
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Release>>:/O2;/Oi;/Ot;/fp:fast;/GL;/GS->)

find_package(OpenMP QUIET)
if(OpenMP_CXX_FOUND)
    target_link_libraries(geometric_gui PRIVATE OpenMP::OpenMP_CXX)
else()
    execute_process(COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=libgomp.a
        OUTPUT_VARIABLE _GOMP_LIB OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(EXISTS "${_GOMP_LIB}")
        target_compile_options(geometric_gui PRIVATE -fopenmp)
        target_link_options(geometric_gui PRIVATE -fopenmp)
    endif()
endif()