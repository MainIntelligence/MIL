#pragma once
#include <vector>
#include <iostream>
#include <cstdlib>
#include <cstring>
#include "OCS.h"
#include "Structure/Object.h"
#include "Structure/EObject.h"
#include "EmbeddedData.h"
#include "typing.h"

/*IMPLEMENTING OPCODE EXECUTION HERE*/
/*
struct StackFrame {
  
};
*/

/*Instead having many instructions for each primitive type, 
  we just have mov and load functions for each type, 
  and use 64-bit internally for operations
  MOVING FROM: LITERALS (embedded), POINTERS, LOCAL VARIABLES
    VM needs access to local variables (everything in the program)
*/

//This handles frame-local variables, SM handles temporary/operational variables

struct StackFrame : public Function {
  intptr_t return_i = 0; //where we left off in previous function
  StackFrame(bv_t *ed) : Function(ed) {}
};

/*SM: ****************************************************************
  ctor takes the initial (main) code string
  void main() executes the code by calling void Execute() continuously 
*********************************************************************/
struct SM {
  EmbeddedData bin;
  Frame mf;
  std::vector<StackFrame> callstk;
  std::vector<intptr_t> stk;

  bool done = false;
  
  intptr_t i = 0;
  op_t* code;
  
  //Stops the program if the binary couldn't be loaded (Frame needs real data)
  static bv_t* Loaded(bv_t* p) {
    if (p == nullptr) {
      std::cerr << "No program loaded" << std::endl;
      std::exit(1);
    }
    return p;
  }

  SM(const char* fname = BinaryName) : bin(fname), mf(Loaded(bin.Data())), 
    callstk(), stk(), i{0} {
    callstk.push_back(StackFrame(mf.exec)); //main function
    code = F().exec;
  }
  //The function currently executing (its locals live in the call stack)
  StackFrame& F() { return callstk.back(); }
  //Use the current index and a shift to get a word (op_t) from the code
  //  (using literals to modify certain instructions)
  op_t V(int sh = 0) { return code[i + sh]; }
  //*** Utility: get the reverse (indexed) stack value ***
  intptr_t& get_RSV(int i) { return *(stk.end() - i); } 
  //*** Utility: remove the stack top and return it ***
  intptr_t PopV() { intptr_t v = stk.back(); stk.pop_back(); return v; }
  
  //NOP Needs no implementation
  void Quit() { done = true; }
  
  /*STACK MANAGEMENT*/
  //Simply putting a new value into the stack, change it with Load or Math ops
  void Push() { stk.push_back(0); }
  void PushV() { i++; stk.push_back(V()); }
  void PushL() { //operand is 4 words holding an 8 byte value
    int64_t v;
    std::memcpy(&v, code + i + 1, sizeof(v));
    i += sizeof(v) / sizeof(op_t);
    stk.push_back(v);
  }
  void PushD() { i++; //operand: N, then N words of data, which we skip
    op_t n = V();
    stk.push_back(reinterpret_cast<intptr_t>(code + i + 1));
    i += n;
  }
  void Pop() { stk.pop_back(); }
  void Dup() { stk.push_back(stk.back()); }
  
  /*CONTROL FLOW*/
  void JumpFwd() { i++; i += V(); }
  void JumpBack() { i++; i -= V(); }

  //Jumping if 0 makes it work well with loop conditions
  //  The condition is always popped. Offsets count from the next instruction
  void JumpCondFwd() { i++; op_t off = V();
    if (PopV() == 0) { i += off; }
  }
  void JumpCondBack() { i++; op_t off = V();
    if (PopV() == 0) { i -= off; }
  }
  void Call() { i++;
    //Use the next word as an index for the function in Frame
    callstk.back().return_i = i;
    callstk.push_back(StackFrame(mf.GetFuncPointer(V())));
    i = -1;
    code = F().exec;
  }

