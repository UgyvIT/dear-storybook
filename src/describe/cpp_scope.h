#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"

namespace dsb::describe::detail {

/// Where a type is declared: the namespaces around it, outermost first, and its own name.
struct CppScope {
  std::vector<std::string> namespaces{};  ///< An empty string stands for an anonymous one.
  std::string type_name{};                ///< Unqualified.
};

/// Splits a qualified type name as TypeName spells it: "demo::ui::StatusBadgeProps", with the
/// anonymous namespaces of GCC ("{anonymous}"), Clang ("(anonymous namespace)") and MSVC
/// ("`anonymous namespace'"). Every enclosing scope is taken for a namespace: the name alone
/// cannot tell a class from one.
///
/// Fails with kUnsupported for names that code in a namespace cannot spell: an empty name,
/// template instantiations, and types declared inside a function or a lambda.
[[nodiscard]] Expected<CppScope> SplitQualifiedName(std::string_view qualified);

/// The lines that open the namespaces, outermost first: consecutive named ones as one nested
/// definition ("namespace demo::ui {"), anonymous ones as "namespace {". Empty for the global
/// namespace.
[[nodiscard]] std::string OpenNamespaces(const std::vector<std::string>& namespaces);

/// The lines that close what OpenNamespaces opened, with the usual "}  // namespace x"
/// comments.
[[nodiscard]] std::string CloseNamespaces(const std::vector<std::string>& namespaces);

}  // namespace dsb::describe::detail
