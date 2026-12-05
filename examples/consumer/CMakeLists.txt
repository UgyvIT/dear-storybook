# The smallest project that uses an installed DearStorybook: one component, one storybook.
# tests/install builds it against a fresh install; it is also the example the README shows.
#
#     cmake -S examples/consumer -B build/consumer -DCMAKE_PREFIX_PATH=<DearStorybook prefix>
#     cmake --build build/consumer
#     build/consumer/consumer_storybook list
cmake_minimum_required(VERSION 3.25...3.31)

project(DearStorybookConsumer LANGUAGES CXX)

find_package(DearStorybook 0.1 CONFIG REQUIRED)

# The application's own component library: plain Dear ImGui, no DearStorybook.
add_library(greeting STATIC greeting.cpp greeting.h)
target_include_directories(greeting PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(greeting PUBLIC DearStorybook::imgui)
target_compile_features(greeting PUBLIC cxx_std_20)

dsb_add_storybook(consumer_storybook
    STORIES greeting.stories.cpp
    LINK greeting
    NO_TESTS)
