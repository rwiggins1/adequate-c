#pragma once

#include "ast/ast.hpp"
#include "ast/printer.hpp"
#include "diagnostics/diagnostics.hpp"
#include "gtest/gtest.h"
#include <concepts>
#include <sstream>
#include <string>
#include <typeinfo>

// Checked downcast for tests: asserts the node is of type T and returns it.
// The derived_from constraint rejects casts across unrelated hierarchies
// at compile time, where a raw dynamic_cast would compile and silently yield
// nullptr at runtime.
template <typename T, typename U>
	requires std::derived_from<T, U>
T *expectNode(U *node) {
	auto *typed = dynamic_cast<T *>(node);
	EXPECT_NE(typed, nullptr)
	    << "expected node of type " << typeid(T).name();
	return typed;
}

// The node's ASTPrinter output, for checking a whole tree at once.
inline std::string dump(frontend::ast::ASTNode &node) {
	std::ostringstream out;
	frontend::ast::ASTPrinter(out).print(node);
	return out.str();
}

// Checks that one mistake gave exactly one error, with this exact text.
inline void expectOnlyError(const frontend::ErrorReporter &errors,
			    const std::string &message,
			    const std::string &src) {
	ASSERT_EQ(errors.getErrorCount(), 1) << src;
	EXPECT_EQ(errors.getErrors()[0].message, message) << src;
}
