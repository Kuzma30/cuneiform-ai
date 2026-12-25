# rdoc: page images in (BMP, PNM, PNG, JPEG, TIFF, scanned PDF), documents
# out (searchable PDF, DOCX, LaTeX). zlib is needed; libpng, libjpeg and
# libtiff add their formats when they are found.
find_package(ZLIB REQUIRED)
find_package(PNG)
find_package(JPEG)
find_package(TIFF)

add_library(rdoc ${LIBTYPE}
src/docx_write.cpp
src/image.cpp
src/latex_write.cpp
src/pdf_read.cpp
src/pdf_write.cpp
src/readers.cpp
)
set_property(TARGET rdoc PROPERTY COMPILE_DEFINITIONS __RDOC__)
target_include_directories(rdoc PRIVATE src)
target_link_libraries(rdoc ZLIB::ZLIB)

set(rdoc_formats "bmp pnm pdf")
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
message(STATUS "rdoc reads: ${rdoc_formats}")

library_hook(rdoc)
