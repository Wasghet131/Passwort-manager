cmake_minimum_required(VERSION 3.21)
project(PasswortManagerV1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PM_FETCH_DEPS "Fetch dependencies from Git (requires internet)" ON)

include(FetchContent)

if(PM_FETCH_DEPS)
  FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.8
  )
  FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
  )
  FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
  )

  FetchContent_MakeAvailable(imgui glfw nlohmann_json)
else()
  message(FATAL_ERROR "PM_FETCH_DEPS=OFF ist noch nicht unterstützt. Bitte mit PM_FETCH_DEPS=ON konfigurieren.")
endif()

find_package(OpenSSL REQUIRED)

add_library(imgui_lib
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
  ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui_lib PUBLIC
  ${imgui_SOURCE_DIR}
  ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(imgui_lib PUBLIC glfw)

add_executable(passwort_manager
  src/main.cpp
  src/vault.cpp
  src/password_generator.cpp
)

if(WIN32)
  set_target_properties(passwort_manager PROPERTIES OUTPUT_NAME "PasswortManager")
endif()

target_include_directories(passwort_manager PRIVATE src)

target_link_libraries(passwort_manager PRIVATE
  imgui_lib
  OpenSSL::Crypto
  nlohmann_json::nlohmann_json
)
