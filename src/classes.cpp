#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <stdint.h>
#include <string>
#include <cstdio>
#include <utility>

#include "classes.hpp"
using namespace std;



/***** Instruction *****/

Instruction::Instruction(const string &label, 
                        const string &mnemonic, 
                        const vector<string> &operands, 
                        uint16_t address) :
    label(label), 
    mnemonic(mnemonic), 
    operands(operands), 
    address(address) {}



/***** SymbolTable *****/

void SymbolTable::add_label(const string &label, uint16_t address)
{
    labels[label] = address;
}

uint16_t SymbolTable::get_address(const string &label) const
{
    return labels.at(label);
}



/***** Parser *****/

Instruction Parser::parse(const vector<string> &tokens, uint16_t pc)
{
    string label = "";
    string mnemonic = "";
    vector<string> operands = vector<string>();
    uint16_t address = pc;

    size_t start = 0;
    
    // label
    if (tokens[0].back() == ':')
    {
        label = tokens[0];
        label.pop_back();
        start = 1;
    }

    if (start < tokens.size())
        mnemonic = tokens[start++];

    for (size_t i = start; i < tokens.size(); ++i)
        operands.push_back(tokens[i]);

    return Instruction(label, mnemonic, operands, address);
}



/***** Tokenizer *****/

pair<string, string> Tokenizer::split_conditional(const string &line)
{
    pair<string, string> res;

    // we can do this because line is in the cond set
    switch(line[0])
    {
        // jmp
        case 'j':
            res.first = "jmp";
            switch (line[1])
            {
                case 'm':
                    res.second = "always";
                    break;

                case 'z':
                    res.second = "z";
                    break;

                case 'c':
                    res.second = "c";
                    break;

                case 'n':
                    res.second = (line[2] == 'c') ? "nc" : "nz";
                    break;
            }

            break;

        // call
        case 'c':
            res.first = "call";
            switch (line[1])
            {
                case 'a':
                    res.second = "always";
                    break;

                case 'z':
                    res.second = "z";
                    break;

                case 'c':
                    res.second = "c";
                    break;

                case 'n':
                    res.second = (line[2] == 'c') ? "nc" : "nz";
                    break;
            }

            break;

        // ret
        case 'r':
            res.first = "ret";
            switch (line[1])
            {
                case 'e':
                    res.second = "always";
                    break;

                case 'z':
                    res.second = "z";
                    break;

                case 'c':
                    res.second = "c";
                    break;

                case 'n':
                    res.second = (line[2] == 'c') ? "nc" : "nz";
                    break;
            }

            break;
    }

    return res;
} 

vector<string> Tokenizer::tokenize(const string &line)
{
    vector<string> res = vector<string>();
    string buf;
    stringstream ss(line);

    while (ss >> buf)
    {
        // break when reaching a comment
        if (buf[0] == ';')
            return res;

        // remove commas
        if (buf.back() == ',')  
            buf.pop_back();

        for (auto& i : buf)
            i = tolower(i);

        // handle conditionals (jmp, call, ret)
        auto it = conditionals.find(buf);
        if (it != conditionals.end())
        {
            pair<string, string> split = split_conditional(buf);
            res.push_back(split.first);
            res.push_back(split.second);
        }

        else 
            res.push_back(buf);
    }

    return res;
}



/***** OpcodeTable *****/

