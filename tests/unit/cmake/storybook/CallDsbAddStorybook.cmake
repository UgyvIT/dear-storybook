# Calls dsb_add_storybook in script mode, to test the argument checks it makes before creating
# any target:
#   cmake -DMODULE_DIR=<cmake/> -DARGS=<arguments separated by '|'> -P CallDsbAddStorybook.cmake
include("${MODULE_DIR}/DsbStorybook.cmake")
string(REPLACE "|" ";" arguments "${ARGS}")
dsb_add_storybook(${arguments})
