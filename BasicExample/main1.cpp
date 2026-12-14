#include <iostream>
#include <unordered_map>
#include <string>
#include <vector>
#include <functional> // Required for std::function

//Need a way to map strings to opcodes to compile to machine code
//from 8 to 64 bit operations {8,16,32,64} = 4 codes for each op (last 2 bits);

int madd(int a, int b) { return a + b; }
int msub(int a, int b) { return a - b; }
int mmul(int a, int b) { return a * b; }
int mdiv(int a, int b) { return a / b; }

int main(int argc, char* argv[]) {

   std::unordered_map<std::string, int> opMap;
   
   //skip first 4
   opMap["add"] = 4;
   opMap["add32"] = 5;
   opMap["add16"] = 6;
   opMap["add8"] = 7;
   
   opMap["sub"] = 8;
   opMap["sub32"] = 9;
   opMap["sub16"] = 10;
   opMap["sub8"] = 11;
   
   opMap["mul"] = 12;
   opMap["mul32"] = 13;
   opMap["mul16"] = 14;
   opMap["mul8"] = 15;
   
   opMap["div"] = 16;
   opMap["div32"] = 17;
   opMap["div16"] = 18;
   opMap["div8"] = 19;
   
   std::vector<std::function<int(int, int)>> ops;
   ops.push_back(madd);
   ops.push_back(msub);
   ops.push_back(mmul);
   ops.push_back(mdiv);
   
   std::vector<int> stk;
   
   if (argc != 4) { return -1; }
   auto it = opMap.find(argv[1]);
   if (it == opMap.end()) { 
     std::cout << argv[1] << " is an invalid operation"; 
     return 0;
   }
   int op = it->second;
   stk.push_back( (ops[op/4 - 1])(std::stoi(argv[2]), std::stoi(argv[3])) );
   std::cout << stk[0] << std::endl;
   return 0;
}
