#pragma once
// #include "parser.hpp"
// #include "typechecker.hpp"
#include <cstddef>
#include <cstdlib>
#include <ios>
#include <iostream>
#include <new>
#include <optional>
#include <pthread.h>
#include <string>
#include <variant>
#include <vector>


void expected(std::string str);
enum class TokenType
{
  exit, //exit keyword
  openParen, //open parenthesis `(`
  closeParen,//close parenthesis `)`
  int_lit, // integer literal e.g 2 or 5
  let, // the let keyword
  ident_lit, // identifier literals. e.g foo or bar
  eq, // =
  plus,
  minus,
  fslash,
  star,
  openBrace,
  closeBrace,
  greaterthan,
  smallerthan,
  eqEq,
  smallerEq,
  greaterEq,
  notEq,
  bool_lit,
  if_,
  else_,
  elseif_,
  while_,
  for_,
  semi,
  int_,
  float_,
  bool_,
  char_,
  float_lit,
  char_lit,
  amp, // &
  print,
  cast_,
  comma,
  break_,
  continue_,
  return_,
  void_,
  null_,
  class_,
  dot, 
  arrow, // ->
  andAnd,
  orOr,
};

int prec(TokenType type)
{
  switch (type) {
    case TokenType::orOr:
      return 0;
    case TokenType::andAnd:
      return 1;
    case TokenType::eqEq:
    case TokenType::notEq:
      return 2;
    case TokenType::smallerthan:
    case TokenType::greaterEq:
    case TokenType::smallerEq:
    case TokenType::greaterthan:
      return 3;
    case TokenType::plus:
    case TokenType::minus:
      return 4;
    case TokenType::fslash:
    case TokenType::star:
      return 5;
    default:
      return -1;
  }
}

std::string toStr(TokenType type)
{
  switch (type) {
    case TokenType::arrow:
      return "->";
    case TokenType::dot:
      return "`.`";
    case TokenType::class_:
      return "class";
    case TokenType::null_:
      return "null";
    case TokenType::void_:
      return "void";
    case TokenType::return_:
      return "return";
    case TokenType::continue_:
      return "continue";
    case TokenType::break_:
      return "break";
    case TokenType::comma:
      return "`,`";
    case TokenType::cast_:
      return "cast";
    case TokenType::exit:
      return "exit";
    case TokenType::openParen:
      return "`(`";
    case TokenType::closeParen:
      return "`)`";
    case TokenType::int_lit:
      return "Int literal";
    case TokenType::let:
      return "let";
    case TokenType::ident_lit:
      return "Identifier";
    case TokenType::eq:
      return "`=`";
    case TokenType::plus:
      return "`+`";
    case TokenType::minus:
      return "`-`";
    case TokenType::fslash:
      return "`/`";
    case TokenType::star:
      return "`*`";
    case TokenType::openBrace:
      return "`{`";
    case TokenType::closeBrace:
      return "`}`";
    case TokenType::greaterthan:
      return "`>`";
    case TokenType::smallerthan:
      return "`<`";
    case TokenType::eqEq:
      return "`==`";
    case TokenType::notEq:
      return "`!=`";
    case TokenType::greaterEq:
      return "`>=`";
    case TokenType::smallerEq:
      return "`<=`";
    case TokenType::bool_lit:
      return "Boolean Expression";
    case TokenType::if_:
      return "`if`";
    case TokenType::else_:
      return "`else`";
    case TokenType::elseif_:
      return "`elseif`";
    case TokenType::while_:
      return "`while`";
    case TokenType::for_:
      return "for";
    case TokenType::semi:
      return "`;`";
    case TokenType::int_:
      return "int";
    case TokenType::float_:
      return "float";
    case TokenType::bool_:
      return "bool";
    case TokenType::char_:
      return "char";
    case TokenType::float_lit:
      return "float";
    case TokenType::char_lit:
      return "char";
    case TokenType::amp:
      return "`&`";
    case TokenType::print:
      return "print";
    case TokenType::andAnd:
      return "`&&`";
    case TokenType::orOr:
      return "`||`";
  }
}
// A GOOD EXAMPLE OF ABSTRACT SYNTAX TREES. although this implementation differs a little bit
// https://www.slideserve.com/nami/levels-of-programming-languages


