#pragma once

namespace dsb {

/// The whole dearstorybook program: the command line on the global registry, with the host
/// adapter and storybook info the executable registered. A storybook's main() returns it.
[[nodiscard]] int Main(int argc, char** argv);

}  // namespace dsb
