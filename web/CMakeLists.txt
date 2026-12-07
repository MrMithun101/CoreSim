cmake_minimum_required(VERSION 3.25)
project(CoreSimBrowser LANGUAGES CXX)
if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "Configure with emcmake cmake -S web -B build-web")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(FetchContent)
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_LIBRARY OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glm
    URL https://github.com/g-truc/glm/archive/0af55ccecd98d4e5a8d1fad7de25ba429d60e863.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(glm)
set(CORE ${CMAKE_CURRENT_SOURCE_DIR}/../src)
# Deliberately small target: the actual game and CPU physics, without the native
# application, GPU backends, ImGui, GLFW, or desktop OpenGL renderer.
add_executable(coresim browser.cpp
    ${CORE}/studio/BuildBreak.cpp
    ${CORE}/scene/World.cpp ${CORE}/scene/Transform.cpp
    ${CORE}/physics/RigidBody.cpp ${CORE}/physics/Collider.cpp
    ${CORE}/physics/PhysicsSystem.cpp ${CORE}/physics/Integration.cpp
    ${CORE}/physics/AngularDynamics.cpp ${CORE}/physics/Contact.cpp
    ${CORE}/physics/BoxContact.cpp ${CORE}/physics/CollisionSystem.cpp
    ${CORE}/physics/SpatialHash.cpp ${CORE}/core/Profiler.cpp
    ${CORE}/jobs/JobSystem.cpp)
target_include_directories(coresim PRIVATE ../include)
target_link_libraries(coresim PRIVATE glm::glm)
target_compile_options(coresim PRIVATE -Wall -Wextra -fexceptions)
target_link_options(coresim PRIVATE --bind --no-entry -fexceptions
    -sMODULARIZE=1 -sEXPORT_ES6=1 -sENVIRONMENT=web,node
    -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=268435456)
set_target_properties(coresim PROPERTIES SUFFIX ".mjs")
foreach(asset index.html app.mjs style.css vercel.json)
    configure_file(${asset} ${asset} COPYONLY)
endforeach()

# The same state-machine tests also run natively through the root CMake project.
get_target_property(rule_sources coresim SOURCES)
list(REMOVE_ITEM rule_sources browser.cpp)
add_executable(coresim_core_rules ../tests/ProtectCoreTests.cpp ${rule_sources})
target_include_directories(coresim_core_rules PRIVATE ../include)
target_link_libraries(coresim_core_rules PRIVATE glm::glm)
target_compile_options(coresim_core_rules PRIVATE -fexceptions)
target_link_options(coresim_core_rules PRIVATE -fexceptions -sENVIRONMENT=node)
set_target_properties(coresim_core_rules PROPERTIES SUFFIX ".cjs")
