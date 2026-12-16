cmake_minimum_required(VERSION 3.20)
project(libbitcoin-system C CXX)

option(BC_INSTALL_HEADERS "Install header files" ON)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

find_path(BC_DEPS_INCLUDE_DIR secp256k1_recovery.h REQUIRED)

file(GLOB_RECURSE BC_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")

add_library(libbitcoin-system STATIC ${BC_SOURCES})

set_target_properties(libbitcoin-system PROPERTIES OUTPUT_NAME libbitcoin-system)

target_include_directories(libbitcoin-system PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${BC_DEPS_INCLUDE_DIR}")

target_compile_definitions(libbitcoin-system PRIVATE
    BC_STATIC
    BOOST_ALL_NO_LIB
    BOOST_BIND_GLOBAL_PLACEHOLDERS
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _WIN32_WINNT=0x0601)

if(MSVC)
    target_compile_options(libbitcoin-system PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus /bigobj /EHsc>
        /W1)
endif()

install(TARGETS libbitcoin-system ARCHIVE DESTINATION lib)

if(BC_INSTALL_HEADERS)
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/" DESTINATION include)
endif()