  void Ret() {
    callstk.pop_back();
    i = F().return_i;
    code = F().exec;
  }
  
  void Move() { 
    i += 2;
    get_RSV(V(-1)) = get_RSV(V());
  }
  void Swap() {
    i += 2;
    intptr_t tv = get_RSV(V(-1));
    get_RSV(V(-1)) = get_RSV(V());
    get_RSV(V()) = tv;
  }
  void LoadF() { i++;
    //use the type information to cast the indexed frame object to an int
    stk.push_back( mf.GetObject(V()).Bigify() );
  }
  void LoadL() { i++;
    stk.push_back( F().GetObject(V()).Bigify() );
  }
  void StoreF() { i++;
    mf.GetObject(V()).mod(PopV());
  }
  void StoreL() { i++;
    F().GetObject(V()).mod(PopV());
  }
  void IncF() { i++;
    Object o = mf.GetObject(V());
    o.mod(o.Bigify() + 1);
  }
  void DecF() { i++;
    Object o = mf.GetObject(V());
    o.mod(o.Bigify() - 1);
  }
  void IncL() { i++;
    Object o = F().GetObject(V());
    o.mod(o.Bigify() + 1);
  }
  void DecL() { i++;
    Object o = F().GetObject(V());
    o.mod(o.Bigify() - 1);
  }
  //Addresses of objects (pointers are real addresses on the stack)
  void AddrF() { i++; stk.push_back(reinterpret_cast<intptr_t>(mf.of.Get(V()))); }
  void AddrL() { i++; stk.push_back(reinterpret_cast<intptr_t>(F().Get(V()))); }
  //Through a pointer, the operand is the type code of what's there
  void LoadP() { i++;
    bv_t* p = reinterpret_cast<bv_t*>(PopV());
    stk.push_back(MakeBig(ty_t(V()), p));
  }
  void StoreP() { i++;
    intptr_t v = PopV();
    bv_t* p = reinterpret_cast<bv_t*>(PopV());
    modify(ty_t(V()), p, v);
  }
  void IncP() { i++;
    bv_t* p = reinterpret_cast<bv_t*>(PopV());
    modify(ty_t(V()), p, MakeBig(ty_t(V()), p) + 1);
  }
  void DecP() { i++;
    bv_t* p = reinterpret_cast<bv_t*>(PopV());
    modify(ty_t(V()), p, MakeBig(ty_t(V()), p) - 1);
  }
  void Copy() { i++;
    bv_t* src = reinterpret_cast<bv_t*>(PopV());
    bv_t* dst = reinterpret_cast<bv_t*>(PopV());
    std::memmove(dst, src, V());
  }
  void ZeroF() { i++; std::memset(mf.of.Get(V()), 0, mf.of.Size(V())); }
  void ZeroL() { i++; std::memset(F().Get(V()), 0, F().Size(V())); }
  
  /*BINARY OPS: pop the right operand, replace the left with the result*/
  void Leq() { intptr_t r = PopV(); stk.back() = stk.back() <= r; }
  void Geq() { intptr_t r = PopV(); stk.back() = stk.back() >= r; }
  void Lt() { intptr_t r = PopV(); stk.back() = stk.back() < r; }
  void Gt() { intptr_t r = PopV(); stk.back() = stk.back() > r; }
  void Eq() { intptr_t r = PopV(); stk.back() = stk.back() == r; }
  void Neq() { intptr_t r = PopV(); stk.back() = stk.back() != r; }
  
