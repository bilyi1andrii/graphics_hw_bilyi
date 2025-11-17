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
        Graphics/LightManager.h
        Graphics/LightManager.cpp
        Graphics/ImGui/imgui.cpp

        Graphics/ImGui/imgui_draw.cpp
        Graphics/ImGui/imgui_impl_dx11.cpp
        Graphics/ImGui/imgui_impl_win32.cpp
        Graphics/ImGui/imgui_tables.cpp
        Graphics/ImGui/imgui_widgets.cpp
        Graphics/ShadowMap.h
        Graphics/ShadowMap.cpp
        Graphics/SkyBox.h
        Graphics/SkyBox.cpp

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

set(SHADER_DIR "${CMAKE_SOURCE_DIR}/Shaders")
set(FXC_EXECUTABLE "fxc.exe")

file(GLOB VS_SHADERS CONFIGURE_DEPENDS "${SHADER_DIR}/vs_*.hlsl")
file(GLOB PS_SHADERS CONFIGURE_DEPENDS "${SHADER_DIR}/ps_*.hlsl")

set(ALL_SHADERS ${VS_SHADERS} ${PS_SHADERS})
set(COMPILED_CSOS)

set(SHADER_BIN_DIR "${CMAKE_SOURCE_DIR}/shaders_bin")
file(MAKE_DIRECTORY "${SHADER_BIN_DIR}")

foreach(SHADER ${ALL_SHADERS})
    get_filename_component(NAME_WE "${SHADER}" NAME_WE)
    set(OUT_CSO "${SHADER_BIN_DIR}/${NAME_WE}.cso")

    if(NAME_WE MATCHES "^vs_")
        set(PROFILE "vs_5_0")
    elseif(NAME_WE MATCHES "^ps_")
        set(PROFILE "ps_5_0")
    else()
        message(FATAL_ERROR "Unknown shader type (expected vs_/ps_ prefix): ${SHADER}")
    endif()

    add_custom_command(
            OUTPUT "${OUT_CSO}"
            COMMAND "${FXC_EXECUTABLE}" /T ${PROFILE} /E main ${SHADER_FLAGS} /Fo "${OUT_CSO}" "${SHADER}"
            DEPENDS "${SHADER}"
            COMMENT "Compiling ${PROFILE}: ${NAME_WE}.hlsl"
            VERBATIM
    )

    list(APPEND COMPILED_CSOS "${OUT_CSO}")
endforeach()

add_custom_target(compile_shaders ALL DEPENDS ${COMPILED_CSOS})

add_dependencies(${CMAKE_PROJECT_NAME} compile_shaders)
