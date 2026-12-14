
#include "Parse/Tokenizer.h"
#include "Parse/TextFile.h"
#include <iostream>

int main(int argc, char* argv[]) {
  if (argc != 2) { 
    std::cerr << "Usage: Prog Filename" << std::endl;
    return 1;
  }
  TextFile file(argv[1]);
  std::string text = file.GetString();
  Tokenizer tkzer(&text[0]);
  tkzer.Tokenize(0, text.size()); //The whole text
  std::string tseq = "";
  for (int i=0; i<tkzer.totalTokens() - 1; i++) {
    tseq += tkzer.getToken(i); tseq += ", ";
  }
  tseq += tkzer.getToken(tkzer.totalTokens() - 1);
  std::cout << tseq << std::endl;
  return 0;
}
