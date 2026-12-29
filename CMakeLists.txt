cmake_minimum_required(VERSION 3.16)

project(c_image_effects
    VERSION 0.1.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(image-effects
    src/main.c
    src/image.c
)

target_include_directories(image-effects PRIVATE
    include
    third_party
)

if(NOT MSVC)
    target_compile_options(image-effects PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    target_link_libraries(image-effects PRIVATE m)
endif()
