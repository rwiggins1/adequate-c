#include "../test_helpers.hpp"
#include "ast/ast.hpp"
#include "diagnostics/diagnostics.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace frontend;
using namespace frontend::ast;

namespace {
std::unique_ptr<StmtAST> parseStmt(const std::string &src,
				   ErrorReporter &errors) {
	Lexer lexer(src, errors);
	Parser parser(lexer, errors);
	return parser.parseStmt();
}

// Parse a statement expected to succeed and return its AST dump.
std::string dumpStmt(const std::string &src) {
	ErrorReporter errors;
	auto stmt = parseStmt(src, errors);
	EXPECT_FALSE(errors.hasErrors()) << src;
	EXPECT_NE(stmt, nullptr) << src;
	return stmt ? dump(*stmt) : "";
}

// Parse a statement expected to fail: null result and only the given error.
void expectStmtError(const std::string &src, const std::string &message) {
	ErrorReporter errors;
	EXPECT_EQ(parseStmt(src, errors), nullptr) << src;
	expectOnlyError(errors, message, src);
}
} // namespace

TEST(ParserStmt, BreakAndContinue) {
	EXPECT_EQ(dumpStmt("break;"), "BreakStmt\n");
	EXPECT_EQ(dumpStmt("continue;"), "ContinueStmt\n");

	expectStmtError("break 1;", "Expected ';' but got: 1");
	expectStmtError("continue 1;", "Expected ';' but got: 1");
}

TEST(ParserStmt, Return) {
	EXPECT_EQ(dumpStmt("return;"), "ReturnStmt\n");
	EXPECT_EQ(dumpStmt("return 1;"), "ReturnStmt\n  IntegerLiteral 1\n");

	expectStmtError("return 1, 2;", "Expected ';' but got: ,");
}

TEST(ParserStmt, VariableDeclaration) {
	EXPECT_EQ(dumpStmt("var int x = 1;"), "DeclStmt\n"
					      "  VarDecl int x\n"
					      "    IntegerLiteral 1\n");

	expectStmtError("var x;", "Expected primitive type but got x");
}

TEST(ParserStmt, AssignmentOperators) {
	for (const std::string op : {"=", "+=", "-=", "*=", "/=", "%=", "<<=",
				     ">>=", "&=", "^=", "|="}) {
		EXPECT_EQ(dumpStmt("x " + op + " 1;"),
			  "AssignmentStmt x " + op + "\n  IntegerLiteral 1\n");
	}
}

TEST(ParserStmt, AssignmentErrors) {
	expectStmtError("x 1;", "Expected an assignment operator but got: 1");
	expectStmtError("x = 1, 2;", "Expected ';' but got: ,");
}

TEST(ParserStmt, UnknownStatement) {
	expectStmtError("5;", "Expected statement but got: 5");
}

// Each statement must stop right after its own last token.
TEST(ParserStmt, Sequence) {
	EXPECT_EQ(dumpStmt("while (c) {"
			   "  var int a[3];"
			   "  while (c) {}"
			   "  for (i = 0; c; i++) {}"
			   "  if (c) {} else {}"
			   "  break;"
			   "}"),
		  "WhileStmt\n"
		  "  VariableExpr c\n"
		  "  Block\n"
		  "    DeclStmt\n"
		  "      VarDecl int a[]\n"
		  "        IntegerLiteral 3\n"
		  "    WhileStmt\n"
		  "      VariableExpr c\n"
		  "      Block\n"
		  "    ForStmt\n"
		  "      AssignmentStmt i =\n"
		  "        IntegerLiteral 0\n"
		  "      VariableExpr c\n"
		  "      UnaryExpr ++ (post)\n"
		  "        VariableExpr i\n"
		  "      Block\n"
		  "    IfStmt\n"
		  "      VariableExpr c\n"
		  "      Block\n"
		  "      Block\n"
		  "    BreakStmt\n");
}

TEST(ParserStmt, While) {
	EXPECT_EQ(dumpStmt("while (c) { x = 1; break; }"),
		  "WhileStmt\n"
		  "  VariableExpr c\n"
		  "  Block\n"
		  "    AssignmentStmt x =\n"
		  "      IntegerLiteral 1\n"
		  "    BreakStmt\n");
}

