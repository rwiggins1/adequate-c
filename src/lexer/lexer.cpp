#include "lexer.hpp"
#include "diagnostics/diagnostics.hpp"
#include "token.hpp"
#include <array>
#include <cctype>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

namespace frontend {
Lexer::Lexer(std::string src, ErrorReporter &errors)
    : source(std::move(src)), errors(errors), src_length(source.length()),

      current(source.empty() ? '\0' : source.at(0)) {}

void Lexer::advance() noexcept {
	if (current == '\n') {
		line++;
		column = 1;
	}
	else {
		column++;
	}

	position++;
	current = (position < src_length) ? source.at(position) : '\0';
}

char Lexer::peekNext() noexcept {
	return (position + 1 < src_length) ? source.at(position + 1) : '\0';
}

void Lexer::skipWhitespace() noexcept {
	while (position < src_length &&
	       isspace(static_cast<unsigned char>(current)) != 0) {
		advance();
	}
}

void Lexer::skipSingleLineComment() noexcept {
	advance(); // consume '/'
	advance(); // consume '/'

	while (position < src_length && current != '\n') {
		advance();
	}

	if (current == '\n') {
		advance();
	}
}

void Lexer::skipMultiLineComment() {
	size_t start_line = line;
	size_t start_column = column;

	advance(); // consume '/'
	advance(); // consume '*'

	while (position < src_length && (current != '*' || peekNext() != '/')) {
		advance();
	}

	if (position < src_length) {
		advance(); // consume '*'
		advance(); // consume '/'
	}
	else {
		errors.error("unterminated block comment", start_line,
			     start_column, ErrorPhase::LEXER);
	}
}

// Skip whitespace and comments in alternation
void Lexer::skipTrivia() {
	while (true) {
		skipWhitespace();

		if (current == '/' && peekNext() == '/') {
			skipSingleLineComment();
		}
		else if (current == '/' && peekNext() == '*') {
			skipMultiLineComment();
		}
		else {
			break;
		}
	}
}

// Determines identifier
Token Lexer::identifier() {
	size_t start_line = line;
	size_t start_column = column;

	std::string text;
	text += current;
	advance();

	while (std::isalnum(static_cast<unsigned char>(current)) != 0 ||
	       current == '_') {
		text += current;
		advance();
	}

	auto it = keywords().find(text);
	if (it != keywords().end()) {
		return {it->second, text, start_line, start_column};
	}
	return {TokenType::IDENT, text, start_line, start_column};
}

// Determines number
Token Lexer::number() {
	size_t start_line = line;
	size_t start_column = column;

	std::string text;
	text += current;
	advance();

	// Loops until the next character is not a digit
	while (std::isdigit(static_cast<unsigned char>(current)) != 0) {
		text += current;
		advance();
	}

	// check whether decimal
	if (current != '.') {
		return {TokenType::INT_LIT, text, start_line, start_column};
	}
	text += current;
	advance();

	if (std::isdigit(static_cast<unsigned char>(current)) == 0) {
		errors.error("expected a digit after '.' in number literal '" +
				 text + "'",
			     start_line, start_column, ErrorPhase::LEXER);
		return {TokenType::INVALID, text, start_line, start_column};
	}

	while (std::isdigit(static_cast<unsigned char>(current)) != 0) {
		text += current;
		advance();
	}
	return {TokenType::DECIMAL_LIT, text, start_line, start_column};
}

// Determine char literal
Token Lexer::charLit() {
	size_t start_line = line;
	size_t start_column = column;

	std::string text;
	text += current; // Opening '
	advance();

	if (current == '\'') {
		text += current;
		advance();
		errors.error("empty character literal", start_line,
			     start_column, ErrorPhase::LEXER);
		return {TokenType::INVALID, text, start_line, start_column};
	}

	// Regular character
	if (position < src_length) {
		text += current;
		advance();
	}

	// Check for more than one character
	if (current != '\'') {
		while (current != '\'' && position < src_length) {
			text += current;
			advance();
		}
		if (current == '\'') {
			text += current;
			advance();
			errors.error("character literal must contain exactly "
				     "one character",
				     start_line, start_column,
				     ErrorPhase::LEXER);
			return {TokenType::INVALID, text, start_line,
				start_column};
		}
		errors.error("unterminated char literal", start_line,
			     start_column, ErrorPhase::LEXER);
		return {TokenType::INVALID, text, start_line, start_column};
	}

	text += current; // Closing '
	advance();

	return {TokenType::CHAR_LIT, text, start_line, start_column};
}

// Determine string literal
Token Lexer::stringLit() {
	size_t start_line = line;
	size_t start_column = column;

	std::string text;
	text += current; // add open qoutes
	advance();

	while (current != '"' && position < src_length) {
		text += current;
		advance();
	}
	if (position >= src_length) {
		errors.error("unterminated string literal", start_line,
			     start_column, ErrorPhase::LEXER);
		return {TokenType::INVALID, text, start_line, start_column};
	}
	text += current; // add closing qoutes
	advance();
	return {TokenType::STRING_LIT, text, start_line, start_column};
}

// Constructs token
Token Lexer::makeToken(TokenType type, const std::string &lexme,
		       size_t start_column) {
	Token token(type, lexme, line, start_column);
	advance();
	return token;
}

namespace {
// Operators and delimiters. Longer ones come first so the first match is the
// longest (">>=" before ">>" before ">").
constexpr auto PUNCTUATORS =
    std::to_array<std::pair<std::string_view, TokenType>>({
	{"<<=", TokenType::LESS_LESS_EQUAL},
	{">>=", TokenType::GREATER_GREATER_EQUAL},
	{"++", TokenType::PLUS_PLUS},
	{"+=", TokenType::PLUS_EQUAL},
	{"--", TokenType::MINUS_MINUS},
	{"-=", TokenType::MINUS_EQUAL},
	{"->", TokenType::ARROW},
	{"*=", TokenType::STAR_EQUAL},
	{"/=", TokenType::SLASH_EQUAL},
	{"%=", TokenType::PERCENT_EQUAL},
	{"==", TokenType::EQUAL_EQUAL},
	{"!=", TokenType::EXCLAMATION_EQUAL},
	{">=", TokenType::GREATER_EQUAL},
	{">>", TokenType::GREATER_GREATER},
	{"<=", TokenType::LESS_EQUAL},
	{"<<", TokenType::LESS_LESS},
	{"&&", TokenType::AMPERSAND_AMPERSAND},
	{"&=", TokenType::AMPERSAND_EQUAL},
	{"||", TokenType::PIPE_PIPE},
	{"|=", TokenType::PIPE_EQUAL},
	{"^=", TokenType::CARET_EQUAL},
	{"::", TokenType::COLON_COLON},
	{"+", TokenType::PLUS},
	{"-", TokenType::MINUS},
	{"*", TokenType::STAR},
	{"/", TokenType::SLASH},
	{"%", TokenType::PERCENT},
	{"=", TokenType::EQUAL},
	{"!", TokenType::EXCLAMATION},
	{">", TokenType::GREATER},
	{"<", TokenType::LESS},
	{"&", TokenType::AMPERSAND},
	{"|", TokenType::PIPE},
	{"^", TokenType::CARET},
	{"~", TokenType::TILDE},
	{"@", TokenType::AT},
	{".", TokenType::DOT},
	{"?", TokenType::QUESTION},
	{":", TokenType::COLON},
	{";", TokenType::SEMICOLON},
	{",", TokenType::COMMA},
	{"[", TokenType::LBRACKET},
	{"]", TokenType::RBRACKET},
	{"(", TokenType::LPAREN},
	{")", TokenType::RPAREN},
	{"{", TokenType::LBRACE},
	{"}", TokenType::RBRACE},
    });

// An entry that starts with an earlier entry can never match, because the
// earlier one wins first: ">" before ">>=" would lex ">>=" as ">", ">", "=".
static_assert(
    [] {
	    for (const auto &[i, entry] : std::views::enumerate(PUNCTUATORS)) {
		    for (const auto &later :
			 PUNCTUATORS | std::views::drop(i + 1)) {
			    if (later.first.starts_with(entry.first)) {
				    return false;
			    }
		    }
	    }
	    return true;
    }(),
    "PUNCTUATORS: list a longer operator before any operator it starts with");
} // namespace

// Tokenizer
Token Lexer::tokenize() {
	if (std::isalpha(static_cast<unsigned char>(current)) != 0) {
		return identifier();
	}

	if (std::isdigit(static_cast<unsigned char>(current)) != 0) {
		return number();
	}

	if (current == '\'') {
		return charLit();
	}

	if (current == '"') {
		return stringLit();
	}

	const std::string_view rest = std::string_view(source).substr(position);
	for (const auto &[text, type] : PUNCTUATORS) {
		if (rest.starts_with(text)) {
			Token token(type, std::string(text), line, column);
			for (size_t i = 0; i < text.size(); ++i) {
				advance();
			}
			return token;
		}
	}

	errors.error("unexpected character '" + std::string(1, current) + "'",
		     line, column, ErrorPhase::LEXER);
	return makeToken(TokenType::INVALID, std::string(1, current), column);
}

Token Lexer::get() {
	skipTrivia();
	if (position >= src_length) {
		return {TokenType::T_EOF, "", line, column};
	}
	return tokenize();
}

} // namespace frontend
