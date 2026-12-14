#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "OCGenerator.h"
#include "AST.h"
#include "Parser.h"

const char * textfilename = "test";

//We must handle forming the AST according to precedence & everything here
struct Parser {
  std::vector<char> text;
  
  void getText(const char *name) {
    std::ifstream file(name);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open the file." << std::endl;
        return;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    text = buffer.str();
    file.close();
  }
  
  void

};
int main() {
    ASTPool pool;
    Parser
    // Create expression nodes: 5 + 3
    NodeId lit5 = pool.createNode(LiteralExpr{5});
    NodeId lit3 = pool.createNode(LiteralExpr{3});
    NodeId addExpr = pool.createNode(BinaryOpExpr{'+', lit5, lit3});

    // Create declaration statement: var x = 5 + 3
    NodeId varDecl = pool.createNode(VarDeclStmt{"x", addExpr});

    // Generate pseudo-bytecode opcodes
    OCGenerator compiler(pool);
    compiler.generate(varDecl);

    std::cout << "Generated instruction count: " << compiler.getBytecode().size() << std::endl;
    return 0;
}

