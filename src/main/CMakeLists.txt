# dsb_main: the main() of storybook executables, as an object library so that it is linked
# into each executable (a static library member defining only main() could be skipped).
add_library(dsb_main OBJECT main.cpp)
target_link_libraries(dsb_main PRIVATE dsb_cli)
dsb_target_defaults(dsb_main FOLDER dsb)

# What a *.stories.cpp file compiles against: the story API and Dear ImGui.
add_library(dsb INTERFACE)
add_library(DearStorybook::dsb ALIAS dsb)
target_link_libraries(dsb INTERFACE dsb_core dsb_imgui)

# What a storybook executable links besides its stories: DearStorybook::workbench.
add_library(dsb_workbench INTERFACE)
add_library(DearStorybook::workbench ALIAS dsb_workbench)
set_target_properties(dsb_workbench PROPERTIES EXPORT_NAME workbench)
# Objects reach consumers as interface sources: linking an object library through an interface
# library would pass on its usage requirements but not its objects. Installed, the executable
# compiles the installed main.cpp instead (see DsbInstall.cmake).
target_link_libraries(dsb_workbench INTERFACE dsb_cli)
target_sources(dsb_workbench INTERFACE
    "$<BUILD_INTERFACE:$<TARGET_OBJECTS:dsb_main>>"
    "$<INSTALL_INTERFACE:${DSB_INSTALL_DATADIR}/main.cpp>")
