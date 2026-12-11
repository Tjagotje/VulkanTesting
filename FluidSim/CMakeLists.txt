cmake_minimum_required(VERSION 3.20)
project(FluidSim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

include(FetchContent)

# set(FETCHCONTENT_QUIET OFF)
FetchContent_Declare(
    vk_bootstrap
    URL https://github.com/charles-lunarg/vk-bootstrap/archive/refs/tags/v1.3.295.tar.gz  # use your tag
)
FetchContent_MakeAvailable(vk_bootstrap)

find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
find_package(Vulkan REQUIRED)

add_executable(FluidSim
    src/Main.cpp
    src/app/App.cpp
    src/vulkanEngine/VulkanEngine.cpp
    src/renderEngine/RenderEngine.cpp
    src/renderEngine/RenderStage.cpp
    src/renderEngine/graphics/DrawStage.cpp
    src/renderEngine/compute/SimulateStage.cpp
    src/renderEngine/compute/CellSortStage.cpp
    src/memory/Allocator.cpp
    src/memory/Buffer.cpp
    src/memory/Image.cpp
    src/memory/vk_mem_alloc.cpp
)


function(add_slang_shader_target TARGET)
    cmake_parse_arguments(SHADER
        ""                                  # options
        "PROFILE"                           # single-value args
        "SOURCES;ENTRIES;FLAGS"             # multi-value args
        ${ARGN})

    if(NOT SHADER_SOURCES)
        message(FATAL_ERROR "add_slang_shader_target(${TARGET}): SOURCES is required")
    endif()
    if(NOT SHADER_PROFILE)
        set(SHADER_PROFILE spirv_1_4)
    endif()

    find_program(SLANGC_EXECUTABLE slangc REQUIRED)

    # Build "-entry a -entry b ..." from the list
    set(ENTRY_ARGS "")
    foreach(entry IN LISTS SHADER_ENTRIES)
        list(APPEND ENTRY_ARGS -entry ${entry})
    endforeach()

    set(ALL_OUTPUTS "")
    foreach(src IN LISTS SHADER_SOURCES)
        get_filename_component(src_abs  "${src}" ABSOLUTE)
        get_filename_component(src_dir  "${src_abs}" DIRECTORY)
        get_filename_component(src_name "${src_abs}" NAME_WE)

        set(out "${src_dir}/${src_name}.spv")   # same folder as the input

        add_custom_command(
            OUTPUT "${out}"
            COMMAND "${SLANGC_EXECUTABLE}"
                    "${src_abs}"
                    -target spirv
                    -profile ${SHADER_PROFILE}
                    -emit-spirv-directly
                    -fvk-use-entrypoint-name
                    ${ENTRY_ARGS}
                    ${SHADER_FLAGS}
                    -o "${out}"
            DEPENDS "${src_abs}"
            COMMENT "Slang: ${src_name}.slang -> ${src_name}.spv"
            VERBATIM
        )
        list(APPEND ALL_OUTPUTS "${out}")
    endforeach()

    add_custom_target(${TARGET} DEPENDS ${ALL_OUTPUTS})
endfunction()

add_slang_shader_target(SphereShader
    SOURCES src/shaders/sphereShader.slang
    ENTRIES vertMain fragMain
    FLAGS -matrix-layout-column-major
)
add_dependencies(FluidSim SphereShader)

add_slang_shader_target(ComputeShader
    SOURCES src/shaders/computeShader.slang
    ENTRIES computePos computeAcc
    FLAGS -matrix-layout-column-major
)
add_dependencies(FluidSim ComputeShader)

add_slang_shader_target(cellSortShader
    SOURCES src/shaders/cellSortShader.slang
    ENTRIES buildHistogram computeOffsets scatter permute
    FLAGS -matrix-layout-column-major
)
add_dependencies(FluidSim cellSortShader)

target_include_directories(FluidSim PRIVATE src)

target_link_libraries(FluidSim PRIVATE
    Vulkan::Vulkan
    vk-bootstrap::vk-bootstrap
    glfw
    glm::glm
)

target_precompile_headers(FluidSim PRIVATE
    <vulkan/vulkan_core.h>
    <vulkan/vulkan.hpp>
    <vulkan/vulkan_raii.hpp>
    <glm/glm.hpp>
    <GLFW/glfw3.h>
)

target_compile_definitions(FluidSim PRIVATE
    VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
)