 <p align="center">
  <img src="logo.png" alt="CeaseCompiler" width="333">
</p>
[![CI](https://github.com/AMAZINGMAN2/CeaseCompiler/actions/workflows/ci.yml/badge.svg)](https://github.com/AMAZINGMAN2/CeaseCompiler/actions/workflows/ci.yml)
<div align="center">
  <h3>The statically typed, low-level compiler</h3>
</div>

[![Build Status][actions-badge]][actions-url]

[actions-badge]: https://github.com/AMAZINGMAN2/CeaseCompiler/actions/workflows/ci.yml/badge.svg
[actions-url]: https://github.com/AMAZINGMAN2/CeaseCompiler/actions

CeaseCompiler is a statically typed, compiled programming language written in C++, with a custom made lexer, parser, AST, semantic analysis, and LLVM-based code generation. It prioritises low-level integration along with simplicity over some safety features.

This programming language is made for performance

## Compiler Pipeline

```text
Source
  ↓
Lexer
  ↓
Parser
  ↓
Abstract Syntax Tree
  ↓
Semantic Analysis
  ↓
LLVM Intermediate Representation
  ↓
Executable
```

## Design Decisions

### Performance

This programming language is made for performance, and therefore garbage collectors are immediately disregarded. And not for naive reasons.

LLVM is unmatched in terms of optimisation and is the obvious choice that the vast majority of modern programming languages use.

### Syntax

The syntax in the programming language aims to be close to C while balancing keystrokes, readability and traditional keywords.

Although semicolons makes code a cluttered it significantly improves the error messages

For readability we use `//` for comments, `int` for integers, not implementing `i8` or `u8` like Rust or references like in C++, because it introduces ambiguity and makes the code harder to read. This also keeps the syntax close to C's

## Errors

Error messages are one of the most important parts of programming languages, as they are the difference between 5 minutes of debugging and multiple days' worth of debugging.

This programming language is built from the start with error messages in mind.

## Example Code

An example of a Fibonacci function:

```cz
int fib(int a)
{
  if (a == 0){
    return 0;
  }
  if (a == 1){
    return 1;
  }
  return fib(a-1) + fib(a-2);
}

print(fib(20)); // prints 6765
```

An example error:
```
main.cz:8:1: error: Undefined variable 'ax'

```

simple and consise

## Usage

Put your Cease code in a file, for example `main.cz`, then run:

```bash
cease main.cz
```

## TODO

* [x] integer literals
* [x] variables
* [x] variable references
* [x] unary expressions
* [x] binary expressions
* [x] operator precedence
* [x] parentheses
* [x] basic arithmetic
* [x] syntax error messages
* [x] undefined variable errors
* [x] error positions
* [x] comments
* [x] scopes
* [x] reassign variables
* [x] `<`, `>`, `==`, `!=`, `<=`, `>=`
* [x] if/else/elseif/for/while
* [x] types and a typechecker
* [x] pointers and adresses
* [x] other functions like cast etc
* [x] use LLVM IR


## AI USAGE POLICY

Absolutely **NO** code is AI generated.

AI assistance is limited to proofreading this readme.
