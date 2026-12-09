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
    src/renderEngine/DrawStage.cpp
    src/renderEngine/RenderStage.cpp
    src/memory/Allocator.cpp
    src/memory/Buffer.cpp
    src/memory/Image.cpp
    src/memory/vk_mem_alloc.cpp
)


function(add_slang_shader_target TARGET)
    cmake_parse_arguments(SHADER "" "" "SOURCES" ${ARGN})

    set(SHADERS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
    set(SHADER_OUTPUT "${CMAKE_CURRENT_SOURCE_DIR}/shaders/slang.spv")
    set(SLANGC_EXECUTABLE "slangc")

    add_custom_command(
        OUTPUT "${SHADER_OUTPUT}"

        COMMAND ${CMAKE_COMMAND} -E make_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders"

        COMMAND "${SLANGC_EXECUTABLE}"
                ${SHADER_SOURCES}
                -target spirv
                -profile spirv_1_4
                -emit-spirv-directly
                -fvk-use-entrypoint-name
                -entry vertMain
                -entry fragMain
                -o "${SHADER_OUTPUT}"

        DEPENDS ${SHADER_SOURCES}
        COMMENT "Compiling Slang shaders"
        VERBATIM
    )

    add_custom_target(${TARGET}
        DEPENDS "${SHADER_OUTPUT}"
    )
endfunction()

set(SHADER_SLANG_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/shader.slang"
)

add_slang_shader_target(Shaders
    SOURCES ${SHADER_SLANG_SOURCES}
)

add_dependencies(FluidSim Shaders)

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