// Maximum nesting depth regression test suite.
//
// Guards against off-by-one and depth/breadth-confusion pitfalls around
// Json::kDefaultMaxDepth (512). depth_ is incremented once per parseArray() or
// parseObject() call and decremented on return, so it tracks true recursive
// nesting -- not the number of sibling elements at any one level.
//
// Coverage:
// - Array nesting exactly at kMaxDepth is accepted; one level beyond is rejected
// - Object nesting exactly at kMaxDepth is accepted; one level beyond is rejected
// - Mixed alternating array/object nesting is bounded by the same limit
// - The limit is a parameter: lower and higher limits, 0 and 1, parseOwned() and Parser
// - Many siblings at a shallow depth do not trigger the depth limit,
//   regardless of how many elements are present

#include <support/framework.h>

#include <JsonPro/Parser.h>

#include <algorithm>
#include <string>
#include <string_view>

using namespace JsonPro;

namespace {
constexpr int kMaxDepth = static_cast<int>(Json::kDefaultMaxDepth);
}

// Verifies array nesting exactly at the maximum depth is accepted.
static void array_nesting_at_max_depth_accepted() {
    std::string json(static_cast<std::size_t>(kMaxDepth), '[');
    json.append(static_cast<std::size_t>(kMaxDepth), ']');

    Json j = Json::parse(json);
    CHK(j.isArray() == true);
}

// Verifies array nesting one level beyond the maximum depth is rejected.
static void array_nesting_beyond_max_depth_rejected() {
    constexpr int depth = kMaxDepth + 1;

    std::string json(static_cast<std::size_t>(depth), '[');
    json.append(static_cast<std::size_t>(depth), ']');

    CHK_THROWS(Json::parse(json), std::runtime_error);
}

// Verifies object nesting exactly at the maximum depth is accepted.
static void object_nesting_at_max_depth_accepted() {
    std::string json;
    for (int i = 0; i < kMaxDepth; ++i)
        json += R"({"k":)";
    json += "null";
    for (int i = 0; i < kMaxDepth; ++i)
        json += '}';

    Json j = Json::parse(json);
    CHK(j.isObject() == true);
}

// Verifies object nesting one level beyond the maximum depth is rejected.
static void object_nesting_beyond_max_depth_rejected() {
    constexpr int depth = kMaxDepth + 1;

    std::string json;
    for (int i = 0; i < depth; ++i)
        json += R"({"k":)";
    json += "null";
    for (int i = 0; i < depth; ++i)
        json += '}';

    CHK_THROWS(Json::parse(json), std::runtime_error);
}

// Verifies mixed alternating array/object nesting is bounded by the same
// depth limit, and not tracked separately per structural kind.
static void mixed_alternating_nesting_bounded() {
    constexpr int depth = kMaxDepth + 1;

    std::string json;
    for (int i = 0; i < depth; ++i)
        json += (i % 2 == 0) ? "[" : R"({"k":)";
    json += "null";
    for (int i = depth - 1; i >= 0; --i)
        json += (i % 2 == 0) ? "]" : "}";

    CHK_THROWS(Json::parse(json), std::runtime_error);
}

// Verifies a wide array with many thousands of siblings at a shallow depth
// parses without tripping the depth limit -- breadth is unbounded, only
// recursive nesting is.
static void many_siblings_at_shallow_depth_not_limited() {
    std::string json = "[";
    for (int i = 0; i < 10000; ++i) {
        if (i != 0)
            json += ',';
        json += std::to_string(i);
    }
    json += "]";

    Json j = Json::parse(json);
    CHK(j.size() == 10000);
    CHK(j[9999].asNumber() == 9999.0);
}

// Builds `depth` nested arrays ('a'), objects ('o') or alternating levels ('m') around a null.
static std::string nested_text(int depth, char shape) {
    std::string open, close;
    for (int i = 0; i < depth; ++i) {
        const bool object = shape == 'o' || (shape == 'm' && i % 2 == 1);
        open += object ? R"({"k":)" : "[";
        close += object ? '}' : ']';
    }
    std::reverse(close.begin(), close.end());
    return open + "null" + close;
}

