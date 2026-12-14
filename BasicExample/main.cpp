#include <iostream>
#include <unordered_map>
#include <string>
#include <vector>
#include <functional> // Required for std::function

//Need a way to map strings to opcodes to compile to machine code
//from 8 to 64 bit operations {8,16,32,64} = 4 codes for each basic op (last 2 bits);

//All functions must have same signature void(), all operation is internal
std::vector<int> stk;
std::vector<int> opstk;

void madd() { 
    int b = stk.back(); stk.pop_back();
    int a = stk.back(); stk.pop_back();
    stk.push_back(a + b);
}
void msub() { 
    int b = stk.back(); stk.pop_back();
    int a = stk.back(); stk.pop_back();
    stk.push_back(a - b);
}
void mmul() { 
    int b = stk.back(); stk.pop_back();
    int a = stk.back(); stk.pop_back();
    stk.push_back(a * b);
}
void mdiv() { 
    int b = stk.back(); stk.pop_back();
    int a = stk.back(); stk.pop_back();
    stk.push_back(a / b);
}

std::unordered_map<std::string, int> op_syms;
std::vector<std::function<void()>> ops = {madd, msub, mmul, mdiv};

void collapse() {
  if (!opstk.empty()) {
    ops[opstk.back()]();
    opstk.pop_back();
  }
}
//Very (overly) simple, works to simplify the precedence calculation for our operators
int oplevel(int opv) { return opv >> 1; }
//Check if this operation has lower precedence that our last once (then we evaluate current stack)
bool should_collapse(int opv) { return opstk.size() > 0 && oplevel(opv) <= oplevel(opstk.back()); }

int main(int argc, char* argv[]) {
   //note: using 'x' instead of '*' so terminal intercept the operator
   op_syms["+"] = 0; op_syms["-"] = 1; op_syms["x"] = 2; op_syms["/"] = 3;
   
   if (argc < 4) { return -1; }
   
   
   //This version uses the form of an actual parser (without error checking)
   int i = 1;
   for (i = 1; i < argc; i++) {
     //check if we're seeing a numeric string, push it onto the stack if so
     if (std::isdigit(argv[i][0])) {
       stk.push_back( std::stoi(argv[i]) );
     } else {
     //Assume its an operator 
     //Normally there's more to check (if we got a type definition, etc.)
     //We can also make assumptions about what comes next by what came before, but not now
       auto it = op_syms.find(argv[i]);
       if (it != op_syms.end()) {
         while (should_collapse(it->second)) { 
           collapse(); 
         }
         opstk.push_back(it->second);
       }
     }
   }
   //uses the last op on the stack to perform its operation
   while (!opstk.empty()) {
     collapse();
   }
   if (!stk.empty()) {
    std::cout << stk.back() << std::endl;
   }
    return 0;
}
