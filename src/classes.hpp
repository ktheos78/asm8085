#ifndef CLASSES_HPP
#define CLASSES_HPP

#include <string>
#include <vector>
#include <map>
#include <set>
#include <stdint.h>
#include <utility>

class SymbolTable
{
    public:
        void add_label(const std::string &label, uint16_t address);
        uint16_t get_address(const std::string &label) const;

        std::map<std::string, uint16_t> labels;

};

class Instruction
{
    public:
        Instruction() {}
        Instruction(const std::string &label, 
                    const std::string &mnemonic, 
                    const std::vector<std::string> &operands, 
                    uint16_t address);

        std::string label;
        std::string mnemonic;
        std::vector<std::string> operands;
        uint16_t address;
};

class OpcodeTable
{
    private:
        enum
        {
            INSTR_FIXED = 0,    // eg. hlt, nop
            INSTR_REG,          // eg. ana [reg]
            INSTR_INR_DCR,
            INSTR_MOV,
            INSTR_REG_IMM8,      // eg. mvi [reg], [imm8]
            INSTR_IMM8,         // eg. ani [imm8]
            INSTR_IMM16,        // eg. lda [imm16]
            INSTR_COND,         // eg. jnz, cnz, retnz, jmp
            INSTR_RP,           // eg. inx, stax
            INSTR_RP_IMM16      // eg. lxi [rp] [imm16]
        };

        struct OpcodeInfo
        {
            uint8_t type;
            uint8_t base;
        };

        const std::map<std::string, uint8_t> regs = 
        {
            {"b", 0}, 
            {"c", 1},
            {"d", 2},
            {"e", 3},
            {"h", 4},
            {"l", 5},
            {"m", 6},
            {"a", 7}
        };

        const std::map<std::string, uint8_t> reg_pairs =
        {
            {"b", 0},
            {"d", 1},
            {"h", 2},
            {"sp", 3},
            {"psw", 4}  
        };

        const std::map<std::string, uint8_t> condition_masks =
        {
            {"always", 0},
            {"z", 1},
            {"nc", 2},
            {"c", 3},
            {"nz", 4}
        };

    public:

        std::vector<uint8_t> encode(const Instruction &instr, const SymbolTable &sym);

        std::map<std::string, int> size_map =
        {
            {"", 0},
            {"mov", 1},
            {"add", 1},
            {"adc", 1},
            {"ana", 1},
            {"xra", 1},
            {"ora", 1},
            {"cmp", 1},
            {"inr", 1},
            {"dcr", 1},
            {"nop", 1},
            {"hlt", 1},
            {"xchg", 1},
            {"rlc", 1},
            {"rrc", 1},
            {"ral", 1},
            {"rar", 1},
            {"ret", 1},
            {"ldax", 1},
            {"stax", 1},
            {"inx", 1},
            {"dcx", 1},
            {"push", 1},
            {"pop", 1},

            {"mvi", 2},
            {"adi", 2},
            {"aci", 2},
            {"sui", 2},
            {"ani", 2},
            {"xri", 2},
            {"ori", 2},
            {"cpi", 2},

            {"jmp", 3},
            {"call", 3},
            {"lxi", 3},
            {"lda", 3},
            {"sta", 3},
            {"lhld", 3},
            {"shld", 3}            
        };

        const std::map<std::string, OpcodeInfo> opcode_table =
        {
            { "mov", {INSTR_MOV, 0x40} },

            { "mvi", {INSTR_REG_IMM8, 0x06} },

            { "add", {INSTR_REG, 0x80} },
            { "adc", {INSTR_REG, 0x88} },
            { "ana", {INSTR_REG, 0xA0} },
            { "xra", {INSTR_REG, 0xA8} },
            { "ora", {INSTR_REG, 0xB0} },
            { "cmp", {INSTR_REG, 0xB8} },
            { "inr", {INSTR_REG, 0x04} },
            { "dcr", {INSTR_REG, 0x05} },

            { "jmp", {INSTR_COND, 0xC2} },
            { "call", {INSTR_COND, 0xC4} },
            { "ret", {INSTR_COND, 0xC0} },

            { "lxi", {INSTR_RP_IMM16, 0x01} },

            { "ldax", {INSTR_RP, 0x0A} },
            { "stax", {INSTR_RP, 0x02} },
            { "inx", {INSTR_RP, 0x03} },
            { "dcx", {INSTR_RP, 0x0B} },
            { "push", {INSTR_RP, 0xC5} },
            { "pop", {INSTR_RP, 0xC1} },

            { "nop", {INSTR_FIXED, 0x00} },
            { "hlt", {INSTR_FIXED, 0x76} },
            { "xchg", {INSTR_FIXED, 0xEB} },
            { "rlc", {INSTR_FIXED, 0x07} },
            { "rrc", {INSTR_FIXED, 0x0F} },
            { "ral", {INSTR_FIXED, 0x17} },
            { "rar", {INSTR_FIXED, 0x1F} },

            { "lda", {INSTR_IMM16, 0x3A} },
            { "sta", {INSTR_IMM16, 0x32} },
            { "lhld", {INSTR_IMM16, 0x2A} },
            { "shld", {INSTR_IMM16, 0x22} },

            { "adi", {INSTR_IMM8, 0xC6} },
            { "aci", {INSTR_IMM8, 0xCE} },
            { "sui", {INSTR_IMM8, 0xD6} },
            { "ani", {INSTR_IMM8, 0xE6} },
            { "xri", {INSTR_IMM8, 0xEE} },
            { "ori", {INSTR_IMM8, 0xF6} },
            { "cpi", {INSTR_IMM8, 0xFE} }
        };
};

class Tokenizer
{
    public:
        std::vector<std::string> tokenize(const std::string &line);

    private:
        std::pair<std::string, std::string> split_conditional(const std::string &line);

        const std::set<std::string> conditionals =
        {
            "jmp",
            "jnz",
            "jz",
            "jc",
            "jnc",
            "call",
            "cz",
            "cnz",
            "cc",
            "cnc",
            "ret",
            "rz",
            "rnz",
            "rc",
            "rnc"
        };
};

class Parser
{
    public:
        Instruction parse(const std::vector<std::string> &tokens, uint16_t pc);
};

class Assembler
{
    public:
        void first_pass(std::ifstream &src);
        void second_pass();
        void write_bin(const std::string &filename);

        SymbolTable symbols;
        OpcodeTable opcode_table;
        Parser parser;
        Tokenizer tokenizer;
        std::vector<Instruction> program_instr;
        std::vector<uint8_t> program_bytes;
};

#endif /* CLASSES_HPP */