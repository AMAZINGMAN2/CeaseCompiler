#pragma once
#include <cstdlib>
#include <iostream>
#include <string>
#include <variant>
#include <vector>
#include "parser.hpp"
#include "lexer.hpp"
#include <unordered_map>

enum class dataType
{
  int_, float_, bool_, char_, void_, null_, class_
};


int blockDepth = 0;

struct type
{
  dataType base;
  int depth;
  std::string name = "";
  bool operator==(const type& o) const {return base == o.base && depth == o.depth && o.name == name;}
  bool operator!=(const type& o) const {return !(*this == o);}
};

std::unordered_map<std::string, std::vector<std::pair<std::string,type>>> classes;
bool isLvalue(const Expr& expr);

struct funcSig { // function signature AKA return and parameter types
  type ret;
  std::vector<type> params;
};

std::unordered_map<std::string,funcSig> funcs; // a hashmap of functions
std::optional<type> curRet;

type toType(const typeInfo& t);



int loopDepth = 0;
std::string toStr(dataType t);
std::string toStr(type t);
dataType tokenToType(TokenType token);
void typeError(const token& tok, const std::string& str);
std::vector<std::unordered_map<std::string, type>> typeScope(1);




type checkExpr(const memberExpr *node);
type checkExpr(const nullLit&);
bool assignable(const type& to, const type& from);
type checkExpr(const identLit& node);
type checkExpr(const callExpr* c);
type checkExpr(const unExpr *node);
type checkExpr(const binExpr& node);
type checkExpr(const castExpr *node);
type checkExpr(const binExpr *node);
type checkExpr(const Expr& expr);
void checkStmt(const block* node);
void checkStmt(const forstmt& node);
void checkStmt(const whilestmt& node);
void checkStmt(const assignstmt& node);
void checkStmt(const letstmt& node);
void checkStmt(const ifstmt& node);

type checkExpr(const intLit&){return {dataType::int_,0};}
type checkExpr(const floatLit&){return {dataType::float_,0};}
type checkExpr(const boolLit&){return {dataType::bool_,0};}
type checkExpr(const charLit&){return {dataType::char_,0};}
type checkExpr(const identLit& node)
{
  for(auto i = typeScope.rbegin(); i != typeScope.rend(); i++)
  {
    auto found = i->find(node.name.value.value());
    if(found != i->end())
    {return found->second;}
  }
  typeError(node.name, "Undefined variable '" + node.name.value.value() + "'");
  return {dataType::int_, 0};
}

type checkExpr(const unExpr&  node)
{
  if (node.op.type == TokenType::minus)
  {
    type inner = checkExpr(node.value);
    if(inner.depth != 0 || (inner.base != dataType::int_ && inner.base != dataType::float_))
    {
    typeError(node.op, "Unary '-' requires int or float, got " + toStr(inner.base));
    }
    return inner;
  }
  else if(node.op.type == TokenType::amp)
  {
    if (!isLvalue(node.value))
      {
      typeError(node.op,"Cannot take address of rvalue");
    }
    type inner = checkExpr(node.value);
    type r = inner; // making a copy
    r.depth++;
    return r;
  }
  else if(node.op.type == TokenType::star)
  {
    type inner = checkExpr(node.value);
    if(inner.depth == 0)
    {
      typeError(node.op ,"Cannot dereference non pointer \'" + toStr(inner.base) + "\'");
    }
    type r = inner; // making a copy
    r.depth--;
    return r;
  }
  typeError(node.op, "Unsupported unary operator");
  return {dataType::int_,0};
}



type checkExpr(const unExpr *node)
{
  return checkExpr(*node);
}