struct token // token struct with type because the programming language is statically typed
{
  TokenType type;
  std::optional<std::string> value;
  size_t line;
  size_t chr;
};

struct typeInfo // for pointers and making sure that variables of types int* or int** are handled correctly
{
  TokenType base;
  int depth;
  std::string name = ""; // for classes
  bool operator==(const typeInfo& o) const // overloading ==
  {
    return base == o.base && depth == o.depth && name == o.name;
  } // returns const
  bool operator!=(const typeInfo& o) const{return !(*this == o);} // overloads !=
};


struct identLit
{
  token name;
};

struct intLit
{
  token value;
};


struct boolLit
{
  token value;
};

struct floatLit
{
  token value;
};

struct charLit
{
  token value;
};

struct nullLit{
  token value;
};


struct binExpr; // binary expression eg. 1 (+) 2
struct callExpr; // calling an expr eg fun(a, b)
struct unExpr; // unary expression eg. (-)3
struct castExpr; // cast(int, x) therefore x becomes an integer
struct memberExpr;

using Expr = std::variant<intLit, identLit, binExpr*, nullLit, unExpr*, boolLit, floatLit, charLit, castExpr*, callExpr*, memberExpr*>; 

//https://eli.thegreenplace.net/2012/08/02/parsing-expressions-by-precedence-climbing
// this is for PRECEDENCE CLIMBING

struct memberExpr{ // for object.field
  token field;
  Expr object;
};

struct param
{
  typeInfo type;
  token name;
};


struct classDecl{
  token name;
  std::vector<param> fields;
};

struct returnstmt 
{
  token name;
  std::optional<Expr> value;
};



struct block;

struct funDecl
{
  typeInfo ret;
  token name;
  std::vector<param> params;
  block* body;
};



struct callExpr
{
  token name;
  std::vector<Expr> args;
};


struct unExpr
{
  token op;
  Expr value;
};

struct deref
{
  Expr target;
  Expr value;
};


struct castExpr
{
  token tok;
  typeInfo type;
  Expr value;
};

struct binExpr
{
  Expr left;
  token op;
  Expr right;
};

struct letstmt
{
  typeInfo type;
  token name;
  std::optional<Expr> value;
};

struct exitstmt
{
  Expr value;
};

struct printstmt
{
  Expr value;
};



struct assignstmt
{
  token name;
  Expr target;
  Expr value;
};

struct exprstmt // for statments starting with expressions
{
  Expr value;
};




struct ifbranch
{
  Expr cond;
  block* body;
};

struct ifstmt
{
  std::vector<ifbranch> branches;
  block* elsebody = nullptr;
};


struct whilestmt
{
  Expr cond;
  block* body;
};

struct forstmt
{
  letstmt init;
  Expr cond;
  assignstmt update;
  block* body;
};

struct breakstmt{
  token name;
};

struct continuestmt{
  token name;
};

// add all possible statement here
using statement = std::variant<letstmt, exitstmt, block*, assignstmt, ifstmt, whilestmt, forstmt, printstmt,breakstmt, continuestmt, exprstmt, returnstmt, funDecl*, classDecl>;


struct Program{ // a program is a list of statements.
  std::vector<statement> statements;
};

struct block{ // a program is a list of statements.
  std::vector<statement> statements;
};



