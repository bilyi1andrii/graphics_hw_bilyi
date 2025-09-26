cmake_minimum_required(VERSION 4.0)
project(my_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

add_definitions(-DUNICODE -D_UNICODE)

add_executable(${CMAKE_PROJECT_NAME} WIN32 main.cpp
        Helpers/StringConverter.cpp
        Helpers/ErrorLogger.cpp
        Engine/RenderWindow.cpp
        Engine/Engine.cpp
        Keyboard/KeyboardEvent.cpp
        Keyboard/KeyboardClass.cpp
        Mouse/MouseClass.cpp
        Mouse/MouseEvent.cpp
        Graphics/Graphics.cpp
        Graphics/AdapterReader.cpp
        Graphics/Shaders.cpp
        Graphics/Camera.cpp
        Helpers/Timer.cpp
        Graphics/Model.h
        Graphics/Model.cpp
)


set(DIRECTXTK_ROOT "${CMAKE_SOURCE_DIR}/external/DirectXTK")
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
        "${DIRECTXTK_ROOT}/Includes"
        "${CMAKE_SOURCE_DIR}/Graphics"
        "${CMAKE_SOURCE_DIR}/Keyboard"
        "${CMAKE_SOURCE_DIR}/Mouse"
        "${CMAKE_SOURCE_DIR}/Helpers"
        "${CMAKE_SOURCE_DIR}/Engine"
)

if (CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(DXTK_ARCH "x64")
else ()
    set(DXTK_ARCH "Win32")
endif ()

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif ()
set(DXTK_CFG "${CMAKE_BUILD_TYPE}")

set(DXTK_LIB "${DIRECTXTK_ROOT}/Libs/${DXTK_ARCH}/${DXTK_CFG}/DirectXTK.lib")

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
        d3d11
        dxgi
        "${DXTK_LIB}"
        D3DCompiler
)

set(SHADER_VS_SOURCE ${CMAKE_SOURCE_DIR}/Resources/vertexshader.hlsl)
set(SHADER_VS_OUTPUT ${CMAKE_SOURCE_DIR}/Resources/shader_vs.cso)

set(SHADER_PS_SOURCE ${CMAKE_SOURCE_DIR}/Resources/pixelshader.hlsl)
set(SHADER_PS_OUTPUT ${CMAKE_SOURCE_DIR}/Resources/shader_ps.cso)

set(SHADER_PS2_SOURCE ${CMAKE_SOURCE_DIR}/Resources/pixelshader2.hlsl)
set(SHADER_PS2_OUTPUT ${CMAKE_SOURCE_DIR}/Resources/shader_ps2.cso)


add_custom_command(
        OUTPUT ${SHADER_VS_OUTPUT}
        COMMAND fxc.exe /T vs_5_0 /E main /Fo ${SHADER_VS_OUTPUT} ${SHADER_VS_SOURCE}
        DEPENDS ${SHADER_VS_SOURCE}
        COMMENT "Compiling vertex shader"
)

add_custom_command(
        OUTPUT ${SHADER_PS_OUTPUT}
        COMMAND fxc.exe /T ps_5_0 /E main /Fo ${SHADER_PS_OUTPUT} ${SHADER_PS_SOURCE}
        DEPENDS ${SHADER_PS_SOURCE}
        COMMENT "Compiling pixel shader"
)

add_custom_command(
        OUTPUT ${SHADER_PS2_OUTPUT}
        COMMAND fxc.exe /T ps_5_0 /E main /Fo ${SHADER_PS2_OUTPUT} ${SHADER_PS2_SOURCE}
        DEPENDS ${SHADER_PS2_SOURCE}
        COMMENT "Compiling pixel shader2"
)

add_custom_target(compile_shaders ALL DEPENDS ${SHADER_PS_OUTPUT}
        ${SHADER_VS_OUTPUT}
        ${SHADER_PS2_OUTPUT})


add_dependencies(${CMAKE_PROJECT_NAME} compile_shaders)
