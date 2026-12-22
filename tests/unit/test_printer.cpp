#include "ast/ast.hpp"
#include "ast/decl.hpp"
#include "ast/expr.hpp"
#include "ast/printer.hpp"
#include "ast/stmt.hpp"
#include "types/type.hpp"
#include "gtest/gtest.h"
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace frontend::ast;
using namespace frontend::types;

namespace {
std::string dump(ASTNode &node) {
	std::ostringstream out;
	ASTPrinter(out).print(node);
	return out.str();
}

std::unique_ptr<ExprAST> lit(int value) {
	return std::make_unique<IntegerLiteralAST>(value);
}

std::unique_ptr<ExprAST> var(const std::string &name) {
	return std::make_unique<VariableExprAST>(name);
}

std::unique_ptr<BlockStmtAST> block(std::unique_ptr<StmtAST> stmt) {
	std::vector<std::unique_ptr<StmtAST>> stmts;
	stmts.push_back(std::move(stmt));
	return std::make_unique<BlockStmtAST>(std::move(stmts));
}

using Params = std::vector<std::pair<std::unique_ptr<Type>, std::string>>;
} // namespace

TEST(ASTPrinter, Literals) {
	DecimalLiteralAST decimal(1.5, "1.50");
	StringLiteralAST str("hi");
	CharLiteralAST chr('a');
	BoolLiteralAST yes(true);
	BoolLiteralAST no(false);

	EXPECT_EQ(dump(*lit(42)), "IntegerLiteral 42\n");
	EXPECT_EQ(dump(decimal), "DecimalLiteral 1.50\n");
	EXPECT_EQ(dump(str), "StringLiteral \"hi\"\n");
	EXPECT_EQ(dump(chr), "CharLiteral 'a'\n");
	EXPECT_EQ(dump(yes), "BoolLiteral true\n");
	EXPECT_EQ(dump(no), "BoolLiteral false\n");
}

TEST(ASTPrinter, UnaryOperators) {
	const std::vector<std::pair<UnaryOp, std::string>> cases = {
	    {UnaryOp::AND, "&"},
	    {UnaryOp::MUL, "*"},
	    {UnaryOp::PLUS, "+"},
	    {UnaryOp::MINUS, "-"},
	    {UnaryOp::NOT, "!"},
	    {UnaryOp::BIT_NOT, "~"},
	    {UnaryOp::POST_INCREMENT, "++ (post)"},
	    {UnaryOp::POST_DECREMENT, "-- (post)"},
	    {static_cast<UnaryOp>(255), "?"},
	};
	for (const auto &[op, text] : cases) {
		UnaryExprAST node(op, lit(1));
		EXPECT_EQ(dump(node),
			  "UnaryExpr " + text + "\n  IntegerLiteral 1\n");
	}
}

TEST(ASTPrinter, BinaryOperators) {
	const std::vector<std::pair<BinaryOp, std::string>> cases = {
	    {BinaryOp::ADD, "+"},
	    {BinaryOp::SUB, "-"},
	    {BinaryOp::MUL, "*"},
	    {BinaryOp::DIV, "/"},
	    {BinaryOp::MOD, "%"},
	    {BinaryOp::EQ, "=="},
	    {BinaryOp::NEQ, "!="},
	    {BinaryOp::LT, "<"},
	    {BinaryOp::GT, ">"},
	    {BinaryOp::LE, "<="},
	    {BinaryOp::GE, ">="},
	    {BinaryOp::AND, "&&"},
	    {BinaryOp::OR, "||"},
	    {BinaryOp::BIT_AND, "&"},
	    {BinaryOp::BIT_OR, "|"},
	    {BinaryOp::BIT_XOR, "^"},
	    {BinaryOp::SHL, "<<"},
	    {BinaryOp::SHR, ">>"},
	    {static_cast<BinaryOp>(255), "?"},
	};
	for (const auto &[op, text] : cases) {
		BinaryExprAST node(op, lit(1), lit(2));
		EXPECT_EQ(dump(node),
			  "BinaryExpr " + text +
			      "\n  IntegerLiteral 1\n  IntegerLiteral 2\n");
	}
}

TEST(ASTPrinter, AssignmentOperators) {
	const std::vector<std::pair<AssignOp, std::string>> cases = {
	    {AssignOp::ASSIGN, "="},	      {AssignOp::ADD_ASSIGN, "+="},
	    {AssignOp::SUB_ASSIGN, "-="},     {AssignOp::MUL_ASSIGN, "*="},
	    {AssignOp::DIV_ASSIGN, "/="},     {AssignOp::MOD_ASSIGN, "%="},
	    {AssignOp::SHL_ASSIGN, "<<="},    {AssignOp::SHR_ASSIGN, ">>="},
	    {AssignOp::BIT_AND_ASSIGN, "&="}, {AssignOp::BIT_XOR_ASSIGN, "^="},
	    {AssignOp::BIT_OR_ASSIGN, "|="},  {static_cast<AssignOp>(255), "?"},
	};
	for (const auto &[op, text] : cases) {
		AssignmentStmtAST node("x", op, lit(1));
		EXPECT_EQ(dump(node), "AssignmentStmt x " + text +
					  "\n  IntegerLiteral 1\n");
	}
}

