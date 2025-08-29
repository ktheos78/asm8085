#include <iostream>
#include <fstream>
#include <string>

#include "classes.hpp"

int main(int argc, char **argv)
{
    Assembler assembler;
    std::ifstream in;
    std::string filename;

    if (argc < 2)
    {
        std::cerr << "Error: Missing input file. Usage: " << argv[0] << " <input file> [output file]\n";
        exit(1);
    }

    // output file
    filename = (argv[2] != nullptr) ? argv[2] : "prog.bin";
    
    in.open(argv[1]);

    // write binary after 2 passes
    assembler.first_pass(in);
    assembler.second_pass();
    assembler.write_bin(filename);

    in.close();
    return 0;
}
