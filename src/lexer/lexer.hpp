#pragma once

#include "diagnostics/diagnostics.hpp"
#include "token.hpp"
#include <cstddef>
#include <string>
#include <unordered_map>

namespace frontend {
class Lexer {
private:
	std::string source; // source code
	ErrorReporter &errors;
	size_t src_length;
	size_t position{0};
	size_t line{1};
	size_t column{1};
	char current;

	// Keyword map. A function-local static so a throwing initialization
	// happens on first use rather than before main().
	static const std::unordered_map<std::string, TokenType> &keywords() {
		static const std::unordered_map<std::string, TokenType> map = {
		    {"func", TokenType::FUNC},
		    {"var", TokenType::VAR},
		    {"infer", TokenType::INFER},
		    {"if", TokenType::IF},
		    {"else", TokenType::ELSE},
		    {"for", TokenType::FOR},
		    {"do", TokenType::DO},
		    {"while", TokenType::WHILE},
		    {"return", TokenType::RETURN},
		    {"break", TokenType::BREAK},
		    {"continue", TokenType::CONTINUE},

		    {"switch", TokenType::SWITCH},
		    {"case", TokenType::CASE},
		    {"default", TokenType::DEFAULT},

		    {"struct", TokenType::STRUCT},
		    {"enum", TokenType::ENUM},

		    {"const", TokenType::CONST},
		    {"static", TokenType::STATIC},

		    {"namespace", TokenType::NAMESPACE},
		    {"import", TokenType::IMPORT},

		    {"int", TokenType::INT},
		    {"float", TokenType::FLOAT},
		    {"double", TokenType::DOUBLE},
		    {"char", TokenType::CHAR},
		    {"bool", TokenType::BOOL},
		    {"void", TokenType::VOID},
		    {"string", TokenType::STRING},
		    {"true", TokenType::TRUE},
		    {"false", TokenType::FALSE},
		};
		return map;
	}

	void advance() noexcept;
	char peekNext() noexcept;
	void skipWhitespace() noexcept;
	void skipSingleLineComment() noexcept;
	void skipMultiLineComment();
	void skipTrivia();

	Token identifier();
	Token number();
	Token stringLit();
	Token charLit();

	Token makeToken(TokenType type, const std::string &lexme,
			size_t start_column);
	Token tokenize();

public:
	Lexer(std::string src, ErrorReporter &errors);
	~Lexer() = default;
	Lexer(const Lexer &) = delete;
	Lexer &operator=(const Lexer &) = delete;
	Lexer(Lexer &&) = delete;
	Lexer &operator=(Lexer &&) = delete;

	Token peek();
	Token get();
};

} // namespace frontend
