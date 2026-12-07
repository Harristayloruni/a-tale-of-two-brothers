# =============================================================================
#  A Tale of Two Brothers - Group O
#  Build script. Structure follows the SET09121 labs:
#    - Lab 1  "Build Setup"        : SFML as a git submodule, add_subdirectory
#    - Lab 4  "Tile Engine 2"      : tile_level library (add_library STATIC)
#    - Lab 5  "PacMan 1"           : engine library
#    - Lab 6  "Physics"            : Box2D as a git submodule
#    - Tip    "Runtime Resources"  : copy resources next to the .exe
#    - Tip    "CMake Tips"         : one place to link dependencies
#    - Lab 10 "Deploying"          : CPack / NSIS single-file installer
# =============================================================================
# Box2D v3.1.1 needs CMake 3.22 or newer.
cmake_minimum_required(VERSION 3.22)
project(tale_of_two_brothers VERSION 0.2.0 LANGUAGES C CXX)

# Require modern C++ (Lab 1 uses 14; we use 17 for std::filesystem / std::optional)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#### Setup Directories (Lab 1) ####
set(OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIRECTORY})

#### Add External Dependencies ####
# Build SFML statically so the game .exe does not need SFML DLLs.
# This makes the installer requirement ("must install any and all
# dependencies")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory("lib/SFML")            # SFML 2.6.2

set(BOX2D_SAMPLES OFF CACHE BOOL "" FORCE)
set(BOX2D_UNIT_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("lib/box2d")           # Box2D v3.1.1

# MinGW: link the C++ runtime statically so no libstdc++/libgcc DLLs are needed.
if(MINGW)
  set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -static-libgcc -static-libstdc++ -static")
endif()

#### Tile level library (Lab 4 - Tile Engine 2) ####
add_library(tile_level STATIC tile_level_loader/level_system.cpp)
target_include_directories(tile_level PUBLIC tile_level_loader)
target_link_libraries(tile_level PUBLIC sfml-graphics)

#### Engine library (Lab 5 - PacMan 1, extended in Labs 6-9) ####
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS engine/*.cpp engine/*.hpp)
add_library(engine STATIC ${ENGINE_SOURCES})
target_include_directories(engine PUBLIC engine engine/components engine/ai)
target_link_libraries(engine PUBLIC tile_level sfml-graphics sfml-window sfml-system sfml-audio box2d)

#### The game ####
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS game/*.cpp game/*.hpp)
add_executable(tale_of_two_brothers ${GAME_SOURCES})
target_include_directories(tale_of_two_brothers PRIVATE game)
target_link_libraries(tale_of_two_brothers PRIVATE engine)
if(WIN32)
  target_link_libraries(tale_of_two_brothers PRIVATE sfml-main)
endif()

# Visual Studio: run from the build folder so relative paths work
# (Tip: "Runtime Resources" - Method 2)
set_target_properties(tale_of_two_brothers PROPERTIES
  VS_DEBUGGER_WORKING_DIRECTORY $<TARGET_FILE_DIR:tale_of_two_brothers>)

#### Copy runtime resources next to the .exe (Tip: "Runtime Resources") ####
# The tip copies to ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$<CONFIGURATION>/res.
# That path is only right for multi-config generators (Visual Studio). The GDD
# says we compile with MinGW (single-config), so we copy to wherever the .exe
# actually ends up instead - this works for every generator.
add_custom_command(TARGET tale_of_two_brothers POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
          "${PROJECT_SOURCE_DIR}/resources"
          "$<TARGET_FILE_DIR:tale_of_two_brothers>/resources")

# SFML-audio on Windows loads OpenAL from openal32.dll, shipped inside SFML.
if(WIN32)
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(OPENAL_DLL "${PROJECT_SOURCE_DIR}/lib/SFML/extlibs/bin/x64/openal32.dll")
  else()
    set(OPENAL_DLL "${PROJECT_SOURCE_DIR}/lib/SFML/extlibs/bin/x86/openal32.dll")
  endif()
  add_custom_command(TARGET tale_of_two_brothers POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${OPENAL_DLL}"
            "$<TARGET_FILE_DIR:tale_of_two_brothers>")
endif()

#### Tests (Software Engineering Methods & Testing) ####
option(TTB_BUILD_TESTS "Build the engine unit tests" ON)
if(TTB_BUILD_TESTS)
  enable_testing()
  add_executable(engine_tests tests/engine_tests.cpp)
  target_link_libraries(engine_tests PRIVATE engine)
  add_test(NAME engine_tests COMMAND engine_tests
           WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}/tests")
endif()

#### Installer (Lab 10 - Deploying & Installers, CPack + NSIS) ####
# Run:  cmake --build build --config Release  then  cpack -C Release
# from the build folder. NSIS must be installed (https://nsis.sourceforge.io).
# Everything the player needs is in the "game" component. SFML and Box2D come
# in through add_subdirectory, so their own install() rules (headers, .a
# libraries, CMake files, docs) would be packaged too.
# CPACK_INSTALL_CMAKE_PROJECTS = build folder; project; component; folder in
# the package - i.e. "package only the game component".
install(TARGETS tale_of_two_brothers RUNTIME DESTINATION . COMPONENT game)
install(DIRECTORY resources DESTINATION . COMPONENT game)
if(WIN32)
  install(FILES "${OPENAL_DLL}" DESTINATION . COMPONENT game)
endif()
set(CPACK_INSTALL_CMAKE_PROJECTS "${CMAKE_BINARY_DIR};${PROJECT_NAME};game;/")

set(CPACK_PACKAGE_NAME "A Tale of Two Brothers")
set(CPACK_PACKAGE_VENDOR "Group O")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A 2D top-down dungeon crawler")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_INSTALL_DIRECTORY "A Tale of Two Brothers")
set(CPACK_PACKAGE_EXECUTABLES "tale_of_two_brothers" "A Tale of Two Brothers")
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE.txt")
if(WIN32)
  set(CPACK_GENERATOR "NSIS")
  set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
  set(CPACK_NSIS_DISPLAY_NAME "A Tale of Two Brothers")
  set(CPACK_NSIS_PACKAGE_NAME "A Tale of Two Brothers")
  set(CPACK_NSIS_EXECUTABLES_DIRECTORY ".")
  set(CPACK_NSIS_MUI_FINISHPAGE_RUN "tale_of_two_brothers.exe")
else()
  set(CPACK_GENERATOR "TGZ")
endif()
include(CPack)