vector<uint8_t> OpcodeTable::encode(const Instruction &instr, const SymbolTable &symbol_table)
{
    vector<uint8_t> res = vector<uint8_t>();
    uint8_t src, dst, rp, cond;
    uint16_t imm16;

    if (instr.mnemonic.empty()) 
        return res;

    auto it = opcode_table.find(instr.mnemonic);
    if (it == opcode_table.end())
    {
        cerr << "Error: Unknown mnemonic " << instr.mnemonic << endl;
        exit(1);
    }

    // OpcodeInfo of instruction
    const auto &info = it->second;

    switch(info.type)
    {
        case INSTR_FIXED:
            res.push_back(info.base);
            break;

        case INSTR_REG:
            if (instr.mnemonic == "inr" || instr.mnemonic == "dcr")
            {
                dst = regs.at(instr.operands[0]);
                res.push_back(info.base | (dst << 3));
            }

            else 
            {
                src = regs.at(instr.operands[0]);
                res.push_back(info.base | src);
            }

            break;

        case INSTR_MOV:
            dst = regs.at(instr.operands[0]);
            src = regs.at(instr.operands[1]);
            res.push_back(info.base | (dst << 3) | src);
            break;

        case INSTR_REG_IMM8:
            dst = regs.at(instr.operands[0]);
            res.push_back(info.base | (dst << 3));
            res.push_back((uint8_t)strtol(instr.operands[1].c_str(), nullptr, 0));
            break;

        case INSTR_IMM8:
            res.push_back(info.base);
            res.push_back((uint8_t)strtol(instr.operands[0].c_str(), nullptr, 0));
            break;

        case INSTR_IMM16:
            res.push_back(info.base);
            imm16 = (uint16_t)strtol(instr.operands[0].c_str(), nullptr, 0);

            // little endian
            res.push_back(imm16 & 0xFF);
            res.push_back((imm16 >> 8) & 0xFF);
            break;

        case INSTR_COND:
            cond = condition_masks.at(instr.operands[0]);
            res.push_back(info.base | (cond << 3));

            // resolve label for call/jmp
            if (instr.mnemonic != "ret")
            {
                uint16_t addr = symbol_table.get_address(instr.operands[1]);
                res.push_back(addr & 0xFF);
                res.push_back((addr >> 8) & 0xFF);
            }

            break;

        case INSTR_RP:
            rp = reg_pairs.at(instr.operands[0]);
            res.push_back(info.base | (rp << 4));
            break;

        case INSTR_RP_IMM16:
            rp = reg_pairs.at(instr.operands[0]);
            imm16 = (uint16_t)strtol(instr.operands[1].c_str(), nullptr, 0);

            res.push_back(info.base | (rp << 4));
            res.push_back(imm16 & 0xFF);            // little endian
            res.push_back((imm16 >> 8) & 0xFF);
            break;
    }

    return res;
}



/***** Assembler *****/

/*
line by line:
- break line into tokens
- convert tokens to Instruction object
- update symbol table with labels
- increment PC accordingly
- add Instruction to program vector
*/
void Assembler::first_pass(ifstream &src)
{
    uint16_t pc = 0x0800;
    string buf;
    vector<string> tokens;
    Instruction instr;
    
    while (getline(src, buf))
    {
        tokens = tokenizer.tokenize(buf);
        if (tokens.empty()) 
            continue;

        instr = parser.parse(tokens, pc);
        if (!instr.label.empty())
            symbols.add_label(instr.label, pc);

        if (!instr.mnemonic.empty())
        {
            auto it = opcode_table.opcode_table.find(instr.mnemonic);
            if (it == opcode_table.opcode_table.end())
            {
                cerr << "Error: Unknown mnemonic " << instr.mnemonic << endl;
                exit(1);
            }

            pc += opcode_table.size_map.at(instr.mnemonic);
        }

        program_instr.push_back(instr);
    }
}

/*
iterate over program's instructions, 
encode instructions,
store in byte vector
*/
void Assembler::second_pass()
{
    vector<uint8_t> res, instr_vector;

    for (const auto &instr_it: program_instr)
    {
        instr_vector = opcode_table.encode(instr_it, symbols);
        for (auto i: instr_vector)
            program_bytes.push_back(i);
    }
}

void Assembler::write_bin(const string &filename)
{
    ofstream out(filename, ios::out | ios::binary | ios::trunc);
    if (!out)
    {
        cerr << "Error: Cannot open file " << filename << " for writing\n";
        return;
    }

    out.write(reinterpret_cast<const char*>(program_bytes.data()), program_bytes.size());
    cout << "Wrote " << filename << " with " << program_bytes.size() << " bytes\n";

    out.close();
}