#include "ast/printer.hpp"
#include "diagnostics/diagnostics.hpp"
#include "lexer/lexer.hpp"
#include "parser/parser.hpp"

#include <cstddef>
#include <fstream>
#include <iostream>
#include <ranges>
#include <span>
#include <sstream>
#include <string>
#include <string_view>

namespace {
void printUsage() { std::cerr << "usage: adq [--dump-ast] <filename>\n"; }
} // namespace

int main(int argc, char **argv) {
	bool dump_ast = false;
	const char *filename = nullptr;

	const auto args = std::span(argv, static_cast<std::size_t>(argc)) |
			  std::views::drop(1);
	for (const char *arg : args) {
		if (std::string_view(arg) == "--dump-ast") {
			dump_ast = true;
		}
		else if (filename == nullptr) {
			filename = arg;
		}
		else {
			printUsage();
			return 1;
		}
	}

	if (filename == nullptr) {
		printUsage();
		return 1;
	}

	std::ifstream file(filename);
	if (!file) {
		std::cerr << "adq: cannot open file '" << filename << "'\n";
		return 1;
	}
	std::stringstream buffer;
	buffer << file.rdbuf();
	std::string source = buffer.str();

	frontend::ErrorReporter errors;
	errors.setFilename(filename);
	frontend::Lexer lexer(source, errors);
	frontend::Parser parser(lexer, errors);

	auto program = parser.parseProgram();

	if (errors.hasErrors() || program == nullptr) {
		errors.printAll();
		return 1;
	}

	if (dump_ast) {
		frontend::ast::ASTPrinter printer(std::cout);
		printer.print(*program);
	}
	return 0;
}
