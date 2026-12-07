// White-box tests of the request pipeline with hand-made method tables: exception isolation,
// availability and result decoration.

#include "dispatcher.h"

#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/mcp/protocol.h"

#include "method_table.h"

namespace dsb::mcp {
namespace {

Json ServerInfoJson() {
  return {{"name", "unit"}, {"version", "1"}};
}

Request MakeRequest(std::string method, Json params = nullptr) {
  return Request{.id = RequestId(5), .method = std::move(method), .params = std::move(params)};
}

// The error of `response`; the test fails if it succeeded.
RpcError ErrorIn(const Response& response) {
  if (const RpcError* error = std::get_if<RpcError>(&response.outcome)) {
    return *error;
  }
  ADD_FAILURE() << "unexpected success: " << DumpJson(std::get<Json>(response.outcome));
  return {};
}

Json ResultIn(const Response& response) {
  const Json* result = std::get_if<Json>(&response.outcome);
  if (result == nullptr) {
    ADD_FAILURE() << "unexpected error: " << std::get<RpcError>(response.outcome).message;
    return Json::object();
  }
  return *result;
}

TEST(Dispatcher, TurnsAStandardExceptionIntoAnInternalError) {
  MethodTable methods;
  methods.Add("boom", {.handler = [](const RequestContext&) -> MethodResult {
                throw std::runtime_error("disk on fire");
              }});
  const Response response = Dispatch(methods, MakeRequest("boom"), ServerInfoJson());
  EXPECT_EQ(response.id, RequestId(5));
  EXPECT_EQ(ErrorIn(response).code, kInternalError);
  EXPECT_EQ(ErrorIn(response).message, "Internal error while handling 'boom': disk on fire");
}

TEST(Dispatcher, TurnsAnyOtherExceptionIntoAnInternalError) {
  MethodTable methods;
  methods.Add("boom", {.handler = [](const RequestContext&) -> MethodResult {
                // The point is an exception outside the std::exception hierarchy.
                throw 42;  // NOLINT(bugprone-std-exception-baseclass)
              }});
  const Response response = Dispatch(methods, MakeRequest("boom"), ServerInfoJson());
  EXPECT_EQ(ErrorIn(response).code, kInternalError);
  EXPECT_EQ(ErrorIn(response).message, "Internal error while handling 'boom'");
}

TEST(Dispatcher, RefusesAResultThatIsNotAnObject) {
  MethodTable methods;
  methods.Add("list",
              {.handler = [](const RequestContext&) -> MethodResult { return Json::array(); }});
  EXPECT_EQ(ErrorIn(Dispatch(methods, MakeRequest("list"), ServerInfoJson())).code, kInternalError);
}

TEST(Dispatcher, PassesHandlerErrorsThrough) {
  MethodTable methods;
  methods.Add("check", {.handler = [](const RequestContext&) -> MethodResult {
                return Unexpected(RpcError{.code = kInvalidParams, .message = "No"});
              }});
  const RpcError error = ErrorIn(Dispatch(methods, MakeRequest("check"), ServerInfoJson()));
  EXPECT_EQ(error.code, kInvalidParams);
  EXPECT_EQ(error.message, "No");
}

TEST(Dispatcher, HidesUnavailableMethodsFromCallsAndSuggestions) {
  bool enabled = false;
  MethodTable methods;
  methods.Add("tools/list",
              {.handler = [](const RequestContext&) -> MethodResult { return Json::object(); },
               .available = [&enabled] { return enabled; }});
  const RpcError hidden = ErrorIn(Dispatch(methods, MakeRequest("tools/list"), ServerInfoJson()));
  EXPECT_EQ(hidden.code, kMethodNotFound);
  EXPECT_EQ(hidden.message, "Unknown method 'tools/list'");
  EXPECT_TRUE(methods.AvailableNames().empty());
  enabled = true;
  EXPECT_FALSE(Dispatch(methods, MakeRequest("tools/list"), ServerInfoJson()).IsError());
  EXPECT_EQ(methods.AvailableNames(), (std::vector<std::string_view>{"tools/list"}));
}

TEST(Dispatcher, GivesHandlersAnObjectAndTheStatelessVersion) {
  MethodTable methods;
  RequestContext seen;
  methods.Add("echo", {.handler = [&seen](const RequestContext& context) -> MethodResult {
                seen = context;
                return Json::object();
              }});
  ASSERT_FALSE(Dispatch(methods, MakeRequest("echo"), ServerInfoJson()).IsError());
  EXPECT_EQ(seen.params, Json::object());
  EXPECT_FALSE(seen.IsStateless());
  const Json params = {{"_meta", {{kMetaProtocolVersion, "2026-07-28"}}}, {"x", 1}};
  ASSERT_FALSE(Dispatch(methods, MakeRequest("echo", params), ServerInfoJson()).IsError());
  EXPECT_EQ(seen.params, params);
  EXPECT_EQ(seen.protocol_version.value_or(""), "2026-07-28");
}

TEST(Dispatcher, DecoratesResultsWithoutOverridingTheHandler) {
  MethodTable methods;
  methods.Add("custom", {.kind = ResultKind::kCacheable,
                         .handler = [](const RequestContext&) -> MethodResult {
                           return Json{{"ttlMs", 5000}, {"_meta", {{"x", 1}}}};
                         }});
  const Json result = ResultIn(Dispatch(methods, MakeRequest("custom"), ServerInfoJson()));
  EXPECT_EQ(result, (Json{{"ttlMs", 5000},
                          {"_meta", {{"x", 1}, {kMetaServerInfo, ServerInfoJson()}}},
                          {"resultType", "complete"},
                          {"cacheScope", "private"}}));
}

TEST(MethodTable, ReplacesAMethodOfTheSameName) {
  MethodTable methods;
  methods.Add("m", {.handler = [](const RequestContext&) -> MethodResult { return Json(1); }});
  methods.Add("m",
              {.handler = [](const RequestContext&) -> MethodResult { return Json::object(); }});
  EXPECT_FALSE(Dispatch(methods, MakeRequest("m"), ServerInfoJson()).IsError());
}

}  // namespace
}  // namespace dsb::mcp
