include(FetchContent)
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
    GIT_SHALLOW    TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(glog_tests
    git_test.cpp
    ${CMAKE_SOURCE_DIR}/src/git.cpp
)
target_include_directories(glog_tests PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(glog_tests PRIVATE GTest::gtest_main)
add_test(NAME glog_tests COMMAND glog_tests)