TEST(ASTPrinter, CompoundExpressions) {
	std::vector<std::unique_ptr<ExprAST>> args;
	args.push_back(lit(1));
	args.push_back(lit(2));
	CallExprAST call(var("f"), std::move(args));
	EXPECT_EQ(dump(call), "CallExpr\n"
			      "  VariableExpr f\n"
			      "  IntegerLiteral 1\n"
			      "  IntegerLiteral 2\n");

	TernaryExprAST ternary(var("c"), lit(1), lit(2));
	EXPECT_EQ(dump(ternary), "TernaryExpr\n"
				 "  VariableExpr c\n"
				 "  IntegerLiteral 1\n"
				 "  IntegerLiteral 2\n");

	IndexExprAST index(var("a"), lit(0));
	EXPECT_EQ(dump(index), "IndexExpr\n"
			       "  VariableExpr a\n"
			       "  IntegerLiteral 0\n");

	MemberExprAST member(var("p"), "x");
	EXPECT_EQ(dump(member), "MemberExpr x\n  VariableExpr p\n");

	VariableExprAST qualified(QualifiedName({"std", "io"}, "print"));
	EXPECT_EQ(dump(qualified), "VariableExpr std::io::print\n");
}

TEST(ASTPrinter, ControlFlowStatements) {
	IfStmtAST if_only(var("c"), block(std::make_unique<BreakStmtAST>()));
	EXPECT_EQ(dump(if_only), "IfStmt\n"
				 "  VariableExpr c\n"
				 "  Block\n"
				 "    BreakStmt\n");

	IfStmtAST if_else(var("c"), block(std::make_unique<BreakStmtAST>()),
			  block(std::make_unique<ContinueStmtAST>()));
	EXPECT_EQ(dump(if_else), "IfStmt\n"
				 "  VariableExpr c\n"
				 "  Block\n"
				 "    BreakStmt\n"
				 "  Block\n"
				 "    ContinueStmt\n");

	ForStmtAST for_stmt(
	    std::make_unique<AssignmentStmtAST>("i", AssignOp::ASSIGN, lit(0)),
	    var("c"),
	    std::make_unique<UnaryExprAST>(UnaryOp::POST_INCREMENT, var("i")),
	    std::make_unique<BlockStmtAST>());
	EXPECT_EQ(dump(for_stmt), "ForStmt\n"
				  "  AssignmentStmt i =\n"
				  "    IntegerLiteral 0\n"
				  "  VariableExpr c\n"
				  "  UnaryExpr ++ (post)\n"
				  "    VariableExpr i\n"
				  "  Block\n");

	WhileStmtAST while_stmt(var("c"), std::make_unique<BlockStmtAST>());
	EXPECT_EQ(dump(while_stmt), "WhileStmt\n  VariableExpr c\n  Block\n");
}

TEST(ASTPrinter, NullChildrenAreSkipped) {
	ReturnStmtAST bare_return;
	EXPECT_EQ(dump(bare_return), "ReturnStmt\n");

	ReturnStmtAST value_return(lit(1));
	EXPECT_EQ(dump(value_return), "ReturnStmt\n  IntegerLiteral 1\n");

	ForStmtAST empty_for(nullptr, nullptr, nullptr, nullptr);
	EXPECT_EQ(dump(empty_for), "ForStmt\n");
}

TEST(ASTPrinter, VariableDeclarations) {
	DeclStmtAST plain(std::make_unique<VariableDeclarationAST>(
	    std::make_unique<IntType>(), "x", nullptr, lit(7)));
	EXPECT_EQ(dump(plain), "DeclStmt\n"
			       "  VarDecl int x\n"
			       "    IntegerLiteral 7\n");

	VariableDeclarationAST array(std::make_unique<IntType>(), "a", lit(3));
	EXPECT_EQ(dump(array), "VarDecl int a[]\n  IntegerLiteral 3\n");
}

TEST(ASTPrinter, ProgramTree) {
	Params params;
	params.emplace_back(std::make_unique<IntType>(), "a");
	params.emplace_back(std::make_unique<IntType>(), "b");
	auto add = std::make_unique<FunctionAST>(
	    std::make_unique<PrototypeAST>("add", std::move(params),
					   std::make_unique<IntType>()),
	    block(
		std::make_unique<ReturnStmtAST>(std::make_unique<BinaryExprAST>(
		    BinaryOp::ADD, var("a"), var("b")))));

	std::vector<std::unique_ptr<VariableDeclarationAST>> fields;
	fields.push_back(std::make_unique<VariableDeclarationAST>(
	    std::make_unique<IntType>(), "x"));
	std::vector<std::unique_ptr<FunctionAST>> methods;
	methods.push_back(std::make_unique<FunctionAST>(
	    std::make_unique<PrototypeAST>(QualifiedName({"Point"}, "reset"),
					   Params{},
					   std::make_unique<VoidType>()),
	    std::make_unique<BlockStmtAST>()));

	std::vector<std::unique_ptr<DeclAST>> ns_decls;
	ns_decls.push_back(std::make_unique<StructAST>(
	    "Point", std::move(fields), std::move(methods)));
	ns_decls.push_back(std::move(add));

	std::vector<std::unique_ptr<DeclAST>> decls;
	decls.push_back(
	    std::make_unique<NamespaceAST>("geo", std::move(ns_decls)));
	ProgramAST program(std::move(decls));

	EXPECT_EQ(dump(program), "Program\n"
				 "  NamespaceDecl geo\n"
				 "    StructDecl Point\n"
				 "      VarDecl int x\n"
				 "      FunctionDecl Point::reset() -> void\n"
				 "        Block\n"
				 "    FunctionDecl add(int a, int b) -> int\n"
				 "      Block\n"
				 "        ReturnStmt\n"
				 "          BinaryExpr +\n"
				 "            VariableExpr a\n"
				 "            VariableExpr b\n");
}
