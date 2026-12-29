cmake_minimum_required(VERSION 3.10)
project(seabattle CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(seabattle
    src/main.cpp
    src/Board.cpp
    src/HumanPlayer.cpp
    src/BotPlayer.cpp
    src/NetworkPlayer.cpp
    src/Network.cpp
    src/SaveLoad.cpp
    src/GameManager.cpp
)

if(WIN32)
    target_link_libraries(seabattle ws2_32)
endif()