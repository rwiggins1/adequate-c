#include "diagnostics/diagnostics.hpp"
#include "gtest/gtest.h"
#include <iostream>
#include <sstream>
#include <string>

using namespace frontend;

namespace {
// Run printAll() and return what it wrote to stderr.
std::string printed(const ErrorReporter &errors) {
	std::ostringstream out;
	auto *old = std::cerr.rdbuf(out.rdbuf());
	errors.printAll();
	std::cerr.rdbuf(old);
	return out.str();
}
} // namespace

TEST(Diagnostics, NothingReported) {
	ErrorReporter errors;

	EXPECT_FALSE(errors.hasErrors());
	EXPECT_EQ(printed(errors), "");
}

TEST(Diagnostics, ErrorsOnly) {
	ErrorReporter errors;
	errors.setFilename("a.adq");
	errors.error("first", 1, 2);
	errors.error("second", 3, 4);

	EXPECT_TRUE(errors.hasErrors());
	EXPECT_EQ(errors.getErrorCount(), 2);
	EXPECT_EQ(errors.getWarningCount(), 0);
	EXPECT_EQ(printed(errors), "a.adq:1:2: error: first\n"
				   "a.adq:3:4: error: second\n"
				   "\nCompilation failed with 2 error(s)\n");
}

// A warning must not count as an error, or it would fail the compile.
TEST(Diagnostics, WarningsOnly) {
	ErrorReporter errors;
	errors.setFilename("a.adq");
	errors.warning("odd", 1, 2);

	EXPECT_FALSE(errors.hasErrors());
	EXPECT_EQ(errors.getErrorCount(), 0);
	EXPECT_EQ(errors.getWarningCount(), 1);
	EXPECT_EQ(printed(errors),
		  "a.adq:1:2: warning: odd\n"
		  "\nCompilation succeeded with 1 warning(s)\n");
}

TEST(Diagnostics, ErrorsAndWarnings) {
	ErrorReporter errors;
	errors.setFilename("a.adq");
	errors.warning("odd", 1, 2);
	errors.error("bad", 3, 4);

	EXPECT_EQ(printed(errors),
		  "a.adq:1:2: warning: odd\n"
		  "a.adq:3:4: error: bad\n"
		  "\nCompilation failed with 1 error(s), 1 warning(s)\n");
}

TEST(Diagnostics, PhaseDefaultsToParser) {
	ErrorReporter errors;
	errors.error("bad", 1, 2);
	errors.warning("odd", 1, 2, ErrorPhase::SEMANTIC);

	ASSERT_EQ(errors.getErrors().size(), 2);
	EXPECT_EQ(errors.getErrors()[0].phase, ErrorPhase::PARSER);
	EXPECT_EQ(errors.getErrors()[1].phase, ErrorPhase::SEMANTIC);
}

TEST(Diagnostics, Clear) {
	ErrorReporter errors;
	errors.error("bad", 1, 2);
	errors.warning("odd", 3, 4);
	errors.clear();

	EXPECT_FALSE(errors.hasErrors());
	EXPECT_EQ(errors.getErrorCount(), 0);
	EXPECT_EQ(errors.getWarningCount(), 0);
	EXPECT_TRUE(errors.getErrors().empty());
	EXPECT_EQ(printed(errors), "");
}
