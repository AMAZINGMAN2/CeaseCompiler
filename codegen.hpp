#pragma once
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <type_traits>
#include <unordered_map>
#include <variant>
#include "lexer.hpp"
#include "parser.hpp"
struct Cell;
using Value= std::variant<int, bool, double, char, std::shared_ptr<Cell>, std::monostate>; // default float is 64bit and therefore a double
using Frame = std::unordered_map<std::string,std::shared_ptr<Cell>>;                                                                                          
std::unordered_map<std::string, const funDecl*> functions;

Value retVal;


struct Cell
{Value val;};
std::vector<std::unordered_map<std::string, std::shared_ptr<Cell>>> scope(1); // a vector of hashmaps that contain the variables

enum class flow
{
  normal, break_, continue_, return_
};


flow generator(const block* node);

Value eval(const Expr& node);



Value eval(const floatLit& node)
{
  return std::stod(node.value.value.value()); 
}


Value eval(const charLit& node)
{
  return node.value.value.value()[0];
}





Value eval(const intLit& node)
{
  // return node.value; // returns the integer
  return std::stoi(node.value.value.value()); // returns the integer
}

Value eval(const boolLit& node)
{
  return node.value.value.value() == "true";
}



Value eval(const identLit& node)
{
  for(auto i = scope.rbegin(); i != scope.rend(); i++)
  {
    auto j = i->find(node.name.value.value());
    if (j != i->end()) {
      return j->second->val; // returns the value of the variable
    }
  }
  std::cerr<<filename<<":"<<node.name.line<<":"<<node.name.chr<<" error: Undefined Variable '" << node.name.value.value()<<"'"<<std::endl;
  exit(EXIT_FAILURE);
}


std::shared_ptr<Cell> evalCell(const Expr& expr);
Value eval(const binExpr& node);
Value eval(const binExpr* node);
Value eval(const unExpr& node);
Value eval(const unExpr* node);



Value eval(const castExpr* node)
{
  Value val = eval(node->value);
  return std::visit([&](auto x) -> Value{
      using T = std::decay_t<decltype(x)>;
      if constexpr (std::is_same_v<T, int> ||  std::is_same_v<T, double> || std::is_same_v<T, char>)
      {
      switch (node->type.base) {
      case TokenType::int_:
      return static_cast<int>(x);
      case TokenType::float_:
      return static_cast<float>(x);
      case TokenType::char_:
      return static_cast<char>(x);
      default:break;
      }
      }
      std::cerr << filename << ": error: invalid cast\n";
      exit(EXIT_FAILURE);
      


      },val);
}

Value eval(const callExpr* call)
{
  const funDecl* func = functions.at(call->name.value.value());
  std::vector<Value>args;
  for (auto& a : call->args)
  {
    args.push_back(eval(a));
  }
  std::vector<Frame> saved(scope.begin() + 1, scope.end());
  scope.resize(1);
  scope.push_back({});
  for(size_t k = 0; k < args.size(); k++)
  {
    scope.back()[func->params[k].name.value.value()] = std::make_shared<Cell>(Cell{args[k]});
  }

  generator(func->body);
  scope.resize(1);
  scope.insert(scope.end(),saved.begin(), saved.end());
  Value r = retVal;
  retVal = std::monostate{};
  return r;
}

Value eval(const nullLit& node)
{
  return std::shared_ptr<Cell>{};
}

// takes care of the Expr variant by splitting its evals to the correct function
Value eval(const Expr& node)
{
  return std::visit([](const auto& expr){return eval(expr);}, node);
}



Value eval(const unExpr& node)
{
  if(node.op.type == TokenType::amp) 
  {
    return evalCell(node.value);
  }
  if(node.op.type == TokenType::star) 
  {
    return std::get<std::shared_ptr<Cell>>(eval(node.value))->val;
  }
  if (node.op.type == TokenType::minus)
  {
    return -std::get<int>(eval(node.value));
  }
  exit(EXIT_FAILURE);
}

int evalInt(const Expr& node)
{
  Value value = eval(node);
  if(!std::holds_alternative<int>(value))
  {
    expected("Integer");
  }
  return std::get<int>(value);
}

bool evalBool(const Expr& node)
{
  Value value = eval(node);
  if(!std::holds_alternative<bool>(value))
  {
    expected("Boolean");
  }
  return std::get<bool>(value);
}


Value eval(const unExpr* node)
{
      return eval(*node);
}


Value eval(const binExpr& node)
{
  // return node.value; // returns the integer
  if(node.op.type == TokenType::star) 
  {
    return std::get<int>(eval(node.left)) * std::get<int>(eval(node.right));
  }
  if(node.op.type == TokenType::plus) 
  {

    return std::get<int>(eval(node.left)) + std::get<int>(eval(node.right));
  }
  if(node.op.type == TokenType::minus) 
  {
    return std::get<int>(eval(node.left)) - std::get<int>(eval(node.right));
  }
  if(node.op.type == TokenType::fslash) 
  {
    return std::get<int>(eval(node.left)) / std::get<int>(eval(node.right));
  }
  if(node.op.type == TokenType::greaterthan) 
  {
    return std::get<int>(eval(node.left)) > std::get<int>(eval(node.right));
  }
  if(node.op.type == TokenType::smallerthan) 
  {
    return std::get<int>(eval(node.left)) < std::get<int>(eval(node.right));
  }
  if(node.op.type == TokenType::greaterEq) 
  {
    return std::get<int>(eval(node.left)) >= std::get<int>(eval(node.right));
  }
  if(node.op.type == TokenType::smallerEq) 
  {
    return std::get<int>(eval(node.left)) <= std::get<int>(eval(node.right));
  }
  if(node.op.type == TokenType::eqEq) 
  {
    return eval(node.left) == eval(node.right);
  }
  if(node.op.type == TokenType::notEq) 
  {
    return eval(node.left) != eval(node.right);
  }
  expected("Binary Expression");
  exit(EXIT_FAILURE);
}

