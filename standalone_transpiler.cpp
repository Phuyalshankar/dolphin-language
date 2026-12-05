#include "ast.hpp"
#include "checker.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

std::string generateCode(const std::unique_ptr<BlockStmt>& ast);

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: transpile <input.dolphin> <output.cpp>\n";
        return 1;
    }
    std::string in_path = argv[1];
    std::string out_path = argv[2];

    std::ifstream infile(in_path);
    if (!infile.is_open()) {
        std::cerr << "Cannot open " << in_path << "\n";
        return 1;
    }
    std::stringstream buf;
    buf << infile.rdbuf();
    std::string source = buf.str();

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    Parser parser(tokens, in_path);
    auto ast = parser.parse();

    StaticAnalyzer analyzer(in_path);
    analyzer.analyze(ast);

    std::string cpp = generateCode(ast);
    std::ofstream out(out_path);
    out << cpp;
    std::cout << "Successfully transpiled " << in_path << " -> " << out_path << "\n";
    return 0;
}
