#include "dsb/core/args_instance.h"

#include <nlohmann/json.hpp>

namespace dsb {

Expected<void> ArgsInstance::ApplyJson(const Json& partial, describe::ReadOnly read_only) {
  describe::FieldTree tree = Reflect();
  const Json before = describe::ToJson(tree);
  Expected<void> applied = describe::ApplyJson(tree, partial, buffers_, read_only);
  if (!applied) {
    // describe::ApplyJson writes member by member: the props get back every value they had.
    Reset();
    describe::FieldTree reset = Reflect();
    static_cast<void>(describe::ApplyJson(reset, before, buffers_, describe::ReadOnly::kSet));
  }
  return applied;
}

}  // namespace dsb
