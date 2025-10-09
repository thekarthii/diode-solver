cmake_minimum_required(VERSION 3.10)
project(diode_solver C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -O2)

set(SOURCES
    src/main.c
    src/circuit.c
    src/diode.c
    src/csv_writer.c
)

add_executable(diode_solver ${SOURCES})

target_link_libraries(diode_solver m)

target_include_directories(diode_solver PRIVATE ${CMAKE_SOURCE_DIR}/src)
