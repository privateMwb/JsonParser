// Trailing input regression test suite.
//
// Guards against Parser silently accepting extra content after a
// syntactically complete value -- an entire document must be exactly one
// JSON value, optionally surrounded by whitespace, and nothing more.
//
// Coverage:
// - Two back-to-back scalar values with only whitespace between them
// - Two back-to-back strings/structures with no separator at all
// - A stray closing bracket/brace left over after a complete structure
// - A stray comma after an otherwise-complete value
// - Trailing non-whitespace garbage after a complete object
// - A NUL byte after the value, with and without more content behind it
// - (Control) trailing whitespace alone remains valid

#include <JsonPro/Json.h>

#include <gtest/gtest.h>

using namespace JsonPro;

// Verifies two whitespace-separated scalar values are rejected as trailing input.
TEST(TrailingInput, two_scalars_separated_by_whitespace_rejected) {
    EXPECT_THROW((void)Json::parse("42 43"), std::runtime_error);
}

// Verifies two adjacent string literals with no separator are rejected.
TEST(TrailingInput, two_strings_with_no_separator_rejected) {
    EXPECT_THROW((void)Json::parse(R"("a""b")"), std::runtime_error);
}

// Verifies two adjacent structures with no separator are rejected.
TEST(TrailingInput, two_structures_with_no_separator_rejected) {
    EXPECT_THROW((void)Json::parse("{}[]"), std::runtime_error);
    EXPECT_THROW((void)Json::parse("[1,2][3]"), std::runtime_error);
}

// Verifies a stray closing bracket left over after a complete array is rejected.
TEST(TrailingInput, stray_closing_bracket_after_complete_array_rejected) {
    EXPECT_THROW((void)Json::parse("[1,2]]"), std::runtime_error);
}

// Verifies a stray closing brace left over after a complete object is rejected.
TEST(TrailingInput, stray_closing_brace_after_complete_object_rejected) {
    EXPECT_THROW((void)Json::parse("{}}"), std::runtime_error);
}

// Verifies a stray trailing comma after an otherwise-complete value is rejected.
TEST(TrailingInput, stray_trailing_comma_rejected) {
    EXPECT_THROW((void)Json::parse("42,"), std::runtime_error);
}

// Verifies non-whitespace garbage after a complete object is rejected.
TEST(TrailingInput, trailing_garbage_after_complete_object_rejected) {
    EXPECT_THROW((void)Json::parse(R"({"a": 1} garbage)"), std::runtime_error);
}

// Control case: trailing whitespace alone (no extra tokens) remains valid.
TEST(TrailingInput, trailing_whitespace_alone_accepted) {
    Json j = Json::parse("  {\"a\": 1}  \n\t");
    EXPECT_EQ(j["a"].asNumber(), 1.0);
}

// Verifies a NUL byte after a complete value is trailing input, not the end of the document.
// Parser::peek() reports '\0' at the end of the input, so a real NUL byte must not be mistaken for
// it.
TEST(TrailingInput, trailing_nul_byte_rejected) {
    using namespace std::string_literals;
    EXPECT_THROW((void)Json::parse("1"s + '\0'), JsonParseError);
    EXPECT_THROW((void)Json::parse("{}"s + '\0'), JsonParseError);
    EXPECT_THROW((void)Json::parse("[1]"s + '\0' + '\0'), JsonParseError);
}

// Verifies content hidden behind a NUL byte is rejected too, rather than silently dropped.
TEST(TrailingInput, content_after_nul_byte_rejected) {
    using namespace std::string_literals;
    EXPECT_THROW((void)Json::parse("{}"s + '\0' + "garbage"s), JsonParseError);
    EXPECT_THROW((void)Json::parse("1"s + '\0' + " 2"s), JsonParseError);
}
