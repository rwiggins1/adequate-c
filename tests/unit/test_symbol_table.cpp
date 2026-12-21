#include "semantics/symbol_table.hpp"
#include "types/type.hpp"
#include "gtest/gtest.h"
#include <string>

using namespace frontend;
using sema::Symbol;
using sema::SymbolKind;
using sema::SymbolTable;

TEST(SymbolTable, StartsInGlobalScopeWithPrintBuiltIn) {
	SymbolTable table;

	ASSERT_NE(table.getGlobalScope(), nullptr);
	EXPECT_EQ(table.getCurrentScope(), table.getGlobalScope());
	EXPECT_EQ(table.getGlobalScope()->parent, nullptr);

	const Symbol *print = table.lookup("print");
	ASSERT_NE(print, nullptr);
	EXPECT_EQ(print->name, "print");
	EXPECT_EQ(print->kind, SymbolKind::Function);
}

TEST(SymbolTable, DeclareStoresAllFields) {
	SymbolTable table;
	types::IntType int_type;
	Symbol symbol{.name = "x",
		      .type = &int_type,
		      .kind = SymbolKind::Parameter,
		      .used = true,
		      .isConst = true,
		      .isStatic = true,
		      .line = 3,
		      .column = 7};
	ASSERT_TRUE(table.declare(symbol));

	const Symbol *found = table.lookup("x");
	ASSERT_NE(found, nullptr);
	EXPECT_EQ(found->name, "x");
	EXPECT_EQ(found->type, &int_type);
	EXPECT_EQ(found->kind, SymbolKind::Parameter);
	EXPECT_TRUE(found->used);
	EXPECT_TRUE(found->isConst);
	EXPECT_TRUE(found->isStatic);
	EXPECT_EQ(found->line, 3);
	EXPECT_EQ(found->column, 7);
}

TEST(SymbolTable, LookupUndeclaredReturnsNull) {
	SymbolTable table;
	table.enterScope();

	EXPECT_EQ(table.lookup("missing"), nullptr);
	EXPECT_EQ(table.lookupLocal("missing"), nullptr);
}

TEST(SymbolTable, RedeclarationInSameScopeFails) {
	SymbolTable table;
	Symbol first{.name = "x", .line = 1};
	Symbol second{.name = "x", .kind = SymbolKind::Function, .line = 2};
	ASSERT_TRUE(table.declare(first));
	EXPECT_FALSE(table.declare(second));

	// The original declaration is kept
	const Symbol *found = table.lookup("x");
	ASSERT_NE(found, nullptr);
	EXPECT_EQ(found->kind, SymbolKind::Variable);
	EXPECT_EQ(found->line, 1);

	// The rejected symbol is not moved from, so callers can report it
	EXPECT_EQ(second.name, "x");
}

TEST(SymbolTable, RedeclaringPrintInGlobalScopeFails) {
	SymbolTable table;
	Symbol print{.name = "print"};
	EXPECT_FALSE(table.declare(print));
}

TEST(SymbolTable, EnterAndExitScope) {
	SymbolTable table;
	const sema::Scope *global = table.getGlobalScope();

	table.enterScope();
	const sema::Scope *outer = table.getCurrentScope();
	EXPECT_NE(outer, global);
	EXPECT_EQ(outer->parent, global);

	table.enterScope();
	EXPECT_EQ(table.getCurrentScope()->parent, outer);
	EXPECT_EQ(table.getGlobalScope(), global);

	table.exitScope();
	EXPECT_EQ(table.getCurrentScope(), outer);
	table.exitScope();
	EXPECT_EQ(table.getCurrentScope(), global);
}

TEST(SymbolTable, ExitGlobalScopeIsNoOp) {
	SymbolTable table;
	table.exitScope();

	EXPECT_EQ(table.getCurrentScope(), table.getGlobalScope());
	EXPECT_NE(table.lookup("print"), nullptr);
}

TEST(SymbolTable, LookupWalksParentsButLookupLocalDoesNot) {
	SymbolTable table;
	Symbol symbol{.name = "x"};
	ASSERT_TRUE(table.declare(symbol));
	const Symbol *declared = table.lookupLocal("x");
	ASSERT_NE(declared, nullptr);

	table.enterScope();
	table.enterScope();
	EXPECT_EQ(table.lookup("x"), declared);
	EXPECT_EQ(table.lookupLocal("x"), nullptr);
}

TEST(SymbolTable, InnerScopeShadowsOuter) {
	SymbolTable table;
	Symbol outer{.name = "x", .line = 1};
	Symbol inner{.name = "x", .line = 2};
	ASSERT_TRUE(table.declare(outer));

	table.enterScope();
	ASSERT_TRUE(table.declare(inner));
	const Symbol *found = table.lookup("x");
	ASSERT_NE(found, nullptr);
	EXPECT_EQ(found->line, 2);
	EXPECT_EQ(table.lookupLocal("x"), found);

	table.exitScope();
	found = table.lookup("x");
	ASSERT_NE(found, nullptr);
	EXPECT_EQ(found->line, 1);
}

TEST(SymbolTable, SymbolsAreNotVisibleOutsideTheirScope) {
	SymbolTable table;
	table.enterScope();
	Symbol symbol{.name = "x"};
	ASSERT_TRUE(table.declare(symbol));
	table.exitScope();
	EXPECT_EQ(table.lookup("x"), nullptr);

	// A sibling scope starts empty
	table.enterScope();
	EXPECT_EQ(table.lookup("x"), nullptr);
}

TEST(SymbolTable, SymbolPointersStayValid) {
	SymbolTable table;
	table.enterScope();
	Symbol symbol{.name = "x", .line = 5};
	ASSERT_TRUE(table.declare(symbol));
	const Symbol *found = table.lookup("x");
	ASSERT_NE(found, nullptr);

	// Enough declarations to rehash the map, then leave the scope
	for (int i = 0; i < 100; ++i) {
		Symbol filler{.name = "v" + std::to_string(i)};
		ASSERT_TRUE(table.declare(filler));
	}
	EXPECT_EQ(table.lookup("x"), found);
	table.exitScope();

	EXPECT_EQ(found->name, "x");
	EXPECT_EQ(found->line, 5);
}
