#pragma once
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Verifier.h>
#include "lexer.hpp"
#include "parser.hpp"
#include "typechecker.hpp"

struct tv{
  llvm::Value* v; // normal variable assignment int x = 3; // also used for variable lookup etc
  type t;
};
struct Addr{
  llvm::Value* ptr; // address of a variable &x
  type t;
};
struct Var{
  llvm::Value* ptr; // same as tv but is for normal operations
  type t;
};
//LLVMContext
//  Module
//     GlobalVariable
//     Function
//        BasicBlock
//           Instruction


struct LLVMGen {
    llvm::LLVMContext ctx; // context
    llvm::Module mod{"cease", ctx}; // module
    llvm::IRBuilder<> b{ctx}; // builder (b)
    std::unordered_map<std::string, llvm::StructType*> structs; // a hashmap of structs with names
    std::unordered_map<std::string, llvm::Function*> fns; // a hashmap of functions with names
    std::vector<std::unordered_map<std::string, Var>> scopes; // a hashmap of scopes
    std::vector<llvm::BasicBlock*> breakT, continueT; // for the sake of being able to write code after continue or break
    llvm::Function* curFn = nullptr;

    llvm::Type* ty(const type& t)
    {
      if (t.depth > 0)
        return b.getPtrTy();

      switch (t.base) {
        case dataType::int_:   
          return b.getInt32Ty();
        case dataType::float_: 
          return b.getDoubleTy();
        case dataType::bool_:  
          return b.getInt1Ty();
        case dataType::char_:  
          return b.getInt8Ty();
        case dataType::void_:  
          return b.getVoidTy();
        case dataType::class_: 
          return structs.at(t.name);
        default: break;
      }

      return b.getPtrTy();
    }
    llvm::Constant* zero(const type& t) { return llvm::Constant::getNullValue(ty(t)); } // func that returns a initialiser for datatypes like 0 for int and 0.0 for float and false for bool etc.
    llvm::Value* str(const std::string& s) { return b.CreateGlobalString(s, ".str"); }
  llvm::FunctionCallee printfFn()
  {
    return mod.getOrInsertFunction("printf",
      llvm::FunctionType::get(b.getInt32Ty(), std::vector<llvm::Type*>{b.getPtrTy()}, true));
  }
  llvm::FunctionCallee exitFn()
  {
    return mod.getOrInsertFunction("exit",
      llvm::FunctionType::get(b.getVoidTy(), std::vector<llvm::Type*>{b.getInt32Ty()}, false));
  }
  llvm::FunctionCallee dprintfFn() // for error outputs
  {
    return mod.getOrInsertFunction("dprintf",
      llvm::FunctionType::get(b.getInt32Ty(), std::vector<llvm::Type*>{b.getInt32Ty(), b.getPtrTy()}, true));
  }
  Var* find(const std::string& name)
  {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
      auto f = it->find(name);
      if (f != it->end())
      {
        return &f->second;
      }
    }
    return nullptr;
  }

  llvm::AllocaInst* entryAlloca(llvm::Type* t,const std::string& name)
  {
    llvm::BasicBlock& entry = curFn->getEntryBlock();

    llvm::IRBuilder<> tmp(&entry, entry.begin());

    return tmp.CreateAlloca(t, nullptr, name);
  }
  bool terminated() {
    auto* block = b.GetInsertBlock();
    return block && !block->empty() && block->back().isTerminator();
  }
  void failIf(llvm::Value* cond, const std::string& msg)
  {
    auto* bad = llvm::BasicBlock::Create(ctx, "fail", curFn);
    auto* ok  = llvm::BasicBlock::Create(ctx, "ok", curFn);
    b.CreateCondBr(cond, bad, ok);
    b.SetInsertPoint(bad);
    b.CreateCall(dprintfFn(), 
        {
        b.getInt32(2),str("%s: error: %s\n"),str(filename),str(msg)
        });
    b.CreateCall(exitFn(), {b.getInt32(1)});
    b.CreateUnreachable();
    b.SetInsertPoint(ok);
  }


  tv ex(const intLit& n)
  {
    return {llvm::ConstantInt::get(b.getInt32Ty(), std::stoi(n.value.value.value()), true), {dataType::int_, 0}};
  }
  tv ex(const floatLit& n)
  {
    return {llvm::ConstantFP::get(b.getDoubleTy(), std::stod(n.value.value.value())), {dataType::float_, 0}};
  }
  tv ex(const charLit& n)
  {
    return {b.getInt8((uint8_t)n.value.value.value()[0]), {dataType::char_, 0}};
  }
  tv ex(const boolLit& n)
  {
    return {b.getInt1(n.value.value.value() == "true"), {dataType::bool_, 0}};
  }
  tv ex(const nullLit&)
  {
    return {llvm::ConstantPointerNull::get(b.getPtrTy()), {dataType::null_, 1}};
  }
  tv ex(const identLit& n)
  {
    Var* v = find(n.name.value.value());
    return {b.CreateLoad(ty(v->t), v->ptr, n.name.value.value()), v->t};
  }
  
  tv gen(const Expr& e)
  {
    return std::visit([&](const auto& x) -> tv { return ex(x); }, e);
  }

  Addr addr(const Expr& e)
  {
    if (auto* id = std::get_if<identLit>(&e)) {
      Var* v = find(id->name.value.value());
      return {v->ptr, v->t};
    }
    if (auto* u = std::get_if<unExpr*>(&e))
      if ((*u)->op.type == TokenType::star) 
      {
        return derefAddr(*u);
      }
    if (auto* m = std::get_if<memberExpr*>(&e)) 
    {
      return memberAddr(*m);
    }
    tv v = gen(e);
    llvm::AllocaInst* tmp = entryAlloca(ty(v.t), "tmp"); // &(40 + 30)
    b.CreateStore(v.v, tmp);
    return {tmp, v.t};
  }

  Addr derefAddr(const unExpr* u)
  {
    tv p = gen(u->value);
    failIf(b.CreateIsNull(p.v), "null dereference");
    type t = p.t;
    t.depth--;
    return {p.v, t};
  }

  Addr memberAddr(const memberExpr* m)
  {
    Addr o = addr(m->object);
    const auto& fields = classes.at(o.t.name);
    for (size_t k = 0; k < fields.size(); k++)
      if (fields[k].first == m->field.value.value())
        return {b.CreateStructGEP(structs.at(o.t.name), o.ptr, (unsigned)k), fields[k].second};
    std::cerr << "internal error: unknown field\n";
    exit(EXIT_FAILURE);
  }
  tv ex(const memberExpr* m)
  {
    Addr a = memberAddr(m);
    return {b.CreateLoad(ty(a.t), a.ptr), a.t};
  }

  tv ex(const unExpr* n)
  {
    switch (n->op.type) {
      case TokenType::minus: {
        tv v = gen(n->value);
        return {v.t.base == dataType::float_ ? b.CreateFNeg(v.v) : b.CreateNeg(v.v), v.t};
      }
      case TokenType::amp: {
        Addr a = addr(n->value);
        type t = a.t;
        t.depth++;
        return {a.ptr, t};
      }
      case TokenType::star: {
        Addr a = derefAddr(n);
        return {b.CreateLoad(ty(a.t), a.ptr), a.t};
      }
      default: break;
    }
    std::cerr << "internal error: bad unary operator\n";
    exit(EXIT_FAILURE);
  }

 tv ex(const binExpr* n)
  {
    TokenType op = n->op.type;
    type boolT{dataType::bool_, 0};

    if (op == TokenType::andAnd || op == TokenType::orOr)     // short-circuit
    {
      bool isAnd = op == TokenType::andAnd;
      tv l = gen(n->left);
      llvm::BasicBlock* lhsBB = b.GetInsertBlock();
      auto* rhsBB = llvm::BasicBlock::Create(ctx, "rhs", curFn);
      auto* endBB = llvm::BasicBlock::Create(ctx, "logic.end", curFn);
      if (op == TokenType::andAnd) b.CreateCondBr(l.v, rhsBB, endBB);
      else       b.CreateCondBr(l.v, endBB, rhsBB);
      b.SetInsertPoint(rhsBB);
      tv r = gen(n->right);
      llvm::BasicBlock* rhsEnd = b.GetInsertBlock();
      b.CreateBr(endBB);
      b.SetInsertPoint(endBB);
      llvm::PHINode* phi = b.CreatePHI(b.getInt1Ty(), 2);
      phi->addIncoming(b.getInt1(!(op == TokenType::andAnd)), lhsBB);
      phi->addIncoming(r.v, rhsEnd);
      return {phi, boolT};
    }

    tv l = gen(n->left);
    tv r = gen(n->right);
    bool fl = l.t.depth == 0 && l.t.base == dataType::float_;

    switch (op) {
      case TokenType::plus:
        return {fl ? b.CreateFAdd(l.v, r.v) : b.CreateAdd(l.v, r.v), l.t};
      case TokenType::minus:
        return {fl ? b.CreateFSub(l.v, r.v) : b.CreateSub(l.v, r.v), l.t};
      case TokenType::star:
        return {fl ? b.CreateFMul(l.v, r.v) : b.CreateMul(l.v, r.v), l.t};
      case TokenType::fslash:
        if (!fl) failIf(b.CreateIsNull(r.v), "division by zero");
        return {fl ? b.CreateFDiv(l.v, r.v) : b.CreateSDiv(l.v, r.v), l.t};
      case TokenType::eqEq:
        return {fl ? b.CreateFCmpOEQ(l.v, r.v) : b.CreateICmpEQ(l.v, r.v),  boolT};
      case TokenType::notEq:
        return {fl ? b.CreateFCmpUNE(l.v, r.v) : b.CreateICmpNE(l.v, r.v),  boolT};
      case TokenType::smallerthan:
        return {fl ? b.CreateFCmpOLT(l.v, r.v) : b.CreateICmpSLT(l.v, r.v), boolT};
      case TokenType::smallerEq:
        return {fl ? b.CreateFCmpOLE(l.v, r.v) : b.CreateICmpSLE(l.v, r.v), boolT};
      case TokenType::greaterthan:
        return {fl ? b.CreateFCmpOGT(l.v, r.v) : b.CreateICmpSGT(l.v, r.v), boolT};
      case TokenType::greaterEq:
        return {fl ? b.CreateFCmpOGE(l.v, r.v) : b.CreateICmpSGE(l.v, r.v), boolT};
      default: break;
    }
    std::cerr << "internal error: bad binary operator\n";
    exit(EXIT_FAILURE);
  }

  tv ex(const castExpr* n)
  {
    tv v = gen(n->value);
    type to = toType(n->type);
    if (v.t.base == to.base) return {v.v, to};
    llvm::Value* r = nullptr;
    switch (to.base) {
      case dataType::float_:
        r = b.CreateSIToFP(v.v, b.getDoubleTy());
        break;
      case dataType::int_:
        r = v.t.base == dataType::float_ ? b.CreateFPToSI(v.v, b.getInt32Ty())
                                         : b.CreateSExt(v.v, b.getInt32Ty());
        break;
      case dataType::char_:
        r = v.t.base == dataType::float_ ? b.CreateFPToSI(v.v, b.getInt8Ty())
                                         : b.CreateTrunc(v.v, b.getInt8Ty());
        break;
      default: break;
    }
    return {r, to};
  }


  tv ex(const callExpr* n)
  {
    const std::string& name = n->name.value.value();
    std::vector<llvm::Value*> args;
    for (auto& a : n->args) args.push_back(gen(a).v);
    llvm::Value* call = b.CreateCall(fns.at(name), args);
    return {call, funcs.at(name).ret};
  }

  void genStmt(const statement& s)
  {
    std::visit([&](const auto& x) { st(x); }, s);
    if (terminated()) // after ret or br or exit goes into a dead block
      b.SetInsertPoint(llvm::BasicBlock::Create(ctx, "dead", curFn));
  }

  void st(const classDecl&) {}
  void st(const funDecl*) {}   

  void st(const block* n)
  {
    scopes.emplace_back();
    for (auto& s : n->statements) genStmt(s);
    scopes.pop_back();
  }

  void st(const letstmt& n)
  {
    type t = toType(n.type);
    llvm::Value* init = n.value ? gen(*n.value).v : (llvm::Value*)zero(t);
    llvm::AllocaInst* slot = entryAlloca(ty(t), n.name.value.value());
    b.CreateStore(init, slot);
    scopes.back()[n.name.value.value()] = {slot, t};
  }

  void st(const assignstmt& n)
  {
    tv v = gen(n.value);
    Addr a = addr(n.target);
    b.CreateStore(v.v, a.ptr);
  }

  void st(const exprstmt& n) { gen(n.value); }

  void st(const printstmt& n)
  {
    tv v = gen(n.value);
    std::string fmt;
    llvm::Value* arg = v.v;
    if (v.t.depth > 0)      fmt = "%p\n";
    else switch (v.t.base) {
      case dataType::int_:   fmt = "%d\n"; break;
      case dataType::float_: fmt = "%f\n"; break;
      case dataType::char_:  fmt = "%c\n"; arg = b.CreateZExt(v.v, b.getInt32Ty()); break;
      case dataType::bool_:  fmt = "%s\n"; arg = b.CreateSelect(v.v, str("true"), str("false")); break;
      default: fmt = "%p\n"; break;
    }
    b.CreateCall(printfFn(), {str(fmt), arg});
  }

  void st(const exitstmt& n)
  {
    tv v = gen(n.value);
    llvm::Value* code = v.t.base == dataType::bool_ ? b.CreateZExt(v.v, b.getInt32Ty()) : v.v;
    b.CreateCall(exitFn(), {code});
    b.CreateUnreachable();
  }
    void st(const returnstmt& n)
  {
    if (n.value) b.CreateRet(gen(*n.value).v);
    else         b.CreateRetVoid();
  }

  void st(const breakstmt&)    { b.CreateBr(breakT.back()); }
  void st(const continuestmt&) { b.CreateBr(continueT.back()); }

  void st(const ifstmt& n)
  {
    auto* mergeBB = llvm::BasicBlock::Create(ctx, "endif");   // for the sake of readablity
    for (auto& br : n.branches) {
      tv c = gen(br.cond);
      auto* thenBB = llvm::BasicBlock::Create(ctx, "then", curFn);
      auto* nextBB = llvm::BasicBlock::Create(ctx, "else", curFn);
      b.CreateCondBr(c.v, thenBB, nextBB);
      b.SetInsertPoint(thenBB);
      st(br.body);
      if (!terminated()) b.CreateBr(mergeBB);
      b.SetInsertPoint(nextBB);
    }
    if (n.elsebody) st(n.elsebody);
    if (!terminated()) b.CreateBr(mergeBB);
    mergeBB->insertInto(curFn);
    b.SetInsertPoint(mergeBB);
  }

  void st(const whilestmt& n)
  {
    auto* condBB = llvm::BasicBlock::Create(ctx, "while.cond", curFn);
    auto* bodyBB = llvm::BasicBlock::Create(ctx, "while.body", curFn);
    auto* endBB  = llvm::BasicBlock::Create(ctx, "while.end");
    b.CreateBr(condBB);
    b.SetInsertPoint(condBB);
    b.CreateCondBr(gen(n.cond).v, bodyBB, endBB);
    b.SetInsertPoint(bodyBB);
    breakT.push_back(endBB); continueT.push_back(condBB);
    st(n.body);
    breakT.pop_back(); continueT.pop_back();
    if (!terminated()) b.CreateBr(condBB);
    endBB->insertInto(curFn);
    b.SetInsertPoint(endBB);
  }

  void st(const forstmt& n)
  {
    scopes.emplace_back();
    st(n.init);
    auto* condBB = llvm::BasicBlock::Create(ctx, "for.cond", curFn);
    auto* bodyBB = llvm::BasicBlock::Create(ctx, "for.body", curFn);
    auto* updBB  = llvm::BasicBlock::Create(ctx, "for.update", curFn);
    auto* endBB  = llvm::BasicBlock::Create(ctx, "for.end");
    b.CreateBr(condBB);
    b.SetInsertPoint(condBB);
    b.CreateCondBr(gen(n.cond).v, bodyBB, endBB);
    b.SetInsertPoint(bodyBB);
    breakT.push_back(endBB); continueT.push_back(updBB);
    st(n.body);
    breakT.pop_back(); continueT.pop_back();
    if (!terminated()) b.CreateBr(updBB);
    b.SetInsertPoint(updBB);
    st(n.update);
    b.CreateBr(condBB);
    endBB->insertInto(curFn);
    b.SetInsertPoint(endBB);
    scopes.pop_back();
  }
  void genFunc(const funDecl* f)
  {
    curFn = fns.at(f->name.value.value());
    breakT.clear(); continueT.clear();
    b.SetInsertPoint(llvm::BasicBlock::Create(ctx, "entry", curFn));
    scopes.resize(1);
    scopes.emplace_back();
    size_t k = 0;
    for (auto& arg : curFn->args()) {
      const param& p = f->params[k++];
      type pt = toType(p.type);
      llvm::AllocaInst* slot = entryAlloca(ty(pt), p.name.value.value());
      b.CreateStore(&arg, slot);
      scopes.back()[p.name.value.value()] = {slot, pt};
    }
    st(f->body);
    if (!terminated()) {
      if (toType(f->ret).base == dataType::void_ && toType(f->ret).depth == 0) b.CreateRetVoid();
      else b.CreateUnreachable();
    }
    scopes.resize(1);
  }

  std::string compile(const Program& prog)
  {
    for (auto& [name, fields] : classes) structs[name] = llvm::StructType::create(ctx, name);
    for (auto& [name, fields] : classes) {
      std::vector<llvm::Type*> ts;
      for (auto& f : fields) ts.push_back(ty(f.second));
      structs[name]->setBody(ts);
    }

    for (auto& [name, sig] : funcs) {
      std::vector<llvm::Type*> ps;
      for (auto& p : sig.params) ps.push_back(ty(p));
      auto* ft = llvm::FunctionType::get(ty(sig.ret), ps, false);
      fns[name] = llvm::Function::Create(ft, llvm::Function::ExternalLinkage, name, mod);
    }

    scopes.clear();
    scopes.emplace_back();
    for (auto& s : prog.statements)
      if (auto* l = std::get_if<letstmt>(&s)) {
        type t = toType(l->type);
        auto* g = new llvm::GlobalVariable(mod, ty(t), false, llvm::GlobalValue::InternalLinkage,
                                           zero(t), l->name.value.value());
        scopes[0][l->name.value.value()] = {g, t};
      }

    for (auto& s : prog.statements)
      if (auto* f = std::get_if<funDecl*>(&s)) genFunc(*f);

    curFn = llvm::Function::Create(llvm::FunctionType::get(b.getInt32Ty(), false),
                                   llvm::Function::ExternalLinkage, "main", mod);
    b.SetInsertPoint(llvm::BasicBlock::Create(ctx, "entry", curFn));
    scopes.resize(1);
    for (auto& s : prog.statements) {
      if (std::holds_alternative<funDecl*>(s) || std::holds_alternative<classDecl>(s)) continue;
      if (auto* l = std::get_if<letstmt>(&s)) {
        if (l->value) b.CreateStore(gen(*l->value).v, scopes[0].at(l->name.value.value()).ptr);
        continue;
      }
      genStmt(s);
    }
    if (!terminated()) b.CreateRet(b.getInt32(0));

    std::string err;
    llvm::raw_string_ostream es(err);
    if (llvm::verifyModule(mod, &es)) {
      es.flush();
      std::cerr << "internal compiler error: invalid IR\n" << err;
      exit(EXIT_FAILURE);
    }
    std::string ir;
    llvm::raw_string_ostream os(ir);
    mod.print(os, nullptr);
    os.flush();
    return ir;
  }
};

std::string compileToIR(const Program& prog)
{
  LLVMGen g;
  return g.compile(prog);
}