type checkExpr(const binExpr& node)
{
  type left = checkExpr(node.left);
  type right = checkExpr(node.right);
  TokenType op = node.op.type;
  if (op == TokenType::andAnd || op == TokenType::orOr)
  {
    if (left != type{dataType::bool_, 0} || right != type{dataType::bool_, 0})
      typeError(node.op, "'&&' and '||' require bool operands, got " + toStr(left) + " and " + toStr(right));
    return {dataType::bool_, 0};
  }
if (op == TokenType::plus || op == TokenType::minus || op == TokenType::star || op == TokenType::fslash)
{
  if (left != right || left.depth != 0 || (left.base != dataType::int_ && left.base != dataType::float_))
  {
    typeError(node.op, "Invalid arithmetic " + toStr(left) + " and " + toStr(right));
  }
  return left;
}
if (op == TokenType::eqEq || op == TokenType::notEq)
{
  if (left != right && !assignable(left, right) && ! assignable(right,left))
  {
    typeError(node.op, "Cannot compare" + toStr(left) + " and " + toStr(right));
  }
  if(left.base == dataType::class_ && left.depth == 0)
  {
    typeError(node.op, "Cannot compare class values");
  }
  return {dataType::bool_,0};
}

if (op == TokenType::greaterthan || op == TokenType::smallerthan || op == TokenType::greaterEq || op == TokenType::smallerEq)
{
  if (left != right || left.depth != 0 || left.base == dataType::bool_)
  {
    typeError(node.op, "Cannot compare" + toStr(left.base) + " and " + toStr(right.base));
  }
  return {dataType::bool_,0};
}


// if (op == TokenType::eqEq || op == TokenType::notEq)
// {
//   if (left != right)
//   {
//     typeError(node.op, "Cannot compare" + toStr(left.base) + " and " + toStr(right.base));
//   }
//   return {dataType::bool_,0};
// }

typeError(node.op, "Unknown binary operator");
  return {dataType::int_,0};
}


type checkExpr(const binExpr *node)
{
  return checkExpr(*node);
}



type checkExpr(const nullLit&)
{
  return {dataType::null_, 1};
}



type checkExpr(const Expr& expr)
{
  return std::visit([](const auto& node){return checkExpr(node);}, expr);
}


type checkExpr(const castExpr *node)
{
  type from = checkExpr(node->value);
  type to = toType(node->type);
  auto num = [](const type& t){return t.depth == 0 && (t.base == dataType::int_ || t.base == dataType::float_ || t.base == dataType::char_);}; // casting bools is forbidden
  if(!num(from) || !num(to))
  {
    typeError(node->tok, "Cannot cast " + toStr(from) + " to " +toStr(to));
  }
  return to;
}


type checkExpr(const memberExpr *node)
{
  type obj = checkExpr(node->object);
  if(obj.base != dataType::class_ || obj.depth != 0)
  {
    typeError(node->field,"Member access on non-class type '" + toStr(obj) + "\'");
  }
  for(auto& [fname, ftype] : classes.at(obj.name))
  {
    if(fname == node->field.value.value())
      return ftype;
  }
  typeError(node->field, "No field '" +node->field.value.value() + "' in " + obj.name);
  return {dataType::int_, 0};
}


void checkStmt(const block* node);
void checkStmt(const classDecl& node){}

void checkStmt(const letstmt& node)
{
  if(node.type.base == TokenType::void_)
  {
    typeError(node.name, "Cannot assign void type");
  }
  type declared = toType(node.type);
  if(node.value && !assignable(declared, checkExpr(*node.value)))
  {
    typeError(node.name, "Type mismatch of \'"+ node.name.value.value()+"\'");
  }
  if(!typeScope.back().emplace(node.name.value.value(), declared).second)
  {
    typeError(node.name, "Redeclaration of \'" + node.name.value.value() + "\'");
  }
}

bool isLvalue(const Expr& expr)
{
  if (std::holds_alternative<identLit>(expr))
  {return true;}
  if (std::holds_alternative<unExpr*>(expr))
  {
    return std::get<unExpr*>(expr)->op.type==TokenType::star;
  }
  if (std::holds_alternative<memberExpr*>(expr))
  {
    return true;
  }
  return false;
}

type toType(const typeInfo& t){
  return {tokenToType(t.base), t.depth, t.name};
}