  void Add() { intptr_t r = PopV(); stk.back() += r; }
  void Sub() { intptr_t r = PopV(); stk.back() -= r; }
  void Mul() { intptr_t r = PopV(); stk.back() *= r; }
  void Div() { intptr_t r = PopV(); stk.back() /= r; }
  void Rem() { intptr_t r = PopV(); stk.back() %= r; }
  void And() { intptr_t r = PopV(); stk.back() &= r; }
  void Or() { intptr_t r = PopV(); stk.back() |= r; }
  void Xor() { intptr_t r = PopV(); stk.back() ^= r; }
  void Shl() { intptr_t r = PopV(); stk.back() <<= r; }
  void Shr() { intptr_t r = PopV(); stk.back() >>= r; }
  void Elem() { i++; intptr_t r = PopV(); stk.back() += r * V(); }
  void AddV() { i++; stk.back() += V(); }
  void SubV() { i++; stk.back() -= V(); }
  
  /*UNARY OPS: change the stack top in place*/
  void Neg() { stk.back() = -stk.back(); }
  void LNot() { stk.back() = !stk.back(); }
  void BNot() { stk.back() = ~stk.back(); }
  
  /*OUTPUT*/
  void OutV() { std::cout << PopV() << std::endl; }
  void OutC() { std::cout << char(PopV()); }
  void OutS() { std::cout << reinterpret_cast<const char*>(PopV()); }
  
  void Execute() { 
    switch(static_cast<OC>(code[i])) {
      case OC::NOP: break;
      case OC::QUIT: Quit(); break;
    
      case OC::PUSH: Push(); break;
      case OC::PUSHV: PushV(); break;
      case OC::PUSHL: PushL(); break;
      case OC::PUSHD: PushD(); break;
      case OC::POP: Pop(); break;
      case OC::DUP: Dup(); break;
      
      case OC::JMPF: JumpFwd(); break;
      case OC::JMPB: JumpBack(); break;
      case OC::JCCF: JumpCondFwd(); break;
      case OC::JCCB: JumpCondBack(); break;
      case OC::CALL: Call(); break;
      case OC::RET: Ret(); break;
      
      case OC::MOV: Move(); break;
      case OC::SWAP: Swap(); break;
      case OC::LOADF: LoadF(); break;
      case OC::LOADL: LoadL(); break;
      case OC::STOF: StoreF(); break;
      case OC::STOL: StoreL(); break;
      case OC::INCF: IncF(); break;
      case OC::DECF: DecF(); break;
      case OC::INCL: IncL(); break;
      case OC::DECL: DecL(); break;
      case OC::ADDRF: AddrF(); break;
      case OC::ADDRL: AddrL(); break;
      case OC::LOADP: LoadP(); break;
      case OC::STOP: StoreP(); break;
      case OC::INCP: IncP(); break;
      case OC::DECP: DecP(); break;
      case OC::COPY: Copy(); break;
      case OC::ZEROF: ZeroF(); break;
      case OC::ZEROL: ZeroL(); break;
      
      case OC::LEQ: Leq(); break;
      case OC::GEQ: Geq(); break;
      case OC::LT: Lt(); break;
      case OC::GT: Gt(); break;
      case OC::EQ: Eq(); break;
      case OC::NEQ: Neq(); break;
      
      case OC::ADD: Add(); break;
      case OC::SUB: Sub(); break;
      case OC::MUL: Mul(); break;
      case OC::DIV: Div(); break;
      case OC::REM: Rem(); break;
      case OC::AND: And(); break;
      case OC::OR:  Or(); break;
      case OC::XOR: Xor(); break;
      case OC::SHL: Shl(); break;
      case OC::SHR: Shr(); break;
      case OC::ELEM: Elem(); break;
      case OC::ADDV: AddV(); break;
      case OC::SUBV: SubV(); break;
      case OC::NEG: Neg(); break;
      case OC::LNOT: LNot(); break;
      case OC::BNOT: BNot(); break;
      
      case OC::OUTV: OutV(); break;
      case OC::OUTC: OutC(); break;
      case OC::OUTS: OutS(); break;

      default:
        std::cerr << "Unknown opcode " << int(code[i]) << " at " << i << std::endl;
        Quit(); break;
    }
    i++;
  }
  //The main loop
  void main() {
    while (!done) {
      Execute();
    }
  }
};

