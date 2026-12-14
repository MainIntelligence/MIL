
#include <iostream>
#include "Parse/Tokenizer.h"
#include "Parse/TextFile.h"
#include "Parse/TokenIdent.h"


int main(int argc, char* argv[]) {
  if (argc != 2) { 
    std::cerr << "Usage: Prog Filename" << std::endl;
    return 1;
  }
  TextFile file(argv[1]);
  std::string text = file.GetString();

  Tokenizer tkzer(&text[0]);
  tkzer.Tokenize(0, text.size()); //The whole text is tokenized

  for (int i=0; i<tkzer.totalTokens(); i++) {
    std::string token = tkzer.getToken(i);
    TokenIdent ident (token);
    /*decide a course of action based on the type
      primitive type definition => push value to stack
      unary/binary operator => perform computations on stack
      keywords => special actions based on specific keyword
      enclosure => special meaning/actions based on surroundings
         -parentheses => around function name = call, otherwise modifies precedence
         -curly braces => defines body, loops/structures/etc.
    */
    //BEST WAY TO GET FROM IDENTIFIED TOKENS TO OPCODE SEQUENCES?
    //  convert everything to reverse polish notation to 
    //  solve the problem of parentheses and order of operations
    //  Only need parentheses for function calls
    
  }
  
  return 0;
}
