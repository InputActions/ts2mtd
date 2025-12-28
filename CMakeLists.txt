cmake_minimum_required(VERSION 3.16.0)

project(ts2mtd)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose Release or Debug" FORCE)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O2 -DQT_NO_DEBUG_OUTPUT")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Bsymbolic-functions -Wall -Wextra -Wpedantic -Wno-unused-parameter -Wno-missing-field-initializers -Wno-switch")

find_package(ECM REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${ECM_MODULE_PATH} ${ECM_KDE_MODULE_DIR})

include(KDEInstallDirs)
include(KDECMakeSettings)

find_package(CLI11 CONFIG REQUIRED)
find_package(Qt6 CONFIG REQUIRED COMPONENTS
    Core
    HttpServer
    WebSockets
)

add_executable(ts2mtd
    src/main.cpp
    src/resources.qrc
    src/VirtualMultiTouchDevice.cpp
    src/WebsiteHttpServer.cpp
    src/WebSocketServer.cpp
)
target_link_libraries(ts2mtd PRIVATE
    CLI11::CLI11
    Qt6::Core
    Qt6::HttpServer
    Qt6::WebSockets
)
install(TARGETS ts2mtd)