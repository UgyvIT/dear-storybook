# nlohmann/json: JSON values for args, schemas, configuration and the MCP protocol.
include_guard(GLOBAL)

include(DsbFetch)

dsb_declare_dependency(nlohmann_json
    URL "https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz"
    SHA256 "42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa"
    INSTALLED
    FIND_PACKAGE_ARGS 3.12)

block()
    set(JSON_BuildTests OFF)
    set(JSON_Install ${DSB_INSTALL})
    set(JSON_SystemInclude ON)
    # Stricter code: conversions are explicit and enums never silently become integers.
    set(JSON_ImplicitConversions OFF)
    set(JSON_DisableEnumSerialization ON)
    FetchContent_MakeAvailable(nlohmann_json)
endblock()
