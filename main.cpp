#include <cstdlib>
#include <iostream>
#include <fstream>
#include <string>
#include <unistd.h>
#include <sys/wait.h>
// #include "codegen.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "typechecker.hpp"
#include "llvmgen.hpp"

static int exitCodeOf(int status)
{
  if (WIFEXITED(status)) return WEXITSTATUS(status);
  if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
  return 1;
}

int main (int argc, char *argv[]) {
  if(argc != 2)
  {
    std::cout<<"Usage: cease <FileName>.cz"<<std::endl;
    exit(EXIT_FAILURE);
  }
  else{
  // std::cout<<"running: "<<argv[1]<<std::endl;
  }
  std::ifstream file(argv[1]);
  if(!file) // checking if file is valid
  {
    std::cout<<"unable to open file "<<argv[1]<<std::endl;
    exit(EXIT_FAILURE);
  }
  std::string fileContents, line;
  while(std::getline(file, line))
  {
    fileContents += line + "\n";
  }
  file.close();
  //putting the file into a string, may cause files to only have a size of unsigned int64?? but thats probably more than enough.
  lex(fileContents);
  auto program = parse((std::string)argv[1]);
  typeCheck(program);
  // generator(program);
      std::string ir = compileToIR(program);

    std::string base = "/tmp/cease_" + std::to_string(getpid());
    std::string ll = base + ".ll";
    std::string exe = base + ".out";

    {
        std::ofstream o(ll);
        o << ir;
    }

    std::string cmd = "clang -Wno-override-module '" + ll + "' -o '" + exe + "'";
    int rc = std::system(cmd.c_str());

    std::remove(ll.c_str());

    if (rc != 0) {
        std::cerr << "clang failed\n";
        return 1;
    }

    rc = std::system(("'" + exe + "'").c_str());
    std::remove(exe.c_str());

    return exitCodeOf(rc);
}
    //tokenizing the text inside the file into a vector for now, might change to hashmap or ordered_map or somthing later