// Verifies the default limit is 512, exposed as Json::kDefaultMaxDepth.
static void default_limit_is_exposed_and_unchanged() {
    static_assert(Json::kDefaultMaxDepth == 512);
    CHK(Json::kDefaultMaxDepth == 512);
    CHK(Json::parse(nested_text(512, 'a')).isArray());
    CHK_THROWS(Json::parse(nested_text(513, 'a')), JsonParseError);
}

// Verifies a lower limit applies to arrays, objects and mixed nesting alike:
// exactly at the limit is accepted, one level beyond is rejected.
static void lower_limit_applies_to_every_shape() {
    for (const char shape : {'a', 'o', 'm'}) {
        const Json atLimit = Json::parse(nested_text(3, shape), 3);
        CHK(atLimit.isArray() || atLimit.isObject());
        CHK_THROWS(Json::parse(nested_text(4, shape), 3), JsonParseError);
    }
}

// Verifies a limit of 0 rejects every array and object but still accepts scalars.
static void limit_zero_accepts_only_scalars() {
    CHK_THROWS(Json::parse("[]", 0), JsonParseError);
    CHK_THROWS(Json::parse("{}", 0), JsonParseError);
    CHK(Json::parse("null", 0).isNull());
    CHK(Json::parse("42", 0).isNumber());
    CHK(Json::parse("\"text\"", 0).isString());
}

// Verifies a limit of 1 allows one level and no more, and that siblings do not count as depth.
static void limit_one_allows_a_single_level() {
    CHK(Json::parse("[1,2,3,4,5,6,7,8,9,10]", 1).size() == 10);
    CHK(Json::parse(R"({"a":1,"b":2,"c":3})", 1).size() == 3);
    CHK_THROWS(Json::parse("[[1]]", 1), JsonParseError);
    CHK_THROWS(Json::parse(R"({"a":[1]})", 1), JsonParseError);
    CHK_THROWS(Json::parse(R"([1,{"a":2}])", 1), JsonParseError);
}

// Verifies the limit can be raised above the default, and that the default still applies without
// it.
static void raised_limit_accepts_deeper_than_default() {
    CHK(Json::parse(nested_text(1000, 'a'), 1000).isArray());
    CHK_THROWS(Json::parse(nested_text(1001, 'a'), 1000), JsonParseError);
    CHK_THROWS(Json::parse(nested_text(600, 'a')), JsonParseError);
    CHK(Json::parse(nested_text(600, 'a'), 600).isArray());
}

// Verifies parseOwned() and Parser take the same limit.
static void parse_owned_and_parser_take_a_limit() {
    CHK(Json::parseOwned("[[1]]", 2).isArray());
    CHK_THROWS(Json::parseOwned("[[1]]", 1), JsonParseError);
    Parser accepting{"[[1]]", 2};
    CHK(accepting.parse().isArray());
    Parser rejecting{"[[1]]", 1};
    CHK_THROWS(rejecting.parse(), JsonParseError);
}

// Verifies the rejection is the parser's own nesting error, with a position, not some other
// failure.
static void limit_rejection_is_a_nesting_error() {
    bool threw = false;
    try {
        (void)Json::parse("[[[[1]]]]", 2);
    } catch (const JsonParseError& e) {
        threw = true;
        CHK(std::string_view(e.what()).find("nesting") != std::string_view::npos);
        CHK(e.line() == 1);
        CHK(e.column() >= 1);
    }
    CHK(threw);
}

// Executes all maximum nesting depth regression test cases.
static void run_tests() {
    RUN(array_nesting_at_max_depth_accepted);
    RUN(array_nesting_beyond_max_depth_rejected);
    RUN(object_nesting_at_max_depth_accepted);
    RUN(object_nesting_beyond_max_depth_rejected);
    RUN(mixed_alternating_nesting_bounded);
    RUN(many_siblings_at_shallow_depth_not_limited);
    RUN(default_limit_is_exposed_and_unchanged);
    RUN(lower_limit_applies_to_every_shape);
    RUN(limit_zero_accepts_only_scalars);
    RUN(limit_one_allows_a_single_level);
    RUN(raised_limit_accepts_deeper_than_default);
    RUN(parse_owned_and_parser_take_a_limit);
    RUN(limit_rejection_is_a_nesting_error);
}

REGISTER_TEST_SUITE();
