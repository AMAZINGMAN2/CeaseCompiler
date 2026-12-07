#pragma once
#include "lexer.hpp"
#include <cstdlib>
#include <typeinfo>
void expected(std::string str);
Expr parseExpr(int minPrec = 0);
statement parseStatement();
size_t i = 0;
std::string filename;
Program parse(std::string file) // the main parse function looping over all the tokens from the lexer and using the ast
{
  filename = file;
    Program program;
    while(i < TokenVector.size())
    {
      program.statements.push_back(parseStatement());
    }
    return program;
}

funDecl* parseFunc();
assignstmt parseAssign();
statement parseExprOrAssign();
typeInfo parseType();
block* parseBlock();
exitstmt parseExit();
printstmt parsePrint();
letstmt parseLet();
ifstmt parseIf();
whilestmt parseWhile();
forstmt parseFor();
void expected(TokenType expectedType, token currToken);
token expect(TokenType type);
bool isTypeToken(TokenType type);
Expr computeAtom();


statement parseStatement()
{

  if (TokenVector.at(i).type == TokenType::return_)
  {
    token tok = expect(TokenType::return_);
    std::optional<Expr> val;
    if(TokenVector.at(i).type != TokenType::semi)
      val = parseExpr();
    expect(TokenType::semi);
    return returnstmt{tok, val};
  }
  if (TokenVector.at(i).type == TokenType::for_)
  {
    return parseFor();
  }
  if (TokenVector.at(i).type == TokenType::break_)
  {
    token name = expect(TokenType::break_);
    expect(TokenType::semi);
    return breakstmt{name};
  }
  if (TokenVector.at(i).type == TokenType::continue_)
  {
    token name = expect(TokenType::continue_);
    expect(TokenType::semi);
    return continuestmt{name};
  }
  if (TokenVector.at(i).type == TokenType::while_)
  {
    return parseWhile();
  }
  if (TokenVector.at(i).type == TokenType::if_)
  {
    return parseIf();
  }
  if (TokenVector.at(i).type == TokenType::exit)
  {
    auto stmt = parseExit();
    expect(TokenType::semi);
    return stmt;
  }
  if (TokenVector.at(i).type == TokenType::print)
  {
    auto stmt = parsePrint();
    expect(TokenType::semi);
    return stmt;
  }
  if (TokenVector.at(i).type == TokenType::openBrace)
  {
    return parseBlock();
  }
  // else if (TokenVector.at(i).type == TokenType::ident_lit)
  // {
  //   auto stmt = parseAssign();
  //   expect(TokenType::semi);
  //   return stmt;
  // }
  else if(isTypeToken(TokenVector.at(i).type))
  {
    size_t j = i+1;
    while(j<TokenVector.size() && TokenVector.at(j).type == TokenType::star)
      j++;
    if(j+1<TokenVector.size() && TokenVector.at(j+1).type == TokenType::openParen)
      return parseFunc();
    auto stmt = parseLet();
    expect(TokenType::semi);
    return stmt;
  }
  // else if (TokenVector.at(i).type == TokenType::star)
  // {
  //   Expr target = computeAtom();
  //   expect(TokenType::eq);
  //   auto stmt = deref{target, parseExpr()};
  //   expect(TokenType::semi);
  //   return stmt;
  // }
  auto stmt = parseExprOrAssign();
  expect(TokenType::semi);
  return stmt;
  exit(EXIT_FAILURE);
}


// PARSEING STATEMENTS
// use guard clauses for readability

Expr computeAtom()
{
  if(i >= TokenVector.size())
  {
    expected("expression");
  }
  token value = TokenVector.at(i++);
  if(value.type == TokenType::ident_lit)
  {
    if(i < TokenVector.size() && TokenVector.at(i).type == TokenType::openParen)
    {
      i++;
      std::vector<Expr> args;
      if(i < TokenVector.size() && TokenVector.at(i).type != TokenType::closeParen)
      {
        args.push_back(parseExpr());

        while(i < TokenVector.size() && TokenVector.at(i).type == TokenType::comma)
        {
          i++;
          args.push_back(parseExpr());
        }
      }
      expect(TokenType::closeParen);
      return new callExpr{value, args};
    }
    return identLit{value};
  }
  else if(value.type == TokenType::int_lit)
  {
    return intLit{value};
  }
  else if(value.type == TokenType::bool_lit)
  {
    return boolLit{value};
  }
  else if(value.type == TokenType::null_)
  {
    return nullLit{value};
  }
  else if(value.type == TokenType::float_lit)
  {
    return floatLit{value};
  }
  else if(value.type == TokenType::char_lit)
  {
    return charLit{value};
  }
  else if (value.type == TokenType::openParen)
  {
    Expr result = parseExpr();
    expect(TokenType::closeParen);
    return result;
  }
  else if (value.type == TokenType::cast_)
  {
    expect(TokenType::openParen);
    typeInfo typ = parseType();
    expect(TokenType::comma);
    Expr result = parseExpr();
    expect(TokenType::closeParen);
    return new castExpr{value, typ, result};
  }
  else if(value.type == TokenType::minus || value.type == TokenType::star || value.type == TokenType::amp)
  {
    return new unExpr{value, computeAtom()};
  }
  expected("expression");
  exit(EXIT_FAILURE);
}


