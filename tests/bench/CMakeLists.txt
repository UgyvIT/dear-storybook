# dsb_canvas_bench: the live canvas's cost per story (see canvas_bench.cpp). A tool, not a timing
# test: ctest only runs a few frames of it, so that it keeps building and running.
add_executable(dsb_canvas_bench canvas_bench.cpp)
target_link_libraries(dsb_canvas_bench PRIVATE demo_storybook_stories DearStorybook::harness)
add_test(NAME bench.canvas_smoke COMMAND dsb_canvas_bench --frames 4 --filter "actions-button--*")