// dereferences the binExpr if its a pointer to call the function above
Value eval(const binExpr* node)
{
  return eval(*node);
}

std::shared_ptr<Cell> evalCell(const Expr& expr)
{
  if(std::holds_alternative<identLit>(expr))
  {
    const auto& name = std::get<identLit>(expr).name.value.value();
    for (auto i = scope.rbegin(); i != scope.rend(); i++)
    {
      if(auto j = i->find(name); j != i->end()) 
        return j->second;
    }
  }
  else if(std::holds_alternative<unExpr*>(expr) && std::get<unExpr*>(expr)->op.type == TokenType::star)
  {
    return std::get<std::shared_ptr<Cell>>(eval(std::get<unExpr*>(expr)->value));
  }
  exit(EXIT_FAILURE);
}




flow generator(const exitstmt& node)
{
  Value value = eval(node.value);
  if (std::holds_alternative<int>(value))
  {
    exit(std::get<int>(value));
  }
  exit(std::get<bool>(value));
  return flow::normal;
}


flow generator(const printstmt& node)
{
  std::visit([](const auto& v){
      using T = std::decay_t<decltype(v)>; // decay so that arrays turn into pointers etc etc.
      if constexpr(std::is_same_v<T,bool>)
      printf("%s\n", v ? "true" : "false");
      else if constexpr(std::is_same_v<T,std::shared_ptr<Cell>>)
      printf("%p\n", (void*)v.get());
      else if constexpr(std::is_same_v<T,char>)
      printf("%c\n",v);
      else if constexpr(std::is_same_v<T,double>)
      printf("%f\n",v);
      else if constexpr (std::is_same_v<T,int>) 
      printf("%d\n",v);
      }, eval(node.value));
  return flow::normal;
}

flow generator(const letstmt& node)
{
  Value v = node.value ? eval(*node.value) : Value{0};
  scope.back()[node.name.value.value()] = std::make_shared<Cell>(Cell{v});
  return flow::normal;
}

// void generator(const deref& node)
// {
//   evalCell(node.target)->val = eval(node.value);
// }

// void generator(const assignstmt& node)
// {
//   for(auto i = scope.rbegin(); i != scope.rend(); i++)
//   {
//     auto j = i->find(node.name.value.value());
//     if (j != i->end()) {
//       j->second->val = eval(node.value); // returns the value of the variable
//       return;
//     }
//   }
//   std::cerr<<filename<<":"<<node.name.line<<":"<<node.name.chr<<" error: Undefined Variable '" << node.name.value.value()<<"'"<<std::endl;
//   exit(EXIT_FAILURE);
// }

flow generator(const assignstmt& node)
{
  evalCell(node.target)->val = eval(node.value);
  return flow::normal;
}

flow generator(const exprstmt& node)
{
  eval(node.value);
  return flow::normal;
}

flow generator(const breakstmt&)
{return flow::break_;}


flow generator(const continuestmt&)
{return flow::continue_;}


flow generator(const returnstmt& node)
{
  retVal= node.value ? eval(*node.value) : Value{std::monostate()};
  return flow::return_;
}

flow generator(const funDecl*)
{
  return flow::normal;
}



flow generator(const ifstmt& node)
{
  for(const auto& branch : node.branches)
  {
    if (evalBool(branch.cond))
    {
      return generator(branch.body);
    }
  }
  if (node.elsebody != nullptr)
  {
    return generator(node.elsebody);
  }
  return flow::normal;
}

flow generator(const whilestmt& node)
{
  while (evalBool(node.cond))
  {
    flow f = generator(node.body);
    if(f== flow::break_) break;
    if(f== flow::return_) return f;
    // continue continues
  }
  return flow::normal;
}


flow generator(const forstmt& node)
{
  scope.push_back({}); // extra scope making sure that the loop var doesnt leak
  generator(node.init);
  while (evalBool(node.cond))
  {
    flow f = generator(node.body);
    if(f== flow::break_) break;
    if(f== flow::return_)
    {
      scope.pop_back();
      return f;
    }
    generator(node.update);
  }
  scope.pop_back();
  return flow::normal;
}

flow generator(const block* node)
{
  scope.push_back({});
  for(const auto& statement : node->statements)
  {
    flow f = std::visit([](auto &st){return generator(st);},statement);
    if (f != flow::normal)
    {
      scope.pop_back();
      return f;
    }
  }
  scope.pop_back();
  return flow::normal;
}

void generator(const Program&  program)
{
  for(auto& statement : program.statements)
  {
    if(std::holds_alternative<funDecl*>(statement))
    {
      auto* f = std::get<funDecl*>(statement);
      functions[f->name.value.value()] = f;
    }
  }
  for(const auto& statement : program.statements)
  {
    std::visit([](auto& stmt){
        generator(stmt);
        },statement);
  }
}




void _exit(int n)
{
  exit(n);
}


