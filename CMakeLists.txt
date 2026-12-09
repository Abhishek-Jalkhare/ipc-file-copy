cmake_minimum_required(VERSION 4.3)
project(Copy_Tool_IPC)

set(CMAKE_CXX_STANDARD 20)

find_package(boost_interprocess CONFIG REQUIRED)
find_package(Boost REQUIRED COMPONENTS program_options)
add_executable(Copy_Tool_IPC main.cpp
        Copy_Tool_IPC.h
        src/writer.cpp
        src/reader.cpp
        src/utils.cpp
        src/shared_mem.cpp
        src/parser.cpp
        src/validator.cpp)
target_link_libraries(Copy_Tool_IPC PRIVATE Boost::interprocess Boost::program_options)
