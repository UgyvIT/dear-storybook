// The main() of every storybook executable. The stories register themselves; everything else
// is the dearstorybook command line.

#include "dsb/main.h"

int main(int argc, char** argv) {
  return dsb::Main(argc, argv);
}
