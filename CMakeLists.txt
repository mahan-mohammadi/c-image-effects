cmake_minimum_required(VERSION 3.16)

project(c_image_effects
    VERSION 1.0.0
    DESCRIPTION "Image processing and artistic post-processing effects written from scratch in C17"
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(FILTER_SOURCES
    src/filters/invert.c
    src/filters/grayscale.c
    src/filters/sepia.c
    src/filters/posterize.c
    src/filters/vignette.c
    src/filters/thermal.c
    src/filters/vaporwave.c
    src/filters/false_color.c
    src/filters/blur.c
    src/filters/sharpen.c
    src/filters/edge_detect.c
    src/filters/emboss.c
    src/filters/pixelate.c
    src/filters/fisheye.c
    src/filters/kaleidoscope.c
    src/filters/heat_haze.c
    src/filters/crt.c
    src/filters/vhs.c
    src/filters/neon.c
    src/filters/bloom.c
    src/filters/glitch.c
    src/filters/oil_paint.c
    src/filters/watercolor.c
    src/filters/impressionism.c
    src/filters/pastel.c
    src/filters/halftone.c
    src/filters/duotone.c
    src/filters/solarize.c
    src/filters/sketch.c
    src/filters/chromatic.c
    src/filters/swirl.c
    src/filters/wave.c
    src/filters/mirror.c
    src/filters/stained_glass.c
    src/filters/mosaic.c
    src/filters/crosshatch.c
    src/filters/pointillism.c
    src/filters/redscale.c
    src/filters/cross_process.c
    src/filters/halation.c
    src/filters/expired_film.c
    src/filters/double_exposure.c
    src/filters/infrared.c
    src/filters/light_leaks.c
    src/filters/ukiyoe.c
    src/filters/linocut.c
    src/filters/lithography.c
    src/filters/stippling.c
    src/filters/risograph.c
    src/filters/mezzotint.c
    src/filters/impasto.c
    src/filters/palette_knife.c
    src/filters/gouache.c
    src/filters/cubism.c
    src/filters/fauvism.c
    src/filters/dry_brush.c
    src/filters/datamosh.c
    src/filters/video_feedback.c
    src/filters/chromatic_dispersion.c
    src/filters/pixel_sort.c
    src/filters/ascii_art.c
    src/filters/dithering.c
    src/filters/databend.c
    src/filters/moire.c
    src/filters/voronoi_stippling.c
    src/filters/reaction_diffusion.c
    src/filters/flow_field.c
    src/filters/voronoi_mosaic.c
    src/filters/fractal_flame.c
    src/filters/contour_field.c
    src/filters/quadtree.c
    src/filters/tilt_shift.c
    src/filters/anamorphic.c
    src/filters/long_exposure.c
    src/filters/prism.c
    src/filters/thin_film.c
    src/filters/cyanotype.c
    src/filters/photogravure.c
    src/filters/diffraction.c
    src/filters/night_vision.c
)

add_executable(image-effects
    src/main.c
    src/image.c
    ${FILTER_SOURCES}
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

find_package(OpenMP)
if(OpenMP_C_FOUND)
    target_link_libraries(image-effects PRIVATE OpenMP::OpenMP_C)
endif()

install(TARGETS image-effects RUNTIME DESTINATION bin)
install(FILES README.md DESTINATION share/doc/c-image-effects)
if(EXISTS "${CMAKE_SOURCE_DIR}/docs/FILTERS.md")
    install(FILES docs/FILTERS.md DESTINATION share/doc/c-image-effects)
endif()

include(InstallRequiredSystemLibraries)
set(CPACK_PACKAGE_NAME "c-image-effects")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
include(CPack)
