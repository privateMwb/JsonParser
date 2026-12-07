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

#include <JsonPro/Json.h>
#include <JsonPro/Parser.h>

#include <algorithm>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

using namespace JsonPro;

namespace {
constexpr int kMaxDepth = static_cast<int>(Json::kDefaultMaxDepth);
}

// Verifies array nesting exactly at the maximum depth is accepted.
TEST(MaxDepth, array_nesting_at_max_depth_accepted) {
    std::string json(static_cast<std::size_t>(kMaxDepth), '[');
    json.append(static_cast<std::size_t>(kMaxDepth), ']');

    Json j = Json::parse(json);
    EXPECT_TRUE(j.isArray());
}

// Verifies array nesting one level beyond the maximum depth is rejected.
TEST(MaxDepth, array_nesting_beyond_max_depth_rejected) {
    constexpr int depth = kMaxDepth + 1;

    std::string json(static_cast<std::size_t>(depth), '[');
    json.append(static_cast<std::size_t>(depth), ']');

    EXPECT_THROW(Json::parse(json), std::runtime_error);
}

// Verifies object nesting exactly at the maximum depth is accepted.
TEST(MaxDepth, object_nesting_at_max_depth_accepted) {
    std::string json;
    for (int i = 0; i < kMaxDepth; ++i)
        json += R"({"k":)";
    json += "null";
    for (int i = 0; i < kMaxDepth; ++i)
        json += '}';

    Json j = Json::parse(json);
    EXPECT_TRUE(j.isObject());
}

// Verifies object nesting one level beyond the maximum depth is rejected.
TEST(MaxDepth, object_nesting_beyond_max_depth_rejected) {
    constexpr int depth = kMaxDepth + 1;

    std::string json;
    for (int i = 0; i < depth; ++i)
        json += R"({"k":)";
    json += "null";
    for (int i = 0; i < depth; ++i)
        json += '}';

    EXPECT_THROW(Json::parse(json), std::runtime_error);
}

// Verifies mixed alternating array/object nesting is bounded by the same
// depth limit, and not tracked separately per structural kind.
TEST(MaxDepth, mixed_alternating_nesting_bounded) {
    constexpr int depth = kMaxDepth + 1;

    std::string json;
    for (int i = 0; i < depth; ++i)
        json += (i % 2 == 0) ? "[" : R"({"k":)";
    json += "null";
    for (int i = depth - 1; i >= 0; --i)
        json += (i % 2 == 0) ? "]" : "}";

    EXPECT_THROW(Json::parse(json), std::runtime_error);
}

// Verifies a wide array with many thousands of siblings at a shallow depth
// parses without tripping the depth limit -- breadth is unbounded, only
// recursive nesting is.
TEST(MaxDepth, many_siblings_at_shallow_depth_not_limited) {
    std::string json = "[";
    for (int i = 0; i < 10000; ++i) {
        if (i != 0)
            json += ',';
        json += std::to_string(i);
    }
    json += "]";

    Json j = Json::parse(json);
    EXPECT_EQ(j.size(), 10000);
    EXPECT_EQ(j[9999].asNumber(), 9999.0);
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
TEST(MaxDepth, default_limit_is_exposed_and_unchanged) {
    static_assert(Json::kDefaultMaxDepth == 512);
    EXPECT_EQ(Json::kDefaultMaxDepth, 512u);
    EXPECT_TRUE(Json::parse(nested_text(512, 'a')).isArray());
    EXPECT_THROW((void)Json::parse(nested_text(513, 'a')), JsonParseError);
}

// Verifies a lower limit applies to arrays, objects and mixed nesting alike:
// exactly at the limit is accepted, one level beyond is rejected.
TEST(MaxDepth, lower_limit_applies_to_every_shape) {
    for (const char shape : {'a', 'o', 'm'}) {
        const Json atLimit = Json::parse(nested_text(3, shape), 3);
        EXPECT_TRUE(atLimit.isArray() || atLimit.isObject());
        EXPECT_THROW((void)Json::parse(nested_text(4, shape), 3), JsonParseError);
    }
}

// Verifies a limit of 0 rejects every array and object but still accepts scalars.
TEST(MaxDepth, limit_zero_accepts_only_scalars) {
    EXPECT_THROW((void)Json::parse("[]", 0), JsonParseError);
    EXPECT_THROW((void)Json::parse("{}", 0), JsonParseError);
    EXPECT_TRUE(Json::parse("null", 0).isNull());
    EXPECT_TRUE(Json::parse("42", 0).isNumber());
    EXPECT_TRUE(Json::parse("\"text\"", 0).isString());
}

// Verifies a limit of 1 allows one level and no more, and that siblings do not count as depth.
TEST(MaxDepth, limit_one_allows_a_single_level) {
    EXPECT_TRUE(Json::parse("[1,2,3,4,5,6,7,8,9,10]", 1).size() == 10);
    EXPECT_TRUE(Json::parse(R"({"a":1,"b":2,"c":3})", 1).size() == 3);
    EXPECT_THROW((void)Json::parse("[[1]]", 1), JsonParseError);
    EXPECT_THROW((void)Json::parse(R"({"a":[1]})", 1), JsonParseError);
    EXPECT_THROW((void)Json::parse(R"([1,{"a":2}])", 1), JsonParseError);
}

// Verifies the limit can be raised above the default, and that the default still applies without
// it.
TEST(MaxDepth, raised_limit_accepts_deeper_than_default) {
    EXPECT_TRUE(Json::parse(nested_text(1000, 'a'), 1000).isArray());
    EXPECT_THROW((void)Json::parse(nested_text(1001, 'a'), 1000), JsonParseError);
    EXPECT_THROW((void)Json::parse(nested_text(600, 'a')), JsonParseError);
    EXPECT_TRUE(Json::parse(nested_text(600, 'a'), 600).isArray());
}

// Verifies parseOwned() and Parser take the same limit.
TEST(MaxDepth, parse_owned_and_parser_take_a_limit) {
    EXPECT_TRUE(Json::parseOwned("[[1]]", 2).isArray());
    EXPECT_THROW((void)Json::parseOwned("[[1]]", 1), JsonParseError);
    Parser accepting{"[[1]]", 2};
    EXPECT_TRUE(accepting.parse().isArray());
    Parser rejecting{"[[1]]", 1};
    EXPECT_THROW((void)rejecting.parse(), JsonParseError);
}

// Verifies the rejection is the parser's own nesting error, with a position, not some other
// failure.
TEST(MaxDepth, limit_rejection_is_a_nesting_error) {
    bool threw = false;
    try {
        (void)Json::parse("[[[[1]]]]", 2);
    } catch (const JsonParseError& e) {
        threw = true;
        EXPECT_TRUE(std::string_view(e.what()).find("nesting") != std::string_view::npos);
        EXPECT_TRUE(e.line() == 1);
        EXPECT_TRUE(e.column() >= 1);
    }
    EXPECT_TRUE(threw);
}
