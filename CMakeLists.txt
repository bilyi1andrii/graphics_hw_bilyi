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
        Graphics/Model.cpp
        Graphics/MotionObj.cpp
        Graphics/Mesh.cpp
        Graphics/GameObject.cpp
        Graphics/Color.cpp
        Graphics/Texture.cpp
        Graphics/GeometrySystem.h
        Graphics/GeometrySystem.cpp
        Graphics/ProceduralMesh.cpp
        Graphics/Light.h
        Graphics/Light.cpp
)

# DirectXTK Setup
set(DIRECTXTK_ROOT "${CMAKE_SOURCE_DIR}/external/DirectXTK")
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
        "${DIRECTXTK_ROOT}/include"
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

set(DXTK_LIB "${DIRECTXTK_ROOT}/lib/${DXTK_ARCH}/${DXTK_CFG}/DirectXTK.lib")

# Assimp Setup
set(ASSIMP_ROOT "${CMAKE_CURRENT_LIST_DIR}/external/assimp")

add_library(assimp::assimp SHARED IMPORTED)

set_target_properties(assimp::assimp PROPERTIES
        IMPORTED_IMPLIB "${ASSIMP_ROOT}/lib/x64/assimp-vc143-mt.lib"
        IMPORTED_LOCATION "${ASSIMP_ROOT}/bin/x64/assimp-vc143-mt.dll"
        INTERFACE_INCLUDE_DIRECTORIES "${ASSIMP_ROOT}/include"
)

target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
        d3d11
        dxgi
        "${DXTK_LIB}"
        D3DCompiler
        assimp::assimp
)

add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:assimp::assimp>"
        "$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>"
)

set(SHADER_VS_SOURCE ${CMAKE_SOURCE_DIR}/Shaders/vertexshader.hlsl)
set(SHADER_VS_OUTPUT ${CMAKE_SOURCE_DIR}/Shaders/shader_vs.cso)

set(SHADER_VS2_SOURCE ${CMAKE_SOURCE_DIR}/Shaders/vertexshader_not_instanced.hlsl)
set(SHADER_VS2_OUTPUT ${CMAKE_SOURCE_DIR}/Shaders/shader_vs_not_instanced.cso)

set(SHADER_PS_SOURCE ${CMAKE_SOURCE_DIR}/Shaders/pixelshader.hlsl)
set(SHADER_PS_OUTPUT ${CMAKE_SOURCE_DIR}/Shaders/shader_ps.cso)

set(SHADER_PS2_SOURCE ${CMAKE_SOURCE_DIR}/Shaders/pixelshader_nolight.hlsl)
set(SHADER_PS2_OUTPUT ${CMAKE_SOURCE_DIR}/Shaders/shader_ps_nolight.cso)




add_custom_command(
        OUTPUT ${SHADER_VS_OUTPUT}
        COMMAND fxc.exe /T vs_5_0 /E main /Fo ${SHADER_VS_OUTPUT} ${SHADER_VS_SOURCE}
        DEPENDS ${SHADER_VS_SOURCE}
        COMMENT "Compiling vertex shader"
)

add_custom_command(
        OUTPUT ${SHADER_VS2_OUTPUT}
        COMMAND fxc.exe /T vs_5_0 /E main /Fo ${SHADER_VS2_OUTPUT} ${SHADER_VS2_SOURCE}
        DEPENDS ${SHADER_VS2_SOURCE}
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
        COMMENT "Compiling pixel shader"
)

add_custom_target(compile_shaders ALL DEPENDS ${SHADER_PS_OUTPUT}
        ${SHADER_VS_OUTPUT}
        ${SHADER_PS2_OUTPUT}
        ${SHADER_VS2_OUTPUT}
)


add_dependencies(${CMAKE_PROJECT_NAME} compile_shaders)
