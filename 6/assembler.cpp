//This is the first rendition of the assembler. I plan on writing a new one soon.
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <sstream>
#include <bitset>
#include <filesystem>

enum ErrorCode {
    none = 0,
    NoFileDetected = 1,
    WrongFilePath = 2,
    InvalidLabelSyntax = 3,
    InvalidAIntruction = 4,
    DuplicateLabel = 5,
    InvalidVariableName = 6,
    InvalidRegisterSyntax = 7,
    InvalidCompSyntax = 8,
    InvalidJumpSyntax = 9
};

int main (int argc, char* argv[]) {
    std::string current_line = "";
    std::string cleaned_instruction = "";
    std::string full_instructions = "";
    std::string symbol = "";
    int instruction_cnt = 0;
    int variable_address = 16;
    int line_num = 0;
    std::unordered_map<std::string, int> symbol_duplicate_check;
    std::unordered_map<std::string, int> symbol_table = {
        {"R0", 0},  {"R1", 1},  {"R2", 2},  {"R3", 3}, 
        {"R4", 4},  {"R5", 5},  {"R6", 6},  {"R7", 7},
        {"R8", 8},  {"R9", 9},  {"R10", 10},{"R11", 11},
        {"R12", 12},{"R13", 13},{"R14", 14},{"R15", 15},
        {"SP", 0},  {"LCL", 1}, {"ARG", 2}, {"THIS", 3},
        {"THAT", 4},{"SCREEN", 16384},      {"KBD", 24576},
    };
    std::unordered_map<std::string, std::string> dest_table = {
        {"",    "000"}, {"M",   "001"}, {"D",   "010"}, {"MD",  "011"}, 
        {"A",   "100"}, {"AM",  "101"}, {"AD",  "110"}, {"AMD", "111"}
    };
    std::unordered_map<std::string, std::string> comp_table = {
        {"0",   "0101010"}, {"1",   "0111111"}, {"-1",  "0111010"}, {"D",   "0001100"},
        {"A",   "0110000"}, {"!D",  "0001101"}, {"!A",  "0110001"}, {"-D",  "0001111"},
        {"-A",  "0110011"}, {"D+1", "0011111"}, {"A+1", "0110111"}, {"D-1", "0001110"},
        {"A-1", "0110010"}, {"D+A", "0000010"}, {"D-A", "0010011"}, {"A-D", "0000111"},
        {"D&A", "0000000"}, {"D|A", "0010101"}, {"M",   "1110000"}, {"!M",  "1110001"},
        {"-M",  "1110011"}, {"M+1", "1110111"}, {"M-1", "1110010"}, {"D+M", "1000010"},
        {"D-M", "1010011"}, {"M-D", "1000111"}, {"D&M", "1000000"}, {"D|M", "1010101"}
    };
    std::unordered_map<std::string, std::string> jump_table = {
        {"", "000"},    {"JGT", "001"},
        {"JEQ", "010"}, {"JGE", "011"},
        {"JLT", "100"}, {"JNE", "101"},
        {"JLE", "110"}, {"JMP", "111"}
    };


    if (argc != 2) {
        std::cerr << "Please append Global file path\n";
        return NoFileDetected;
    }
    char* input_path = argv[1];

    std::ifstream asm_file(input_path);
    if (!asm_file.is_open()) {
        std::cerr << "File does not exist: " << input_path << '\n';
        return WrongFilePath;
    }


    //pass 1 is to create a clean version of the code, stripping away all spaces, tabs, and comments
    //if encoutering a label, it is to add it to the symbol table
    while (std::getline(asm_file, current_line)) {
        line_num++;
        cleaned_instruction = "";
        for (int i = 0; i < current_line.length(); i++) {
            if (current_line[i] == '/' && i + 1 < current_line.length()) {
                if (current_line[i + 1] == '/') {
                    break;
                }
            }
            if (current_line[i] == ' ' || current_line[i] == '\t' || current_line[i] == '\r') {
                continue;
            }
            else {
                cleaned_instruction = cleaned_instruction + current_line[i];
            }
        }
        if (cleaned_instruction.length() == 0) {
            continue;
        }

        if (cleaned_instruction[0] == '@') {
            if (cleaned_instruction.length() <= 1) {
                std::cerr << "Invalid A-Instruction syntax at line: " << line_num << '\n';
                return InvalidAIntruction;
            }
            instruction_cnt++;
        }
        else if (cleaned_instruction[0] == '(') {
            if (cleaned_instruction.length() <= 2 || cleaned_instruction.back() != ')') {
                std::cerr << "Invalid Label syntax at line: " << line_num << '\n';
                return InvalidLabelSyntax;
            }
            symbol = cleaned_instruction.substr(1, cleaned_instruction.length() - 2);
            if (!(symbol_table.contains(symbol))) {
                symbol_table[symbol] = instruction_cnt;
                symbol_duplicate_check[symbol] = line_num;            }
            else {
                std::cerr << "Duplicate Label detected at line: " << symbol_duplicate_check[symbol] << " and line: " << line_num << '\n';
                return DuplicateLabel;
            }
            continue;
        }
        else {
            instruction_cnt++;
        }
        full_instructions = full_instructions + cleaned_instruction + '\n';
    }
    asm_file.close();
    
    //pass 2 will turn the cleaned instruction array into an array of strings denoting the binary representation of the instruction.
    std::istringstream instruction_stream(full_instructions);
    std::string binary = "";
    instruction_cnt = 0;
    while (std::getline(instruction_stream, current_line)) {
        std::string binary_instruction;
        if (current_line[0] == '@') {
            //handle A-Instructions
            binary_instruction = '0';
            if(current_line[1] >= '0' && current_line[1] <= '9') {
                //handles numbers
                for (int i = 1; i < current_line.length(); i++) {
                    if (!(current_line[i] >= '0' && current_line[i] <= '9')) {
                        std::cerr << "Invalid variable name: " << current_line.substr(1) << '\n';
                        return InvalidVariableName;
                    }
                }
                int address = stoi(current_line.substr(1));
                binary_instruction += std::bitset<15>(address).to_string();
            }
            else {
                //handles varibales.
                symbol = current_line.substr(1);
                if (symbol_table.contains(symbol)) {
                    //if variable already exists
                    binary_instruction += std::bitset<15>(symbol_table[symbol]).to_string();
                }
                else {
                    //if variable doesnt exist
                    symbol_table[symbol] = variable_address;
                    binary_instruction += std::bitset<15>(variable_address).to_string();
                    variable_address++;
                }
            }
        }
        else {
            //handle C-Instructions
            binary_instruction = "111";
            std::string dest;
            if (!(current_line.contains('='))) {
                dest = dest_table[""];
            }
            else {
                int eq_pos = current_line.find('=');
                std::string temp = current_line.substr(0, eq_pos);
                if (!(dest_table.contains(temp))) {
                    std::cerr << "Invalid Register Syntax: " << temp << '\n';
                    return InvalidRegisterSyntax;
                }
                dest = dest_table[temp];
                current_line = current_line.substr(eq_pos + 1);
            }

            if (!(current_line.contains(';'))) {
                if (comp_table.contains(current_line)) {
                    binary_instruction += comp_table[current_line];
                    binary_instruction += dest;
                    binary_instruction += "000";
                }
                else {
                    std::cerr << "Invalid Comp Syntax: " << current_line << '\n';
                    return InvalidCompSyntax;
                }
            }
            else {
                int semicolon_pos = current_line.find(';');
                std::string comp = current_line.substr(0, semicolon_pos);
                current_line = current_line.substr(semicolon_pos + 1);
                if (comp_table.contains(comp)) {
                    binary_instruction += comp_table[comp];
                    binary_instruction += dest;
                }
                else {
                    std::cerr << "Invalid Comp Syntax: " << comp << '\n';
                    return InvalidCompSyntax;
                }
                
                if (jump_table.contains(current_line)) {
                    binary_instruction += jump_table[current_line];
                }
                else {
                    std::cerr << "Invalid Jump Syntax: " << current_line << '\n';
                    return InvalidJumpSyntax;
                }
            }
        }
        binary += binary_instruction + '\n';
    }

    if (binary.back() == '\n') {
        binary.pop_back();
    }

    std::filesystem::path output_path = input_path;
    output_path.replace_extension(".hack");

    std::ofstream hack_file(output_path);
    if (!hack_file.is_open()) {
        std::cerr << "Failed to create output file: " << output_path << '\n';
        return WrongFilePath;
    }

    hack_file << binary;
    hack_file.close();

    return none;
}
