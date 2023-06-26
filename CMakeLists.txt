cmake_minimum_required(VERSION 3.26)

project(
    MoviesLibrary
    VERSION 0.1
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)

find_package(Boost REQUIRED COMPONENTS system)

set(CROW_ENABLE_SSL ON)
find_package(Crow REQUIRED)

find_package(mongocxx REQUIRED)
find_package(bsoncxx REQUIRED)
include_directories(${LIBMONGOCXX_INCLUDE_DIR})
include_directories(${LIBBSONCXX_INCLUDE_DIR})


add_executable(MoviesLibrary movies_library.cpp)


if (MSVC)
    target_compile_options(MoviesLibrary PRIVATE /W4)
else()
    target_compile_options(MoviesLibrary PRIVATE -Wall -Wextra -Wunused -Wpedantic)
endif()

target_include_directories(MoviesLibrary PRIVATE
    ${Boost_INCLUDE_DIRS}
    ${mongocxx_INCLUDE_DIRS}
)

target_link_libraries(
    MoviesLibrary
    PRIVATE
    ${Boost_LIBRARIES}
    Crow::Crow
    mongo::bsoncxx_shared
    mongo::mongocxx_shared
)

