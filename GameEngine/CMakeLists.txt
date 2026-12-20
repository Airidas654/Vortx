cmake_minimum_required(VERSION 3.20)
project(GameEngine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(UNIX AND NOT APPLE)
    set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
    set(CMAKE_INSTALL_RPATH "$ORIGIN")
endif()

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif()

find_package(Threads REQUIRED)
find_package(OpenGL REQUIRED)


# GLFW (single shared build)

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)

add_subdirectory(external/glfw)


# GLAD (linked ONLY into the engine, so there is exactly one copy)

add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})
set_target_properties(glad PROPERTIES C_VISIBILITY_PRESET hidden)


# IMGUI (no glad, no glfw link: imgui's GL3 backend has its own loader)

file(GLOB IMGUI_SRC
    external/imgui-docking/*.cpp
    external/imgui-docking/backends/imgui_impl_glfw.cpp
    external/imgui-docking/backends/imgui_impl_opengl3.cpp
    external/imgui-docking/misc/cpp/imgui_stdlib.cpp
)
add_library(imgui STATIC ${IMGUI_SRC})
target_include_directories(imgui PUBLIC
    external/imgui-docking
    external/imgui-docking/backends
    external/glfw/include
)
target_link_libraries(imgui PUBLIC ${CMAKE_DL_LIBS})


# ENGINE (shared library)

file(GLOB_RECURSE SRC_ENGINE CONFIGURE_DEPENDS src/Engine/*.cpp)

add_library(GameEngineLib SHARED ${SRC_ENGINE})

target_compile_definitions(GameEngineLib
    PRIVATE
        ENGINE_BUILD_DLL
    PUBLIC
        GLM_ENABLE_EXPERIMENTAL
        JSON_USE_IMPLICIT_CONVERSIONS=0
        $<$<CONFIG:Debug>:VORTX_DEBUG>
        $<$<BOOL:${WIN32}>:NOMINMAX>
        $<$<BOOL:${WIN32}>:WIN32_LEAN_AND_MEAN>
)

if(MSVC)
    target_compile_options(GameEngineLib PUBLIC /permissive- /utf-8)
    target_compile_options(GameEngineLib PRIVATE /W3)
else()
    target_compile_options(GameEngineLib PRIVATE -Wall -Wextra)
endif()

# Linux exports everything by default, Windows exports nothing.
# Hiding by default makes missing ENGINE_API show up on Linux too.
set_target_properties(GameEngineLib PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

target_include_directories(GameEngineLib PUBLIC
    include/Engine
    external/glfw/include
    external/glad/include
    external/glm
    external/miniaudio
    external/nlohmann
    external/stb_image
    external/stb_truetype
    external/entt
)

target_link_libraries(GameEngineLib
    PUBLIC
        OpenGL::GL
        glfw
        Threads::Threads
        ${CMAKE_DL_LIBS}
    PRIVATE
        glad
)


# EDITOR LIBRARY

file(GLOB_RECURSE SRC_EDITOR CONFIGURE_DEPENDS
    src/Editor/*.cpp
    src/Common/*.cpp
)

add_library(EditorLib STATIC ${SRC_EDITOR})

target_include_directories(EditorLib PUBLIC
    include/Engine
    include/Editor
    external/nlohmann
    external/glfw/include
)

target_link_libraries(EditorLib PUBLIC
    GameEngineLib
    imgui
    glfw
    OpenGL::GL
    Threads::Threads
    ${CMAKE_DL_LIBS}
)

if(WIN32)
    target_link_libraries(EditorLib PUBLIC opengl32)
endif()


# EDITOR EXECUTABLE

add_executable(Editor src/Main/main.cpp)
file(GLOB_RECURSE SRC_EDITOR_EXE CONFIGURE_DEPENDS src/Executable/*.cpp)
target_sources(Editor PRIVATE ${SRC_EDITOR_EXE})

target_link_libraries(Editor PRIVATE EditorLib)

if(MSVC)
    target_link_options(Editor PRIVATE
        $<$<NOT:$<CONFIG:Debug>>:/SUBSYSTEM:WINDOWS>
        $<$<NOT:$<CONFIG:Debug>>:/ENTRY:mainCRTStartup>)
    set_target_properties(Editor PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Editor>") 
endif()

set(SDK_DIR $<TARGET_FILE_DIR:Editor>/EngineSDK)
add_custom_command(TARGET Editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/include/Engine ${SDK_DIR}/include/Engine
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/external/glm ${SDK_DIR}/external/glm
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/external/entt ${SDK_DIR}/external/entt
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/external/nlohmann ${SDK_DIR}/external/nlohmann
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/Assets $<TARGET_FILE_DIR:Editor>/Assets
)

if(WIN32)
    add_custom_command(TARGET Editor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/CMake $<TARGET_FILE_DIR:Editor>/CMake
    )
endif()


# TESTS

option(ENABLE_TESTS "Build unit tests" ON)
if(ENABLE_TESTS)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    add_subdirectory(external/googletest)
    enable_testing()

    file(GLOB_RECURSE TEST_SRC CONFIGURE_DEPENDS tests/*.cpp)
    add_executable(UnitTests ${TEST_SRC})
    target_include_directories(UnitTests PRIVATE tests)
    if(MSVC)
        target_compile_options(UnitTests PRIVATE /EHsc /bigobj)
    endif()
    target_link_libraries(UnitTests PRIVATE EditorLib GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(UnitTests)
endif()