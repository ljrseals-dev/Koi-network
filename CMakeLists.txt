cmake_minimum_required(VERSION 3.16)
project(koi_network LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Prefer static Boost if available; otherwise shared is fine
find_package(Boost 1.74 REQUIRED COMPONENTS system)

add_executable(koi_server
    src/main.cpp
    src/TcpListener.cpp
    src/DualNetworkManager.cpp
)

target_include_directories(koi_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(koi_server PRIVATE
    Boost::system
    pthread
)

# Optional install rule
install(TARGETS koi_server RUNTIME DESTINATION bin)
