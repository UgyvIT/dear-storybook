# dsb_target_deterministic_fp(<target>)
#
# Snapshot images must be identical on every machine, so everything that feeds geometry into the
# software rasterizer (Dear ImGui, the rasterizer itself, story code) is compiled with strict IEEE
# floating point: no fused multiply-add contraction, no fast-math, and SSE2 instead of the x87
# unit on 32-bit x86. See docs/determinism.md.
include_guard(GLOBAL)

function(dsb_target_deterministic_fp target)
    set(gnu_like "$<COMPILE_LANG_AND_ID:CXX,GNU,Clang,AppleClang>,$<COMPILE_LANG_AND_ID:C,GNU,Clang,AppleClang>")
    set(msvc "$<COMPILE_LANG_AND_ID:CXX,MSVC>,$<COMPILE_LANG_AND_ID:C,MSVC>")

    target_compile_options(${target} PRIVATE
        "$<$<OR:${gnu_like}>:-ffp-contract=off;-fno-fast-math>"
        "$<$<OR:${msvc}>:/fp:precise>")

    # A 32-bit build on x86: an i686 toolchain, or -m32 on a 64-bit host, whose processor stays
    # x86_64. Emscripten names its processor x86 too, but WebAssembly has neither x87 nor SSE:
    # its floating point is IEEE single and double precision already.
    if(CMAKE_SIZEOF_VOID_P EQUAL 4
       AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(i.86|x86|x86_64|AMD64|amd64)$"
       AND NOT EMSCRIPTEN)
        target_compile_options(${target} PRIVATE "$<$<OR:${gnu_like}>:-msse2;-mfpmath=sse>")
    endif()
endfunction()
