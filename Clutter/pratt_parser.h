#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <memory>
#include <stdexcept>

// Node types for the Abstract Syntax Tree (AST)
enum class OpType { Add, Sub, Mul, Div, Number };

struct Node {
    OpType type;
    double value = 0.0;
    std::unique_ptr<Node> left = nullptr;
    std::unique_ptr<Node> right = nullptr;
    
    explicit Node(double val) : type(OpType::Number), value(val) {}
    Node(OpType t, std::unique_ptr<Node> l, std::unique_ptr<Node> r) 
        : type(t), left(std::move(l)), right(std::move(r)) {}
};

// Token types supported by our lexer
enum class TokenType { Num, Plus, Minus, Star, Slash, LParen, RParen, End };
struct Token {
    TokenType type;
    double val = 0.0;
};

class Lexer {
    std::string src;
    size_t pos = 0;
public:
    explicit Lexer(std::string s) : src(std::move(s)) {}
    
    Token next() {
        while (pos < src.size() && std::isspace(src[pos])) pos++;
        if (pos >= src.size()) return {TokenType::End, 0.0};
        
        char c = src[pos];
        if (std::isdigit(c) || c == '.') {
            size_t len = 0;
            double v = std::stod(&src[pos], &len);
            pos += len;
            return {TokenType::Num, v};
        }
        
        pos++;
        switch (c) {
            case '+': return {TokenType::Plus, 0.0};
            case '-': return {TokenType::Minus, 0.0};
            case '*': return {TokenType::Star, 0.0};
            case '/': return {TokenType::Slash, 0.0};
            case '(': return {TokenType::LParen, 0.0};
            case ')': return {TokenType::RParen, 0.0};
            default: throw std::runtime_error("Unexpected character encountered");
        }
    }
};

// Returns the left binding power (precedence) of a token
int get_binding_power(TokenType t) {
    switch (t) {
        case TokenType::Plus:  
        case TokenType::Minus: return 10;
        case TokenType::Star:  
        case TokenType::Slash: return 20;
        default: return 0; // Low binding power for parenthesis and structural items
    }
}

OpType to_op(TokenType t) {
    switch (t) {
        case TokenType::Plus:  return OpType::Add;
        case TokenType::Minus: return OpType::Sub;
        case TokenType::Star:  return OpType::Mul;
        default:               return OpType::Div;
    }
}

// Entirely iterative, stack-based parser
std::unique_ptr<Node> parse(std::string expression) {
    Lexer lexer(std::move(expression));
    
    std::vector<std::unique_ptr<Node>> nodes; // Value/AST node stack
    std::vector<TokenType> ops;               // Operator stack frame tracker
    
    // Lambda to pop two operands and an operator, combined into an AST frame
    auto reduce = [&nodes, &ops]() {
        if (nodes.size() < 2 || ops.empty()) {
            throw std::runtime_error("Malformed expression syntax");
        }
        auto right = std::move(nodes.back()); nodes.pop_back();
        auto left = std::move(nodes.back()); nodes.pop_back();
        TokenType op = ops.back(); ops.pop_back();
        
        nodes.push_back(std::make_unique<Node>(to_op(op), std::move(left), std::move(right)));
    };
    
    Token tok = lexer.next();
    
    while (tok.type != TokenType::End || !ops.empty()) {
        if (tok.type == TokenType::Num) {
            // Push immediate value nodes right away
            nodes.push_back(std::make_unique<Node>(tok.val));
            tok = lexer.next();
        } 
        else if (tok.type == TokenType::LParen) {
            // Scope boundaries reset binding priorities locally
            ops.push_back(tok.type);
            tok = lexer.next();
        } 
        else if (tok.type == TokenType::RParen) {
            // Collapse stack frame back to the opening parenthesis
            if (!ops.empty() && ops.back() == TokenType::LParen) {
                ops.pop_back(); // Match found, consume '('
                tok = lexer.next();
            } else if (!ops.empty()) {
                reduce();
            } else {
                throw std::runtime_error("Mismatched closing parenthesis");
            }
        } 
        else {
            // Handle binary operators by comparing current vs previous binding power
            int current_bp = get_binding_power(tok.type);
            int active_bp = ops.empty() ? 0 : get_binding_power(ops.back());
            
            if (tok.type != TokenType::End && current_bp > active_bp) {
                ops.push_back(tok.type);
                tok = lexer.next();
            } else {
                // If token has lower/equal priority (or we hit End), collapse top of stack
                reduce();
            }
        }
    }
    
    if (nodes.size() != 1) {
        throw std::runtime_error("Incomplete expression parsing state");
    }
    return std::move(nodes.back());
}

// Utility printer to verify tree construction
void print_ast(const Node* node) {
    if (!node) return;
    if (node->type == OpType::Number) {
        std::cout << node->value;
        return;
    }
    std::cout << "(";
    print_ast(node->left.get());
    switch (node->type) {
        case OpType::Add: std::cout << " + "; break;
        case OpType::Sub: std::cout << " - "; break;
        case OpType::Mul: std::cout << " * "; break;
        case OpType::Div: std::cout << " / "; break;
        default: break;
    }
    print_ast(node->right.get());
    std::cout << ")";
}