TEST(ParserStmt, WhileErrors) {
	expectStmtError("while c) {}", "Expected '(' but got: c");
	expectStmtError("while () {}",
			"Expected identifier, literal or '(' but got )");
	expectStmtError("while (c;) {}", "Expected ')' but got: ;");
	expectStmtError("while (c) break;", "Expected '{' but got: break");
	expectStmtError("while (c) { 5 }", "Expected statement but got: 5");
	expectStmtError("while (c) {", "Expected '}' but got: ");
}

TEST(ParserStmt, For) {
	EXPECT_EQ(dumpStmt("for (var int i = 0; i < 3; i++) { continue; }"),
		  "ForStmt\n"
		  "  DeclStmt\n"
		  "    VarDecl int i\n"
		  "      IntegerLiteral 0\n"
		  "  BinaryExpr <\n"
		  "    VariableExpr i\n"
		  "    IntegerLiteral 3\n"
		  "  UnaryExpr ++ (post)\n"
		  "    VariableExpr i\n"
		  "  Block\n"
		  "    ContinueStmt\n");
	EXPECT_EQ(dumpStmt("for (i = 0; c; i--) {}"), "ForStmt\n"
						      "  AssignmentStmt i =\n"
						      "    IntegerLiteral 0\n"
						      "  VariableExpr c\n"
						      "  UnaryExpr -- (post)\n"
						      "    VariableExpr i\n"
						      "  Block\n");
}

// All three parts are mandatory by design, so `for (;;)` is an error.
TEST(ParserStmt, ForRequiresAllParts) {
	expectStmtError("for (; c; i++) {}",
			"Expected variable declaration or assignment in "
			"for-loop initializer but got: ;");
	expectStmtError("for (i = 0; ; i++) {}",
			"Expected identifier, literal or '(' but got ;");
	expectStmtError("for (i = 0; c; ) {}",
			"Expected identifier, literal or '(' but got )");
}

TEST(ParserStmt, ForErrors) {
	expectStmtError("for i = 0; c; i++) {}", "Expected '(' but got: i");
	expectStmtError("for (var i; c; i++) {}",
			"Expected primitive type but got i");
	expectStmtError("for (i 0; c; i++) {}",
			"Expected an assignment operator but got: 0");
	expectStmtError("for (i = 0; c, i++) {}", "Expected ';' but got: ,");
	expectStmtError("for (i = 0; c; i++;) {}", "Expected ')' but got: ;");
	expectStmtError("for (i = 0; c; i++) break;",
			"Expected '{' but got: break");
	expectStmtError("for (i = 0; c; i++) { 5 }",
			"Expected statement but got: 5");
	expectStmtError("for (i = 0; c; i++) {", "Expected '}' but got: ");
}

TEST(ParserStmt, If) {
	EXPECT_EQ(dumpStmt("if (a) { break; }"), "IfStmt\n"
						 "  VariableExpr a\n"
						 "  Block\n"
						 "    BreakStmt\n");
}

TEST(ParserStmt, ElseIfChain) {
	EXPECT_EQ(dumpStmt("if (a) {} else if (b) { break; } else { return; }"),
		  "IfStmt\n"
		  "  VariableExpr a\n"
		  "  Block\n"
		  "  Block\n"
		  "    IfStmt\n"
		  "      VariableExpr b\n"
		  "      Block\n"
		  "        BreakStmt\n"
		  "      Block\n"
		  "        ReturnStmt\n");
}

TEST(ParserStmt, IfErrors) {
	expectStmtError("if a) {}", "Expected '(' but got: a");
	expectStmtError("if () {}",
			"Expected identifier, literal or '(' but got )");
	expectStmtError("if (a;) {}", "Expected ')' but got: ;");
	expectStmtError("if (a) break;", "Expected '{' but got: break");
	expectStmtError("if (a) { 5 }", "Expected statement but got: 5");
	expectStmtError("if (a) {", "Expected '}' but got: ");
}

// A broken else still returns the if-statement, so only check the error.
TEST(ParserStmt, ElseErrors) {
	const std::vector<std::pair<std::string, std::string>> cases = {
	    {"if (a) {} else 5", "Expected 'if' or '{' but got: 5"},
	    {"if (a) {} else if b) {}", "Expected '(' but got: b"},
	    {"if (a) {} else { 5 }", "Expected statement but got: 5"},
	    {"if (a) {} else {", "Expected '}' but got: "},
	};
	for (const auto &[src, message] : cases) {
		ErrorReporter errors;
		parseStmt(src, errors);
		expectOnlyError(errors, message, src);
	}
}