Expr parseExpr(int minPrec)
{
  Expr result = computeAtom();
  while(i < TokenVector.size() && prec(TokenVector.at(i).type) >= minPrec)
  {
    int curPred = prec(TokenVector.at(i).type);
    token op = TokenVector.at((i++));
    Expr rhs = parseExpr(curPred+1);
    result = new binExpr{result, op , rhs};
  }
  return result;
}


funDecl* parseFunc()
{
  typeInfo ret = parseType();
  token name = expect(TokenType::ident_lit);
  expect(TokenType::openParen);
  std::vector<param> params;
  if(TokenVector.at(i).type != TokenType::closeParen)
  {
    for(;;)
    {
      typeInfo typ = parseType();
      params.push_back({typ, expect(TokenType::ident_lit)});
      if(TokenVector.at(i).type != TokenType::comma)
      {break;}
      i++;
    }
  }
  expect(TokenType::closeParen);
  return new funDecl{ret, name, params, parseBlock()};
}



exitstmt parseExit()
{
  expect(TokenType::exit);
  expect(TokenType::openParen);
  auto value = parseExpr();
  expect(TokenType::closeParen);
  return exitstmt{value};
}


printstmt parsePrint()
{
  expect(TokenType::print);
  expect(TokenType::openParen);
  auto value = parseExpr();
  expect(TokenType::closeParen);
  return printstmt{value};
}

typeInfo parseType() // makes sure the first argument is a type
{
  if(i >= TokenVector.size() || !isTypeToken(TokenVector.at(i).type))
    expected("type");
  typeInfo typ{TokenVector.at(i++).type, 0};
  while(i<TokenVector.size() && TokenVector.at(i).type == TokenType::star)
  {
    i++;
    typ.depth++;
  }
  return typ;
}



letstmt parseLet()
{
  typeInfo type = parseType();
  token name = expect(TokenType::ident_lit);
  std::optional<Expr> init;
  if(i<TokenVector.size() && TokenVector.at(i).type == TokenType::eq)
  {
    i++;
    init= parseExpr();
  }
  // expect(TokenType::eq);
  return letstmt{type, name, init};
}

block* parseBlock()
{
  expect(TokenType::openBrace);
  // block result;
  auto* result = new block;
  while(i < TokenVector.size() && TokenVector.at(i).type != TokenType::closeBrace)
  {
    result->statements.push_back(parseStatement());
  }
  expect(TokenType::closeBrace);
  return result;
}

// this is for if, while etc etc. very informative
// craftinginterpreters.com/control-flow.html

ifstmt parseIf(){
  ifstmt result; // has branches (vector) and elsebody (block*)
  expect(TokenType::if_);
  expect(TokenType::openParen);
  Expr cond = parseExpr();
  expect(TokenType::closeParen);

  result.branches.push_back({cond, parseBlock()});
  while(i < TokenVector.size() && TokenVector.at(i).type == TokenType::elseif_)
  {
  expect(TokenType::elseif_);
    expect(TokenType::openParen);
    Expr cond = parseExpr();
    expect(TokenType::closeParen);
    result.branches.push_back({cond, parseBlock()});
  }
  if(i < TokenVector.size() && TokenVector.at(i).type == TokenType::else_)
  {
  expect(TokenType::else_);
    result.elsebody = parseBlock();
  }
  return result;
}

whilestmt parseWhile(){
  expect(TokenType::while_);
  expect(TokenType::openParen);
  Expr cond = parseExpr();
  expect(TokenType::closeParen);
  return whilestmt{cond, parseBlock()};
}


forstmt parseFor(){
  expect(TokenType::for_);
  expect(TokenType::openParen);
  letstmt init = parseLet();
  expect(TokenType::semi);
  Expr cond = parseExpr();
  expect(TokenType::semi);
  assignstmt update = parseAssign();
  expect(TokenType::closeParen);
  return forstmt{init, cond, update, parseBlock()};
}



assignstmt parseAssign()
{
  Expr target = parseExpr();
  token eq = expect(TokenType::eq);
  // token name = expect(TokenType::ident_lit);
  return assignstmt{eq, target, parseExpr()};
}

statement parseExprOrAssign()
{
  Expr target = parseExpr();
  if(i<TokenVector.size() && TokenVector.at(i).type == TokenType::eq)
  {
    token eq = TokenVector.at(i++);
    return assignstmt{eq, target, parseExpr()};
  }
  return exprstmt{target};
}


bool isTypeToken(TokenType type)
{
  return type == TokenType::int_ || type == TokenType::float_ || type == TokenType::bool_  || type == TokenType::char_ || type == TokenType::null_;
}


token expect(TokenType type)
{
  if(i >= TokenVector.size())
  {
    std::cerr<<filename<<": error:  Expected "<<toStr(type)<<"got EOF"<<std::endl;
    exit(EXIT_FAILURE);
  }
  if(TokenVector.at(i).type != type)
  {
    expected(type, TokenVector.at(i));
  }
  return TokenVector.at(i++); //increments i after returning it
}



void expected(TokenType expectedType, token currToken)
{
  std::cerr<<filename<<":"<<currToken.line<<":"<<currToken.chr<<": error: Expected "<<
    toStr(expectedType)<<" got "<<toStr(currToken.type)<<std::endl;
  exit(EXIT_FAILURE);
}
void expected(std::string str)
{
  std::cerr<<filename<<":"<<TokenVector.at(i>0? i-1:0).line<<":"<<TokenVector.at(i>0? i-1:0).chr<<": error: Expected "<<str<<std::endl;
  exit(EXIT_FAILURE);
}
