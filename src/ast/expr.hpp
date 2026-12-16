#pragma once

#include <ast/ast.hpp>
#include <ast/visitor.hpp>
#include <cstdint>
#include <memory>

namespace frontend::ast {

class IntegerLiteralAST : public ExprAST {
	std::int32_t value;

public:
	explicit IntegerLiteralAST(std::int32_t val);
	[[nodiscard]] std::int32_t getValue() const noexcept { return value; }
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

class DecimalLiteralAST : public ExprAST {
	double value;
	std::string lexeme;

public:
	DecimalLiteralAST(double val, std::string lexeme);
	[[nodiscard]] double getValue() const noexcept { return value; }
	[[nodiscard]] const std::string &getLexeme() const noexcept {
		return lexeme;
	}
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

class StringLiteralAST : public ExprAST {
	std::string value;

public:
	explicit StringLiteralAST(std::string value);
	[[nodiscard]] std::string getValue() const { return value; };
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

class CharLiteralAST : public ExprAST {
	char value;

public:
	explicit CharLiteralAST(const char &value);
	[[nodiscard]] char getValue() const noexcept { return value; }
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

class BoolLiteralAST : public ExprAST {
	bool value;

public:
	explicit BoolLiteralAST(bool value);
	[[nodiscard]] bool getValue() const noexcept { return value; }
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

enum class UnaryOp : uint8_t {
	AND,
	MUL,
	PLUS,
	MINUS,
	NOT,
	BIT_NOT,
	POST_INCREMENT,
	POST_DECREMENT,
};

class UnaryExprAST : public ExprAST {
	UnaryOp op;
	std::unique_ptr<ExprAST> operand;

public:
	UnaryExprAST(UnaryOp op, std::unique_ptr<ExprAST> operand);
	[[nodiscard]] UnaryOp getOperator() const noexcept { return op; }
	[[nodiscard]] ExprAST *getOperand() const { return operand.get(); }
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

enum class BinaryOp : uint8_t {
	ADD,
	SUB,
	MUL,
	DIV,
	MOD,
	EQ,
	NEQ,
	LT,
	GT,
	LE,
	GE,
	AND,
	OR,
	BIT_AND,
	BIT_OR,
	BIT_XOR,
	SHL,
	SHR,
};

class BinaryExprAST : public ExprAST {
	BinaryOp op;
	std::unique_ptr<ExprAST> lhs, rhs;

public:
	BinaryExprAST(BinaryOp op, std::unique_ptr<ExprAST> lhs,
		      std::unique_ptr<ExprAST> rhs);

	[[nodiscard]] BinaryOp getOperator() const noexcept { return op; }
	[[nodiscard]] ExprAST *getLhs() const { return lhs.get(); }
	[[nodiscard]] ExprAST *getRhs() const { return rhs.get(); }
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

class TernaryExprAST : public ExprAST {
	std::unique_ptr<ExprAST> condition, thenBranch, elseBranch;

public:
	TernaryExprAST(std::unique_ptr<ExprAST> condition,
		       std::unique_ptr<ExprAST> thenBranch,
		       std::unique_ptr<ExprAST> elseBranch);

	[[nodiscard]] ExprAST *getCondition() const { return condition.get(); }
	[[nodiscard]] ExprAST *getThenBranch() const {
		return thenBranch.get();
	}
	[[nodiscard]] ExprAST *getElseBranch() const {
		return elseBranch.get();
	}
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

class VariableExprAST : public ExprAST {
	QualifiedName name;

public:
	explicit VariableExprAST(std::string name);
	explicit VariableExprAST(QualifiedName name);
	[[nodiscard]] std::string getName() const { return name.name; }
	[[nodiscard]] const QualifiedName &getQualifiedName() const noexcept {
		return name;
	}
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

class CallExprAST : public ExprAST {
	std::unique_ptr<ExprAST> callee;
	std::vector<std::unique_ptr<ExprAST>> args;

public:
	CallExprAST(std::unique_ptr<ExprAST> callee,
		    std::vector<std::unique_ptr<ExprAST>> args);
	[[nodiscard]] ExprAST *getCallee() const noexcept {
		return callee.get();
	}
	[[nodiscard]] const std::vector<std::unique_ptr<ExprAST>> &
	getArgs() const {
		return args;
	}
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

// base[index]
class IndexExprAST : public ExprAST {
	std::unique_ptr<ExprAST> base, index;

public:
	IndexExprAST(std::unique_ptr<ExprAST> base,
		     std::unique_ptr<ExprAST> index);
	[[nodiscard]] ExprAST *getBase() const noexcept { return base.get(); }
	[[nodiscard]] ExprAST *getIndex() const noexcept { return index.get(); }
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

// object.member
class MemberExprAST : public ExprAST {
	std::unique_ptr<ExprAST> object;
	std::string member;

public:
	MemberExprAST(std::unique_ptr<ExprAST> object, std::string member);
	[[nodiscard]] ExprAST *getObject() const noexcept {
		return object.get();
	}
	[[nodiscard]] const std::string &getMember() const noexcept {
		return member;
	}
	void accept(ASTVisitor &v) override { v.visit(*this); }
};

} // namespace frontend::ast
