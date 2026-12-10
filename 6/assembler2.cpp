//this is the second version of the assembler where I try to use classes
//and try to have more support for error handdling.
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <sstream>
#include <bitset>
#include <filesystem>
#include <vector>

int Count(const std::string& temp, char character) {
    int sum = 0;
    for (char c : temp) {
        if (c == character) {
            sum++;
        }
    }
    return sum;
};

struct Line {
    std::string instruction;
    unsigned global_line_num;
    int instruction_type;
};

class CleanInstructions {
    private:
        std::vector<Line> cleaned_instructions_list = {};
        unsigned index = 0;
    public:
        CleanInstructions() {};
        bool push(std::string line, unsigned line_num, int type) {
            if (cleaned_instructions_list.size() > 32767) {
                return false;
            }
            cleaned_instructions_list.push_back({line, line_num, type});
            return true;
        }
        int get_size() {
            return cleaned_instructions_list.size();
        }
        bool getline(Line* current) {
            if (current != nullptr && cleaned_instructions_list.size() > index) {
                *current = cleaned_instructions_list[index];
                index++;
                return true;
            }
            return false;
        }
};

class Cleaning {
    private:
        std::string cleaned_line = "";
        bool is_valid_line = true; //if it is only an instruction or a blanc line, is set to false.
    public:
        Cleaning(const std::string& current_line) {
            int current_line_length = current_line.length();
            for (int i = 0; i < current_line_length; i++) {
                char current_char = current_line[i];
                if (current_char == ' ' || current_char == '\t' || current_char == '\r') {
                    continue;
                }
                if (current_char == '/' && i < current_line_length - 1) {
                    if (current_line[i + 1] == '/') {
                        break;
                    }
                }
                cleaned_line += current_char;
            }
            if (cleaned_line.length() < 1) {
                is_valid_line = false;
                return;
            }
        }
        bool is_valid() const {
            return is_valid_line;
        }
        const std::string& get_line() const {
            return cleaned_line;
        }
};

class CTypeInst {
    private:
        std::string comp = "";
        std::string dest = "";
        std::string jump = "";
        std::string error_string;
    public:
        CTypeInst() {};
        bool Load_Instruction (std::string temp_string) {
            comp = "";
            dest = "";
            jump = "";
            if (temp_string.find('=') != std::string::npos) {
                if (Count(temp_string, '=') > 1) {
                    error_string = "C-Type instructions cannot contain more than 1 '=' in the instruction.";
                    return false;
                }
                dest = temp_string.substr(0, temp_string.find('='));
                temp_string = temp_string.substr(temp_string.find('=') + 1);
            }
            if (temp_string.find(';') != std::string::npos) {
                if (Count(temp_string, ';') > 1) {
                    error_string = "C-Type instructions cannot contain more than 1 ';' in the instruction.";
                    return false;
                }
                jump = temp_string.substr(temp_string.find(';') + 1);
                temp_string = temp_string.substr(0, temp_string.find(';'));
            }
            if (temp_string.length() == 0) {
                error_string = "C-Type instruction must contain a comparison.";
                return false;
            }
            comp = temp_string;
            return true;
        }
        std::string getcomp() {
            return comp;
        }
        std::string getdest() {
            return dest;
        }
        std::string getjmp() {
            return jump;
        }
        std::string geterror() {
            return error_string;
        }
};

enum ErrorCode {
    none = 0,
    NoFileDetected = 1,
    WrongFilePath = 2,
    InvalidLabelSyntax = 3,
    InvalidAInstruction = 4,
    DuplicateLabel = 5,
    InvalidVariableName = 6,
    InvalidRegisterSyntax = 7,
    InvalidCompSyntax = 8,
    InvalidJumpSyntax = 9,
    InvalidDestSyntax = 10,
    TooManyArguments = 11,
    InvalidCInstruction = 12,
    TooManyVariables = 13,
    TooManyInstructions = 14
};

enum InstructionType {
    ATypeInstruction = 0,
    CTypeInstruction = 1
};

