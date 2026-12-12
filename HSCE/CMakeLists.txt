cmake_minimum_required(VERSION 3.16)
project(HSCE LANGUAGES CXX)


find_package(Python COMPONENTS Interpreter Development REQUIRED)
set(PYBIND11_FINDPYTHON ON)
find_package(pybind11 CONFIG REQUIRED)

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(implot CONFIG REQUIRED)
find_package(Eigen3 CONFIG REQUIRED) 
find_package(implot3d CONFIG REQUIRED)
# find_package(implot3d CONFIG REQUIRED)

file(GLOB_RECURSE CORE_SOURCES "src/*.cpp")
file(GLOB_RECURSE PYTHON_SOURCES "python/*.cpp")

pybind11_add_module(HSCE ${CORE_SOURCES} ${PYTHON_SOURCES})

target_compile_features(HSCE PRIVATE cxx_std_17)
target_include_directories(HSCE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(HSCE PRIVATE
    glfw
    OpenGL::GL
    imgui::imgui
    implot::implot
    Eigen3::Eigen
    implot3d::implot3d
)

if(MSVC)
    target_compile_options(HSCE PRIVATE /W4 /wd4100 /wd4127)
endif()

install(TARGETS HSCE DESTINATION ${Python_SITELIB})