std::vector<token> TokenVector;
void lex(const std::string& fileContents)// the verb of the word lexer
{
  auto length = fileContents.length();
  size_t line = 1;
  size_t chr = 1;

char c;
std::string currentToken;
// looping over all the characters in the file and tokenizing/lexing it.
for (unsigned int index = 0; index < length; index++) {
  c = fileContents[index];
  if (std::isalpha(fileContents[index])) // if is alphabetical
    {
      size_t tokenline = line;
      size_t tokenchr = chr;
      currentToken.clear();
      currentToken+=c;
      chr++;
    // loop while the token is alphanumeric
    while(index+1 < length && std::isalnum(fileContents[index+1]))
    {
      index++;
      c = fileContents[index];
      currentToken += c;
      chr++;
    }
    if (currentToken == "exit") //exit keyword
    {
      TokenVector.push_back({TokenType::exit, std::nullopt, tokenline, tokenchr});
    }
    else if (currentToken == "print") //print keyword
    {
      TokenVector.push_back({TokenType::print, std::nullopt, tokenline, tokenchr});
    }
    else if (currentToken == "cast") //cast function
    {
      TokenVector.push_back({TokenType::cast_, std::nullopt, tokenline, tokenchr});
    }
    else if (currentToken == "class") //cast function
    {
      TokenVector.push_back({TokenType::class_, std::nullopt, tokenline, tokenchr});
    }
    else if (currentToken == "false") //exit keyword
    {
      TokenVector.push_back({TokenType::bool_lit, currentToken, tokenline, tokenchr});
    }
    else if (currentToken == "true") //exit keyword
    {
      TokenVector.push_back({TokenType::bool_lit, currentToken, tokenline, tokenchr});
    }
    else if (currentToken == "if")
      TokenVector.push_back({TokenType::if_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "else")
      TokenVector.push_back({TokenType::else_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "elseif")
      TokenVector.push_back({TokenType::elseif_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "while")
      TokenVector.push_back({TokenType::while_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "int")
      TokenVector.push_back({TokenType::int_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "float")
      TokenVector.push_back({TokenType::float_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "bool")
      TokenVector.push_back({TokenType::bool_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "char")
      TokenVector.push_back({TokenType::char_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "for")
      TokenVector.push_back({TokenType::for_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "break")
      TokenVector.push_back({TokenType::break_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "return")
      TokenVector.push_back({TokenType::return_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "void")
      TokenVector.push_back({TokenType::void_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "null")
      TokenVector.push_back({TokenType::null_, std::nullopt, tokenline, tokenchr});
    else if (currentToken == "continue")
      TokenVector.push_back({TokenType::continue_, std::nullopt, tokenline, tokenchr});
    else { // add IF for any characters that cannot be accepted in indentifiers. or any exceptions
      TokenVector.push_back({TokenType::ident_lit, currentToken, tokenline, tokenchr});
    }
  } else if (c == '/' && index + 1 < length && fileContents[index + 1] == '/') {
    while(index < length && fileContents[index] != '\n')
    {
    index++;
    // chr++;
    }
  }
  else if (std::isdigit(c)) {
    size_t tokenline = line;
    size_t tokenchr = chr;
    currentToken.clear();
    bool isFloat = false;
    chr++;
    while((index < length) && (std::isdigit(fileContents[index]) || (!isFloat && fileContents[index] == '.')))
    {
      if(fileContents[index] == '.') {isFloat = true;}
      currentToken += fileContents[index++];
      // index++;
      // c = fileContents[index];
      // currentToken += c;
      chr++;
    }
    index--;
    TokenVector.push_back({isFloat? TokenType::float_lit : TokenType::int_lit, currentToken, tokenline, tokenchr});
  } else if (c == '(') {
    TokenVector.push_back({TokenType::openParen, std::nullopt, line, chr++});
  } else if (c == '+') {
    TokenVector.push_back({TokenType::plus, std::nullopt, line, chr++});
  }  else if (c == '/') {
    TokenVector.push_back({TokenType::fslash, std::nullopt, line, chr++});
  } else if (c == '.') {
    TokenVector.push_back({TokenType::dot, std::nullopt, line, chr++});
  } else if (c == '*') {
    TokenVector.push_back({TokenType::star, std::nullopt, line, chr++});
  } else if (c == ';') {
    TokenVector.push_back({TokenType::semi, std::nullopt, line, chr++});
  }else if (c == '{') {
    TokenVector.push_back({TokenType::openBrace, std::nullopt, line, chr++});
  } else if (c == '}') {
    TokenVector.push_back({TokenType::closeBrace, std::nullopt, line, chr++});
  }  else if (c == ',') {
    TokenVector.push_back({TokenType::comma, std::nullopt, line, chr++});
  } else if (c == ')') {
    TokenVector.push_back({TokenType::closeParen, std::nullopt, line, chr++});

  } else if (c == '\'') {
    chr++;
    index++;
    if(index >= length){expected("closing '");}
    char value = fileContents[index++];
    chr++;
    if (index >= length || fileContents[index] != '\''){expected("closing '");}
    chr++;
    TokenVector.push_back({TokenType::char_lit,std::string(1, value), line, chr-3}); // create copy of value
  } 
  else if (c == '=') {
    if(index + 1 < length && fileContents[index+1] == '=')
    {
      TokenVector.push_back({TokenType::eqEq, std::nullopt, line, chr});
        index++; chr+=2;
    }
    else{
      TokenVector.push_back({TokenType::eq, std::nullopt, line, chr});
      chr++;
    }
  } 
  else if (c == '-') {
    if(index + 1 < length && fileContents[index+1] == '>')
    {
      TokenVector.push_back({TokenType::arrow, std::nullopt, line, chr});
        index++; chr+=2;
    }
    else{
      TokenVector.push_back({TokenType::minus, std::nullopt, line, chr});
      chr++;
    }
  } 
  else if (c == '!') {
    if(index + 1 < length && fileContents[index+1] == '=')
    {
      TokenVector.push_back({TokenType::notEq, std::nullopt, line, chr});
        index++; chr+=2;
    }
    else{
      exit(EXIT_FAILURE);
      TokenVector.push_back({TokenType::eq, std::nullopt, line, chr});
      chr++;
    }
  } 
  else if (c == '<') {
    if(index + 1 < length && fileContents[index+1] == '=')
    {
      TokenVector.push_back({TokenType::smallerEq, std::nullopt, line, chr});
        index++; chr+=2;
    }
    else{
      TokenVector.push_back({TokenType::smallerthan, std::nullopt, line, chr});
      chr++;
    }
  } 
  else if (c == '&') {
    if(index + 1 < length && fileContents[index+1] == '&')
    {
      TokenVector.push_back({TokenType::andAnd, std::nullopt, line, chr});
        index++; chr+=2;
    }
    else{
      TokenVector.push_back({TokenType::amp, std::nullopt, line, chr});
      chr++;
    }
  } 
  else if (c == '|') {
    if(index + 1 < length && fileContents[index+1] == '|')
    {
      TokenVector.push_back({TokenType::orOr, std::nullopt, line, chr});
        index++; chr+=2;
    }
    else{
      std::cerr<<line<<":"<<chr<<": error: Unexpected `|` did you mean `||`\n";
      exit(EXIT_FAILURE);
    }
  } 
  else if (c == '>') {
    if(index + 1 < length && fileContents[index+1] == '=')
    {
      TokenVector.push_back({TokenType::greaterEq, std::nullopt, line, chr});
        index++; chr+=2;
    }
    else{
      TokenVector.push_back({TokenType::greaterthan, std::nullopt, line, chr});
      chr++;
    }
  } 
  else if (c == '\n') {
    line++;
    chr = 1;
  }  else if (c == '\r') {
    continue;
  }else if (std::isspace(c)) {
    chr++;
  } else if (std::iswspace(c)) {
    continue;
  }else {
    std::cerr<<"Syntax Error"<<std::endl;
    exit(EXIT_FAILURE);
  }
}
  // std::cout<<toStr(TokenVector.at(0).type)<<std::endl;
  // std::cout<<TokenVector.at(2).value.value()<<std::endl;
  // std::cout<<"lexed"<<std::endl;
}



//
// void expected(std::string str)
// {
//   std::cerr<<filenamee<<":"<<TokenVector.at(i-1).line<<":"<<TokenVector.at(i-1).chr<<": error: Expected "<<str<<std::endl;
//   exit(EXIT_FAILURE);
// }
