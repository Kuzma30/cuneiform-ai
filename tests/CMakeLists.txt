# API test driven by tests/regress.sh; not installed.
add_executable(apitest apitest.cpp)
target_include_directories(apitest PRIVATE ${CMAKE_SOURCE_DIR}/headers)
target_link_libraries(apitest cuneiform)