int main (/*int argc, char* argv[]*/) {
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

    //if (argc < 2) {
    //    std::cerr << "Please append Global file path\nThe command should look like:\tthis_file.exe \"Global_File_Path\"\n";
    //    return ErrorCode::NoFileDetected;
    //}
    //else if (argc > 2) {
    //    std::cerr << "To many arguments appended.\nThe command should look like:\tthis_file.exe \"Global_File_Path\"\n";
    //    return ErrorCode::TooManyArguments;
    //}
    //char* input_path = argv[1];
    std::string input_path = "D:\\NextCloud Sync Folder\\nand2tetris\\projects\\6\\pong\\PongL.asm";
    std::ifstream asm_file(input_path);
    if (!asm_file.is_open()) {
        std::cerr << "File does not exist:\t" << input_path << '\n';
        return ErrorCode::WrongFilePath;
    }
    
    //pass1
    std::string current_line;
    std::string cleaned_line;
    CleanInstructions cleaned_list = {};
    unsigned line_num = 0;
    while (std::getline(asm_file, current_line)) {
        line_num++;
        //cleaning and skipping comments.
        Cleaning line = {current_line};
        if (!line.is_valid()) {
            continue;
        }
        cleaned_line = line.get_line();
        //check if its valid a label
        if (cleaned_line[0] == '(') {
            if (cleaned_line.back() != ')') {                    
                std::cerr << "Invalid Label Syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAll Labels must end with a closing parenthesis ')'.\n";
                return ErrorCode::InvalidLabelSyntax;
            }
            if (cleaned_line.length() <= 2) {
                std::cerr << "Invalid Label Syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAll Labels must be named\n";
                return ErrorCode::InvalidLabelSyntax;
            }
            if (cleaned_line[1] <= '9' && cleaned_line[1] >= '0') {
                std::cerr << "Invalid Label Syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nLabel names cannot start with numbers 0-9.\n";
                return ErrorCode::InvalidLabelSyntax;
            }
            std::string symbol = cleaned_line.substr(1, cleaned_line.length() - 2);
            if (symbol_duplicate_check.find(symbol) != symbol_duplicate_check.end()) {
                std::cerr << "Duplicate Label: " << symbol << " at line: " << std::to_string(symbol_duplicate_check[symbol]) << " and " << line_num << "\nDuplicate Label Declarations are not allowed.\n";
                return ErrorCode::DuplicateLabel;
            }
            char current_char;
            for (int i = 1; i < cleaned_line.length() - 1; i++) {
                current_char = cleaned_line[i];
                if ((current_char <= '9' && current_char >= '0') || (current_char <= 'Z' && current_char >= 'A') || (current_char <= 'z' && current_char >= 'a') || current_char == '_' || current_char == '.' || current_char == '$' || current_char == ':') {
                    continue;
                }
                std::cerr << "Illegal Character(s) in: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAllowed characters: a-z, A-Z, 0-9, _, ., $, and :. \n";
                return ErrorCode::InvalidLabelSyntax;
            }
            symbol_table[symbol] = cleaned_list.get_size();
            symbol_duplicate_check[symbol] = line_num;
            continue;
        }
        //checks if its a valid A-Instrcution
        if (cleaned_line[0] == '@') {
            if (cleaned_line.length() < 2) {
                std::cerr << "The A type instruction: " << cleaned_line << " at line: "<< std::to_string(line_num) << "\nAll A-Type Instruction must contain some sort of number or variable name.\n";
                return ErrorCode::InvalidAInstruction;
            }
            if (cleaned_line[1] <= '9' && cleaned_line[1] >= '0') {
                for (int i = 2; i < cleaned_line.length(); i++) {
                    if (cleaned_line[i] <= '9' && cleaned_line[i] >= '0') {
                        continue;
                    }
                    std::cerr << "Invalid syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAll A-Type Instruction must be composed of a variable name (cannot start with a number) or a valid number.\n";
                    return ErrorCode::InvalidAInstruction;
                }
                if (cleaned_line.length() > 6) {
                    std::cerr << "Invalid syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nA-Type Instruction that have numbers must be in the range: 0-32767.\n";
                    return ErrorCode::InvalidAInstruction;
                }
                if ((std::stoi(cleaned_line.substr(1)) > 32767)) {
                    std::cerr << "Invalid syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nA-Type Instruction that have numbers must be in the range: 0-32767.\n";
                    return ErrorCode::InvalidAInstruction;
                }
            }
            else {
                char current_char;
                for (int i = 1; i < cleaned_line.length(); i++) {
                    current_char = cleaned_line[i];
                    if ((current_char <= '9' && current_char >= '0') || (current_char <= 'Z' && current_char >= 'A') || (current_char <= 'z' && current_char >= 'a') || current_char == '_' || current_char == '.' || current_char == '$' || current_char == ':') {
                        continue;
                    }
                    std::cerr << "Illegal Character(s) in: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAllowed characters: a-z, A-Z, 0-9, _, ., $, and :.\n";
                    return ErrorCode::InvalidAInstruction;
                }
            }
            if (!cleaned_list.push(cleaned_line, line_num, InstructionType::ATypeInstruction)) {
                std::cerr << "Too many instructions, the program has surpassed the limit of 32,768 instruction allows under the Hack platform.\n";
                return ErrorCode::TooManyInstructions;
            }
            continue;
        }
        //checks if its a valid C-Instruction
        if (!(cleaned_line.find('=') != std::string::npos|| cleaned_line.find(';') != std::string::npos)) {
            std::cerr << "Invalid syntax: " << cleaned_line << " at line: " << std::to_string(line_num) << "\nAll C-Type Instruction must have some sort of operation or jump operand.\n";
            return ErrorCode::InvalidCInstruction;
        }
        if (!cleaned_list.push(cleaned_line, line_num, InstructionType::CTypeInstruction)) {
            std::cerr << "Too many instructions, the program has surpassed the limit of 32,768 instruction allows under the Hack platform.\n";
            return ErrorCode::TooManyInstructions;
        }
    }
    asm_file.close();
    if (cleaned_list.get_size() < 1) {
        std::cout << "File didn't contain any Assembly instructions\n";
        return ErrorCode::none;
    }
    Line current_instruction;
    CTypeInst cinst;
    std::string out = "";
    std::string temp;
    int variable_address = 16;
    while (cleaned_list.getline(&current_instruction)) {
        if (current_instruction.instruction_type) {
            //C-Type
            out += "111";
            if (cinst.Load_Instruction(current_instruction.instruction)) {
                temp = cinst.getcomp();
                if (comp_table.find(temp) != comp_table.end()) {
                    out += comp_table[temp];
                }
                else {
                    std::cerr << "Invalid comparison syntax: " << temp << " at line: " << std::to_string(current_instruction.global_line_num) << ".\n";
                    return ErrorCode::InvalidCompSyntax;
                }
                temp = cinst.getdest();
                if (dest_table.find(temp) != dest_table.end()) {
                    out += dest_table[temp];
                }
                else {
                    std::cerr << "Invalid destination syntax: " << temp << " at line: " << std::to_string(current_instruction.global_line_num) << ".\n";
                    return ErrorCode::InvalidDestSyntax;
                }
                temp = cinst.getjmp();
                if (jump_table.find(temp) != jump_table.end()) {
                    out += jump_table[temp];
                }
                else {
                    std::cerr << "Invalid jump syntax: " << temp << " at line: " << std::to_string(current_instruction.global_line_num) << ".\n";
                    return ErrorCode::InvalidJumpSyntax;
                }
            }
            else {
            std::cerr << "Invalid syntax: " << current_instruction.instruction << " at line: " << std::to_string(current_instruction.global_line_num) << '\n' << cinst.geterror() << '\n';
            return ErrorCode::InvalidCInstruction;
            }
        }
        else {
            //A-Type
            out += '0';
            temp = current_instruction.instruction.substr(1);
            if (temp[0] >= '0' && temp[0] <= '9') {
                out += std::bitset<15>(std::stoi(temp)).to_string();
            }
            else {
                if (symbol_table.find(temp) == symbol_table.end()) {
                    symbol_table[temp] = variable_address;
                    if (variable_address < 16384) {
                        variable_address++;
                    }
                    else {
                        std::cerr << "The amount of variables has surpased 16368, which overflows to the SCREEN portion of memory.\n";
                        return ErrorCode::TooManyVariables;
                    }
                }
                out += std::bitset<15>(symbol_table[temp]).to_string();
            }
        }
        out += '\n';
    }
    if (out.back() == '\n') {
        out.pop_back();
    }

    std::filesystem::path output_path = input_path;
    output_path.replace_extension(".hack");

    std::ofstream hack_file(output_path);
    if (!hack_file.is_open()) {
        std::cerr << "Failed to create output file: " << output_path << '\n';
        return WrongFilePath;
    }

    hack_file << out;
    hack_file.close();
}