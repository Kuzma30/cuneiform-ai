# rdoc: page images in (BMP, PNM, JBIG2, PNG, JPEG, TIFF, scanned PDF),
# documents out (searchable PDF, DOCX, LaTeX). zlib is needed; libpng,
# libjpeg and libtiff add their formats when they are found, and openjpeg
# the JPEG 2000 images in PDF files.
find_package(ZLIB REQUIRED)
find_package(PNG)
find_package(JPEG)
find_package(TIFF)
# openjpeg's own CMake files name its tools, which distributions often
# leave out: pkg-config, else the header and the library
find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND AND NOT CMAKE_CROSSCOMPILING)	# (it knows the host's libraries)
    pkg_check_modules(OPENJP2 QUIET libopenjp2)
endif()
if(NOT OPENJP2_FOUND)
    find_path(OPENJP2_INCLUDE_DIRS openjpeg.h
        PATH_SUFFIXES openjpeg-2.5 openjpeg-2.4 openjpeg-2.3)
    find_library(OPENJP2_LINK_LIBRARIES openjp2)
    if(OPENJP2_INCLUDE_DIRS AND OPENJP2_LINK_LIBRARIES)
        set(OPENJP2_FOUND TRUE)
    endif()
endif()

add_library(rdoc ${LIBTYPE}
src/binarize.cpp
src/cells_write.cpp
src/docx_write.cpp
src/geometry.cpp
src/image.cpp
src/jbig2.cpp
src/latex_write.cpp
src/pdf_pymupdf.cpp
src/photo.cpp
src/pdf_read.cpp
src/pdf_write.cpp
src/readers.cpp
src/text_write.cpp
src/tsv_write.cpp
)
set_property(TARGET rdoc PROPERTY COMPILE_DEFINITIONS __RDOC__)
target_include_directories(rdoc PRIVATE src)
target_link_libraries(rdoc ZLIB::ZLIB)

set(rdoc_formats "bmp pnm jbig2 pdf")
if(PNG_FOUND)
    target_compile_definitions(rdoc PRIVATE RDOC_HAVE_PNG)
    target_link_libraries(rdoc PNG::PNG)
    set(rdoc_formats "${rdoc_formats} png")
endif()
if(JPEG_FOUND)
    target_compile_definitions(rdoc PRIVATE RDOC_HAVE_JPEG)
    target_link_libraries(rdoc JPEG::JPEG)
    set(rdoc_formats "${rdoc_formats} jpeg")
endif()
if(TIFF_FOUND)
    target_compile_definitions(rdoc PRIVATE RDOC_HAVE_TIFF)
    target_link_libraries(rdoc TIFF::TIFF)
    set(rdoc_formats "${rdoc_formats} tiff")
endif()
if(OPENJP2_FOUND)
    target_compile_definitions(rdoc PRIVATE RDOC_HAVE_OPENJPEG)
    target_include_directories(rdoc PRIVATE ${OPENJP2_INCLUDE_DIRS})
    target_link_libraries(rdoc ${OPENJP2_LINK_LIBRARIES})
    set(rdoc_formats "${rdoc_formats} (jpeg2000 in pdf)")
endif()
message(STATUS "rdoc reads: ${rdoc_formats}")

library_hook(rdoc)
