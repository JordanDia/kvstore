cmake_minimum_required(VERSION 3.20)
project (kvstore CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(kv src/Store.cpp src/Command.cpp src/Record.cpp src/Log.cpp)
target_include_directories(kv PUBLIC src)
target_compile_options(kv PUBLIC -Wall -Wextra)

add_executable(kvcli src/main.cpp)
target_link_libraries(kvcli PRIVATE kv)

include (FetchContent)
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(kvtests tests/StoreTests.cpp tests/CommandTests.cpp tests/RecordTests.cpp tests/LogTests.cpp)
target_link_libraries(kvtests PRIVATE kv GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(kvtests)