type checkExpr(const callExpr* c)
{
  auto it = funcs.find(c->name.value.value());
  if(it == funcs.end())
    typeError(c->name,"Undefined function \'" + c->name.value.value() + "\'");
  const funcSig& sig = it->second;
  if(sig.params.size() != c->args.size())
  {
    typeError(c->name,"Wrong number of arguments for \'" + c->name.value.value() + "\'"); // improve error message
  }
  for(size_t p = 0; p < c->args.size(); p++)
  {
    if(!assignable(sig.params[p], checkExpr(c->args[p])))
    {
      typeError(c->name, "Argument " + std::to_string(p+1) + "has wrong type" ); // improve message
    }
  }
  return sig.ret;
}

void checkStmt(const funDecl* f)
{
  if (blockDepth > 0)
  {
    typeError(f->name, "Functions must be declared at top level");
  }
  int savedLoop = loopDepth;
  loopDepth =0;
  curRet = toType(f->ret);
  typeScope.push_back({});
  for(auto& p : f->params)
  {
    typeScope.back()[p.name.value.value()] = toType(p.type); // push the type to the end of the vec
  }
    checkStmt(f->body);
    typeScope.pop_back(); // pop last element out
    curRet.reset();
    loopDepth=savedLoop;
}


void checkStmt(const returnstmt& n)
{
  if(!curRet)
  {
    typeError(n.name, "'return' outside of function");
  }
  type want = *curRet;
  if(!n.value)
  {
    if(want!=type{dataType::void_,0})
    {
      typeError(n.name, "Missing return value");
    }
    return;
  }
  if(!assignable(want,checkExpr(*n.value)))
  {
    typeError(n.name,"Return type mismatch");
  }
}




// void checkStmt(const deref& node)
// {
//   if(checkExpr(node.target) != checkExpr(node.value))
//   {
//     typeError(TokenVector.at(0), "Type mismatch in pointer assignment");
//   }
// }



// void checkStmt(const assignstmt& node)
// {
//   for (auto i = typeScope.rbegin(); i != typeScope.rend(); i++)
//   {
//     auto found = i->find(node.name.value.value());
//     if(found != i->end())
//     {
//       if(found->second != checkExpr(node.value))
//       {
//         typeError(node.name,"Cannot assign \'" + toStr(checkExpr(node.value).base) + "\'");
//       }
//       return;
//     }
//   }
//   typeError(node.name, "Undefined variable '" + node.name.value.value() + "'");
// 

void checkStmt(const assignstmt& node)
{
  if(!isLvalue(node.target))
  {
    typeError(node.name,"Cannot assign \'" + toStr(checkExpr(node.value).base) + "\'");
  }
  if(!assignable(checkExpr(node.target), checkExpr(node.value)))
  {
    typeError(node.name, "Type mismatch while assigning");
  }
}


void checkStmt(const breakstmt& node) 
{ 
  if(loopDepth == 0)
  {
    typeError(node.name,"`break` outside of loop");
  }
}



void checkStmt(const continuestmt& node) 
{ 
  if(loopDepth == 0)
  {
    typeError(node.name,"`continue` outside of loop");
  }
}



void checkStmt(const exprstmt& node) 
{ 
  checkExpr(node.value); 
}

void checkStmt(const ifstmt& node)
{
  for (const auto& branch : node.branches) {
    if(checkExpr(branch.cond) != type{dataType::bool_,0})
    {
      std::cerr << filename << ": error: 'if' condition must be a boolean" << std::endl;
      exit(EXIT_FAILURE);
    }
    checkStmt(branch.body);
  }
  if (node.elsebody) {checkStmt(node.elsebody);}
}


void checkStmt(const whilestmt& node)
{
    if(checkExpr(node.cond) != type{dataType::bool_,0})
    {
      std::cerr << filename << ": error: 'while' condition must be a boolean" << std::endl;
      exit(EXIT_FAILURE);
    }
    loopDepth++;
    checkStmt(node.body);
    loopDepth--;
}

void checkStmt(const forstmt& node)
{
  typeScope.push_back({}); // new scope
  checkStmt(node.init);
  if(checkExpr(node.cond) != type{dataType::bool_,0})
  {
      std::cerr << filename << ": error: 'for' condition must be a boolean" << std::endl;
      exit(EXIT_FAILURE);
  }
  checkStmt(node.update);
  loopDepth++;
  checkStmt(node.body);
  loopDepth--;
  typeScope.pop_back();

}

