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

#include <support/framework.h>

using namespace JsonPro;

// Verifies two whitespace-separated scalar values are rejected as trailing input.
static void two_scalars_whitespace_rejected() {
    CHK_THROWS(Json::parse("42 43"), std::runtime_error);
}

// Verifies two adjacent string literals with no separator are rejected.
static void two_strings_no_separator_rejected() {
    CHK_THROWS(Json::parse(R"("a""b")"), std::runtime_error);
}

// Verifies two adjacent structures with no separator are rejected.
static void two_structures_no_separator_rejected() {
    CHK_THROWS(Json::parse("{}[]"), std::runtime_error);
    CHK_THROWS(Json::parse("[1,2][3]"), std::runtime_error);
}

// Verifies a stray closing bracket left over after a complete array is rejected.
static void stray_closing_bracket_rejected() {
    CHK_THROWS(Json::parse("[1,2]]"), std::runtime_error);
}

// Verifies a stray closing brace left over after a complete object is rejected.
static void stray_closing_brace_rejected() {
    CHK_THROWS(Json::parse("{}}"), std::runtime_error);
}

// Verifies a stray trailing comma after an otherwise-complete value is rejected.
static void stray_trailing_comma_rejected() {
    CHK_THROWS(Json::parse("42,"), std::runtime_error);
}

// Verifies non-whitespace garbage after a complete object is rejected.
static void trailing_garbage_object_rejected() {
    CHK_THROWS(Json::parse(R"({"a": 1} garbage)"), std::runtime_error);
}

// Verifies a NUL byte after a complete value is trailing input, not the end of the document.
// Parser::peek() reports '\\0' at the end of the input, so a real NUL byte must not be mistaken for
// it.
static void trailing_nul_byte_rejected() {
    using namespace std::string_literals;
    CHK_THROWS(Json::parse("1"s + '\0'), JsonParseError);
    CHK_THROWS(Json::parse("{}"s + '\0'), JsonParseError);
    CHK_THROWS(Json::parse("[1]"s + '\0' + '\0'), JsonParseError);
}

// Verifies content hidden behind a NUL byte is rejected too, rather than silently dropped.
static void content_after_nul_byte_rejected() {
    using namespace std::string_literals;
    CHK_THROWS(Json::parse("{}"s + '\0' + "garbage"s), JsonParseError);
    CHK_THROWS(Json::parse("1"s + '\0' + " 2"s), JsonParseError);
}

// Control case: trailing whitespace alone (no extra tokens) remains valid.
static void trailing_whitespace_accepted() {
    Json j = Json::parse("  {\"a\": 1}  \n\t");
    CHK(j["a"].asNumber() == 1.0);
}

// Executes all trailing input regression test cases.
static void run_tests() {
    RUN(two_scalars_whitespace_rejected);
    RUN(two_strings_no_separator_rejected);
    RUN(two_structures_no_separator_rejected);
    RUN(stray_closing_bracket_rejected);
    RUN(stray_closing_brace_rejected);
    RUN(stray_trailing_comma_rejected);
    RUN(trailing_garbage_object_rejected);
    RUN(trailing_nul_byte_rejected);
    RUN(content_after_nul_byte_rejected);
    RUN(trailing_whitespace_accepted);
}

REGISTER_TEST_SUITE();
