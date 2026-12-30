# API test driven by tests/regress.sh; not installed.
add_executable(apitest apitest.cpp)
target_include_directories(apitest PRIVATE ${CMAKE_SOURCE_DIR}/headers)
target_link_libraries(apitest cuneiform)

# Threads test (tests/mttest.cpp): one recognizer in each of several threads.
find_package(Threads REQUIRED)
add_executable(mttest mttest.cpp)
target_include_directories(mttest PRIVATE ${CMAKE_SOURCE_DIR}/headers)
target_link_libraries(mttest cuneiform Threads::Threads)