void checkStmt(const exitstmt& node)
{
  type val = checkExpr(node.value);
  if (val != type{dataType::int_, 0} && val != type{dataType::bool_,0})
  {
    std::cerr<<filename<<": error: exit() expects int or bool, got "<<toStr(checkExpr(node.value).base)<<std::endl;
    exit(EXIT_FAILURE);
  }
}


void checkStmt(const printstmt& node)
{
  type val = checkExpr(node.value);
  if (val != type{dataType::int_, 0} && val != type{dataType::bool_,0} && val != type{dataType::float_,0} && val != type{dataType::char_,0})
  {
    std::cerr<<filename<<": error: print() expects int or bool, float or address, got "<<toStr(checkExpr(node.value).base)<<std::endl;
    exit(EXIT_FAILURE);
  }
}


void checkStmt(const block* node)
{
  blockDepth++;
  typeScope.push_back({}); // new scope
  for(auto &stmt : node->statements)
  {
    std::visit([](const auto& statement){checkStmt(statement);}, stmt);
  }
  typeScope.pop_back();
  blockDepth--;
}

void typeCheck(const Program& program)
{
  for(auto &stmt : program.statements)
  {
    if(std::holds_alternative<classDecl>(stmt))
    {
      const classDecl& c = std::get<classDecl>(stmt);
      std::vector<std::pair<std::string, type>> fields;
      for (auto& f : c.fields)
      {
        type ft = toType(f.type);
        if (ft.base == dataType::void_ && ft.depth ==0)
          typeError(f.name, "Field cannot be void");
        if (ft.base == dataType::class_ && ft.depth == 0 && ft.name == c.name.value.value())
          typeError(f.name,"Class cannot contain itself. Use a pointer instead");
        fields.push_back({f.name.value.value(), ft});
      }
      if (!classes.emplace(c.name.value.value(), fields). second) {
        typeError(c.name,"Redefinition of class \'" + c.name.value.value() + "\'");
      }
    }
  }
  // loop after so functions can use class types
  for(auto &stmt : program.statements)
  {
    if(std::holds_alternative<funDecl*>(stmt))
    {
      funDecl *f = std::get<funDecl*>(stmt);
      funcSig sig{toType(f->ret), {}};
      for(auto &param : f->params){
        sig.params.push_back(toType(param.type));
      }
      if(!funcs.emplace(f->name.value.value(), sig).second)
      {
        typeError(f->name,"Redefinition of \'" + f->name.value.value() + '\'');
      }
    }
  }
  for(auto& stmt :program.statements)
  {
    std::visit([](const auto& statement){checkStmt(statement);}, stmt);
  }
}


bool assignable(const type& to, const type& from)
{
  if(from.base == dataType::null_)
  {
    return to.depth > 0;
  }
  return to == from;
}


void typeError(const token& tok, const std::string& str)
{
  std::cerr<<filename<<":"<<tok.line<<":"<<tok.chr<<": error: "<<str<<std::endl;
  exit(EXIT_FAILURE);
}


dataType tokenToType(TokenType token)
{
  switch (token) {
    case TokenType::class_:
      return dataType::class_;
    case TokenType::bool_:
      return dataType::bool_;
    case TokenType::float_:
      return dataType::float_;
    case TokenType::char_:
      return dataType::char_;
    case TokenType::int_:
      return dataType::int_;
    case TokenType::void_:
      return dataType::void_;
    default:
      exit(EXIT_FAILURE);
  }
}


std::string toStr(dataType t)
{


  switch (t) {
    case dataType::int_:
      return "int";
    case dataType::float_:
      return "float";
    case dataType::char_:
      return "char";
    case dataType::bool_:
      return "bool";
    case dataType::void_:
      return "void";
    case dataType::null_:
      return "null";
  }
  return "UNKNOWN";
}



std::string toStr(type t)
{
  return (t.base == dataType::class_?t.name: toStr(t.base)) + std::string(t.depth, '*');
}
