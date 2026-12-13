# Adequate-C Grammar

This directory holds the formal grammar for Adequate-C and the analysis that shows it is **LL(1)**.

> **The grammar can change.** Adequate-C is still being developed. Productions may be added, removed or restructured as the language grows.

## Files

| File | Description |
| --- | --- |
| [`current_grammar.ebnf`](current_grammar.ebnf) | The grammar the language **uses today**. The parser follows this grammar. |
| [`proposed_grammar.ebnf`](proposed_grammar.ebnf) | The **future / proposed** grammar. It describes features that may be added later, such as imports, enums, generics and a `main` function. Nothing in this file is guaranteed to be implemented. |
| [`First_Follow_and_Selection_Sets.pdf`](First_Follow_and_Selection_Sets.pdf) | The First, Follow and Selection sets for every non-terminal in the current grammar. These sets show that the grammar is LL(1). |

## The parser and lexer are handwritten

Adequate-C does **not** use a parser generator (yacc, bison, ANTLR, etc.). The lexer (`src/lexer/`) and the parser (`src/parser/`) are both written by hand.

The parser is a **recursive-descent** parser based on `current_grammar.ebnf`. Roughly, each non-terminal becomes a parsing function. Each function looks at the current token (one token of lookahead) and picks a production using that production's Selection set. Because the grammar is LL(1), one token is always enough to make that choice, and the parser never has to backtrack.

When the grammar changes, the parser should be changed to match, and the sets below should be recomputed.

## Notation

The grammar files use a BNF-style notation:

- `<name>` is a **non-terminal**.
- A bare word or symbol (`func`, `if`, `{`, `;`, `ident`, `Int_lit`, ...) is a **terminal**.
- `::=` means "can be replaced by". A line that starts with `::=` under a rule is another alternative (production) for the same non-terminal.
- `ε` (epsilon) is the empty string. The non-terminal may match nothing at all.
- `$` (shown as `EOF` in the PDF) marks the end of the input.

### Terminals

Terminals are the basic symbols of the language: the **tokens** that the lexer produces. A terminal cannot be broken down further by the grammar. Examples: keywords (`func`, `return`, `while`), punctuation and operators (`{`, `;`, `+=`, `&&`), and token classes such as `ident`, `Int_lit`, `Decimal_lit`, `string_lit` and `char_lit`.

### Non-terminals

Non-terminals are named syntactic categories (`<Stmt>`, `<Expr>`, `<type>`, ...). They are defined by one or more productions made of terminals and other non-terminals. Parsing a non-terminal means expanding its productions until only terminals are left. The **start symbol** is `<program>`. Every valid Adequate-C source file is derived from it.

## What LL(1) means
A grammar is LL(1) if, for every non-terminal, the **Selection sets are not disjoint**. The First, Follow and Selection sets in the PDF are how we show this for Adequate-C.

LL(1) grammars cannot be left-recursive or ambiguous. This is why the grammar uses `-tail` non-terminals (for example `<additive-expression-tail>`). Those rules factor out common prefixes and remove left recursion, so the grammar can still describe operator precedence.

## First, Follow and Selection sets

### First set

`First(α)` is the set of terminals that can appear **first** in any string derived from `α`. If `α` can derive the empty string, `ε` is also in `First(α)`.

Computing First for a production `X ::= Y₁ Y₂ … Yₙ`:

1. If `Y₁` is a terminal, add `Y₁` to `First(X)` and stop.
2. If `Y₁` is a non-terminal, add `First(Y₁)` (without `ε`) to `First(X)`. If `Y₁` can derive `ε`, continue the same way with `Y₂`, then `Y₃`, and so on.
3. If every `Yᵢ` can derive `ε` (or the production is `X ::= ε`), add `ε` to `First(X)`.

Example: `First(<IfStmt>) = { if }`.

### Follow set

`Follow(A)` is the set of terminals that can appear **immediately after** the non-terminal `A` in some valid input. Follow sets matter only when `A` can derive `ε`. In that case the parser has to know which tokens tell it "this `A` is empty, move on".

Computing Follow sets (one per non-terminal):

1. Add `$` to the Follow set of the start symbol.
2. For each rule `X ::= α A β` where `A` is a non-terminal, add `First(β)` (without `ε`) to `Follow(A)`.
3. For each end rule `X ::= α A β`, add `Follow(X)` to `Follow(A)`. An end rule is one where `A` is at the end of the production (`β` is empty) or where `β` can derive `ε`.

Repeat rules 2 and 3 across all rules until no Follow set changes.

Here `α` and `β` stand for any sequences of terminals and/or non-terminals, and either one may be empty.

Example: `<param-list>` is always followed by `)` in `<prototype>`, so `Follow(<param-list>) = { ) }`.

### Selection set

The Selection set is computed **per production**. It is the set of lookahead tokens that tell the parser to use that production:

- For a normal production, the Selection set is its **First set**.
- For an empty (`ε`) production, the Selection set is the **Follow set** of the non-terminal.

(Strictly, if a production can be empty but can also start with tokens, its Selection set is both together: the First set without `ε`, plus the Follow set. In this grammar every production that can be empty is just `ε`, so the simple rule above is enough.)

**LL(1) condition:** for each non-terminal, the Selection sets of all its productions must be pairwise disjoint. If any two overlap, the parser would not know which production to choose with one token of lookahead, and the grammar would not be LL(1).

Example: `<IfStmt-tail>` has two productions:

- `<IfStmt-tail> ::= else <elseStmt>` has Selection set `{ else }`.
- `<IfStmt-tail> ::= ε` has Selection set `Follow(<IfStmt-tail>)`, which does not contain `else`.

The two sets are disjoint, so the parser takes the `else` branch only when it actually sees `else`.

## Status of the sets

The PDF is the **first version** of the First, Follow and Selection sets, and **it will be updated**. Some parts of it are behind `current_grammar.ebnf`
