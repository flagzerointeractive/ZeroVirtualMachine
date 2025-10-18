#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdint>
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <cmath>

using namespace std;

#define i64 uint64_t
#define i8 uint8_t

#define MaxStackSize 2097152
#define StackPointer TRAM[0x00000006] 

#define ProgramStartAddress 0x00002864

string GetOpcodeName(uint8_t Opcode) {
    switch (Opcode) {
        case 12: return "LDA";
        case 13: return "STA";
        case 14: return "PUSHR";
        case 15: return "PULLR";
        case 16: return "POP";
        case 17: return "IADDR";
        case 18: return "ISUBR";
        case 19: return "LDAR";
        case 20: return "STAR";
        case 21: return "IDIVR";
        case 22: return "FADDR";
        case 23: return "CPR";
        case 24: return "FSUBR";
        case 25: return "FMULR";
        case 26: return "FDIVR";
        case 27: return "SWAPR";
        case 28: return "FCONV";
        case 29: return "ICONV";
        case 30: return "IVADDR";
        case 31: return "IVSUBR";
        case 32: return "IVMULR";
        case 33: return "IVDIVR";
        case 34: return "FVADDR";
        case 35: return "FVSUBR";
        case 36: return "FVMULR";
        case 37: return "FVDIVR";
        case 38: return "JMP";
        case 39: return "JMPR";
        case 40: return "LDR";
        case 41: return "RET";
        case 42: return "CALL";
        case 43: return "CMPR";
        case 44: return "BIE";
        case 45: return "BIN";
        case 46: return "BIG";
        case 47: return "BIL";
        case 48: return "BIGE";
        case 49: return "BILE";
        case 50: return "ANDR";
        case 51: return "ORR";
        case 52: return "XORR";
        case 53: return "NOTR";
        case 54: return "SHLR";
        case 55: return "SHRR";
        case 56: return "SARR";
        case 57: return "IMULR";
        default: return "NULL";
    }
}

class ZVM {
    public:
        i64 ProgramCounter;
        i64 Registers[32];
        i8 CompareStatus;
        
        vector<i64> StackBank;

        vector<i64> TRAM; // Temporary RAM
        vector<i64> GRAM;

        void Init(){
            ProgramCounter = ProgramStartAddress;
            
            for (int I = 0; I < 32; I++){
                Registers[I] = 0;
            }
            
            CompareStatus = 0;
            
            for (int I = 0; I < ProgramStartAddress; I++){
                TRAM.push_back(0);
            }
            
            srand(time(NULL));
        }

        void LoadProgram(const char *Path){
            std::ifstream File(Path, std::ios::binary | std::ios::ate);
            
            if (!File) {
                cout << "ZVM ERROR: FILE " << Path << " NOT FOUND\n";
                exit(1);
            }

            streamsize Size = File.tellg();
            File.seekg(0, std::ios::beg);

            size_t Count = Size / sizeof(uint64_t);
            vector<uint64_t> Data(Count);

            File.read(reinterpret_cast<char*>(Data.data()), Count * sizeof(uint64_t));

            if (Size % sizeof(uint64_t) != 0) {
                cerr << "ZVM WARNING: file size not aligned to 8 bytes" << endl;
            }

            for (size_t I = 0; I < Data.size(); I++){
                TRAM.push_back(Data.at(I));
            }
        }

        void StackPush(i64 Value) {
            if (StackBank.size() >= MaxStackSize) {
                cout << "ZVM ERROR: STACK OVERFLOW\n";
                exit(1);
            }
            StackBank.push_back(Value);
            StackPointer = StackBank.size() - 1; 
        }

        i64 StackPop() {
            if (StackBank.empty()) {
                cout << "ZVM ERROR: STACK UNDERFLOW\n";
                exit(1);
            }
            i64 Value = StackBank.back();
            StackBank.pop_back();
            StackPointer = StackBank.size() > 0 ? StackBank.size() - 1 : 0;
            return Value;
        }

        i8 VerifyRegister(i8 Register){
            if (Register < 32){
                return Register;
            }
            else {
                cout << "ZVM ERROR: INVALID REGISTER " << int(Register) << "\n";
                exit(1);
            }
        }

        i8 VerifyBank(i8 Bank){
            if (Bank < 2){
                return Bank;
            }
            else {
                cout << "ZVM ERROR: INVALID BANK " << int(Bank) << "\n";
                exit(1);
            }
        }

        void UpdateSpecialAddress(){
            
            if (TRAM[0x00000002] == 1){
                i64 Min = TRAM[0x00000003];
                i64 Max = TRAM[0x00000004];

                if (Max > Min) {
                    TRAM[0x00000005] = Min + (rand() % (Max - Min + 1));
                } else {
                    TRAM[0x00000005] = Min;
                }
                TRAM[0x00000002] = 0;
            }

            if (TRAM[0x00000001] != 0){
                cout << "\nZVM PROGRAM END\n";
                exit(0);
            }
        }

        void ExecuteInstruction(){
            typedef enum {
                LDA    = 12,
                STA    = 13,
                PUSHR  = 14,
                PULLR  = 15,
                POP    = 16,
                IADDR  = 17,
                ISUBR  = 18,
                LDAR   = 19,
                STAR   = 20,
                IDIVR  = 21,
                FADDR  = 22,
                CPR    = 23,
                FSUBR  = 24,
                FMULR  = 25,
                FDIVR  = 26,
                SWAPR  = 27,
                FCONV  = 28,
                ICONV  = 29,
                IVADDR = 30,
                IVSUBR = 31,
                IVMULR = 32,
                IVDIVR = 33,
                FVADDR = 34,
                FVSUBR = 35,
                FVMULR = 36,
                FVDIVR = 37,
                JMP    = 38,
                JMPR   = 39,
                LDR    = 40,
                RET    = 41,
                CALL   = 42,
                CMPR   = 43,
                BIE    = 44,
                BIN    = 45,
                BIG    = 46,
                BIL    = 47,
                BIGE   = 48,
                BILE   = 49,
                ANDR   = 50,
                ORR    = 51,
                XORR   = 52,
                NOTR   = 53,
                SHLR   = 54,
                SHRR   = 55,
                SARR   = 56,
                IMULR  = 57
            } ZVMOpcode;

            if (ProgramCounter >= TRAM.size()) {
                cout << "ZVM ERROR: PC out of bounds\n";
                exit(1);
            }

            i64 Instruction = TRAM[ProgramCounter];
            i8 Chunks[8];

            for (int I = 0; I < 8; ++I) {
                Chunks[I] = (Instruction >> ((7 - I) * 8)) & 0xFF;
            }

            switch (Chunks[0]) {
                case LDA: {
                    i8 Bank = VerifyBank(Chunks[1]);
                    i8 Reg = VerifyRegister(Chunks[2]);
                    i64 Addr = TRAM[ProgramCounter + 1];
                    if (Bank == 0) {
                        if (Addr < TRAM.size()) {
                            Registers[Reg] = TRAM[Addr];
                        }
                    } else {
                        if (Addr < GRAM.size()) {
                            Registers[Reg] = GRAM[Addr];
                        }
                    }
                    ProgramCounter += 2;
                    break;
                }
                
                case STA: {
                    i8 Bank = VerifyBank(Chunks[1]);
                    i8 Reg = VerifyRegister(Chunks[2]);
                    i64 Addr = TRAM[ProgramCounter + 1];
                    if (Bank == 0) {
                        if (Addr < TRAM.size()) {
                            TRAM[Addr] = Registers[Reg];
                        }
                    } else {
                        while (GRAM.size() <= Addr) GRAM.push_back(0);
                        GRAM[Addr] = Registers[Reg];
                    }
                    ProgramCounter += 2;
                    break;
                }
                
                case LDAR: {
                    i8 Bank = VerifyBank(Chunks[1]);
                    i8 Reg = VerifyRegister(Chunks[2]);
                    i8 AddrReg = VerifyRegister(Chunks[3]);
                    i64 Addr = Registers[AddrReg];
                    if (Bank == 0) {
                        if (Addr < TRAM.size()) {
                            Registers[Reg] = TRAM[Addr];
                        }
                    } else {
                        if (Addr < GRAM.size()) {
                            Registers[Reg] = GRAM[Addr];
                        }
                    }
                    ProgramCounter += 1;
                    break;
                }
                
                case STAR: {
                    i8 Bank = VerifyBank(Chunks[1]);
                    i8 Reg = VerifyRegister(Chunks[2]);
                    i8 AddrReg = VerifyRegister(Chunks[3]);
                    i64 Addr = Registers[AddrReg];
                    if (Bank == 0) {
                        if (Addr < TRAM.size()) {
                            TRAM[Addr] = Registers[Reg];
                        }
                    } else {
                        while (GRAM.size() <= Addr) GRAM.push_back(0);
                        GRAM[Addr] = Registers[Reg];
                    }
                    ProgramCounter += 1;
                    break;
                }
                
                case LDR:
                    Registers[VerifyRegister(Chunks[1])] = TRAM[ProgramCounter + 1];
                    ProgramCounter += 2;
                    break;
                
                case CPR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    Registers[Reg1] = Registers[Reg2];
                    ProgramCounter += 1;
                    break;
                }
                
                case SWAPR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    i64 Temp = Registers[Reg1];
                    Registers[Reg1] = Registers[Reg2];
                    Registers[Reg2] = Temp;
                    ProgramCounter += 1;
                    break;
                }
                
                case FCONV: {
                    i8 Reg = VerifyRegister(Chunks[1]);
                    int64_t IntVal = *reinterpret_cast<int64_t*>(&Registers[Reg]);
                    double FloatVal = static_cast<double>(IntVal);
                    Registers[Reg] = *reinterpret_cast<uint64_t*>(&FloatVal);
                    ProgramCounter += 1;
                    break;
                }
                
                case ICONV: {
                    i8 Reg = VerifyRegister(Chunks[1]);
                    double FloatVal = *reinterpret_cast<double*>(&Registers[Reg]);
                    int64_t IntVal = static_cast<int64_t>(FloatVal);
                    Registers[Reg] = *reinterpret_cast<uint64_t*>(&IntVal);
                    ProgramCounter += 1;
                    break;
                }

                case PUSHR:
                    StackPush(Registers[VerifyRegister(Chunks[1])]);
                    ProgramCounter += 1;
                    break;
                
                case PULLR:
                    Registers[VerifyRegister(Chunks[1])] = StackPop();
                    ProgramCounter += 1;
                    break;
                
                case POP:
                    StackPop();
                    ProgramCounter += 1;
                    break;

                case IADDR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    int64_t Val1 = *reinterpret_cast<int64_t*>(&Registers[Reg1]);
                    int64_t Val2 = *reinterpret_cast<int64_t*>(&Registers[Reg2]);
                    int64_t Result = Val1 + Val2;
                    Registers[Reg1] = *reinterpret_cast<uint64_t*>(&Result);
                    ProgramCounter += 1;
                    break;
                }
                
                case ISUBR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    int64_t Val1 = *reinterpret_cast<int64_t*>(&Registers[Reg1]);
                    int64_t Val2 = *reinterpret_cast<int64_t*>(&Registers[Reg2]);
                    int64_t Result = Val1 - Val2;
                    Registers[Reg1] = *reinterpret_cast<uint64_t*>(&Result);
                    ProgramCounter += 1;
                    break;
                }
                
                case IMULR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    int64_t Val1 = *reinterpret_cast<int64_t*>(&Registers[Reg1]);
                    int64_t Val2 = *reinterpret_cast<int64_t*>(&Registers[Reg2]);
                    int64_t Result = Val1 * Val2;
                    Registers[Reg1] = *reinterpret_cast<uint64_t*>(&Result);
                    ProgramCounter += 1;
                    break;
                }
                
                case IDIVR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    int64_t Val1 = *reinterpret_cast<int64_t*>(&Registers[Reg1]);
                    int64_t Val2 = *reinterpret_cast<int64_t*>(&Registers[Reg2]);
                    if (Val2 != 0) {
                        int64_t Result = Val1 / Val2;
                        Registers[Reg1] = *reinterpret_cast<uint64_t*>(&Result);
                    }
                    ProgramCounter += 1;
                    break;
                }

                case FADDR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    double Val1 = *reinterpret_cast<double*>(&Registers[Reg1]);
                    double Val2 = *reinterpret_cast<double*>(&Registers[Reg2]);
                    double Result = Val1 + Val2;
                    Registers[Reg1] = *reinterpret_cast<uint64_t*>(&Result);
                    ProgramCounter += 1;
                    break;
                }
                
                case FSUBR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    double Val1 = *reinterpret_cast<double*>(&Registers[Reg1]);
                    double Val2 = *reinterpret_cast<double*>(&Registers[Reg2]);
                    double Result = Val1 - Val2;
                    Registers[Reg1] = *reinterpret_cast<uint64_t*>(&Result);
                    ProgramCounter += 1;
                    break;
                }
                
                case FMULR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    double Val1 = *reinterpret_cast<double*>(&Registers[Reg1]);
                    double Val2 = *reinterpret_cast<double*>(&Registers[Reg2]);
                    double Result = Val1 * Val2;
                    Registers[Reg1] = *reinterpret_cast<uint64_t*>(&Result);
                    ProgramCounter += 1;
                    break;
                }
                
                case FDIVR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    double Val1 = *reinterpret_cast<double*>(&Registers[Reg1]);
                    double Val2 = *reinterpret_cast<double*>(&Registers[Reg2]);
                    if (Val2 != 0.0) {
                        double Result = Val1 / Val2;
                        Registers[Reg1] = *reinterpret_cast<uint64_t*>(&Result);
                    }
                    ProgramCounter += 1;
                    break;
                }

                case IVADDR: {
                    int64_t V1X = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[1])]);
                    int64_t V1Y = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[2])]);
                    int64_t V1Z = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[3])]);
                    int64_t V2X = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[4])]);
                    int64_t V2Y = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[5])]);
                    int64_t V2Z = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[6])]);
                    int64_t RX = V1X + V2X, RY = V1Y + V2Y, RZ = V1Z + V2Z;
                    Registers[Chunks[1]] = *reinterpret_cast<uint64_t*>(&RX);
                    Registers[Chunks[2]] = *reinterpret_cast<uint64_t*>(&RY);
                    Registers[Chunks[3]] = *reinterpret_cast<uint64_t*>(&RZ);
                    ProgramCounter += 1;
                    break;
                }
                
                case IVSUBR: {
                    int64_t V1X = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[1])]);
                    int64_t V1Y = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[2])]);
                    int64_t V1Z = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[3])]);
                    int64_t V2X = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[4])]);
                    int64_t V2Y = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[5])]);
                    int64_t V2Z = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[6])]);
                    int64_t RX = V1X - V2X, RY = V1Y - V2Y, RZ = V1Z - V2Z;
                    Registers[Chunks[1]] = *reinterpret_cast<uint64_t*>(&RX);
                    Registers[Chunks[2]] = *reinterpret_cast<uint64_t*>(&RY);
                    Registers[Chunks[3]] = *reinterpret_cast<uint64_t*>(&RZ);
                    ProgramCounter += 1;
                    break;
                }
                
                case IVMULR: {
                    int64_t V1X = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[1])]);
                    int64_t V1Y = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[2])]);
                    int64_t V1Z = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[3])]);
                    int64_t V2X = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[4])]);
                    int64_t V2Y = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[5])]);
                    int64_t V2Z = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[6])]);
                    int64_t RX = V1X * V2X, RY = V1Y * V2Y, RZ = V1Z * V2Z;
                    Registers[Chunks[1]] = *reinterpret_cast<uint64_t*>(&RX);
                    Registers[Chunks[2]] = *reinterpret_cast<uint64_t*>(&RY);
                    Registers[Chunks[3]] = *reinterpret_cast<uint64_t*>(&RZ);
                    ProgramCounter += 1;
                    break;
                }
                
                case IVDIVR: {
                    int64_t V1X = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[1])]);
                    int64_t V1Y = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[2])]);
                    int64_t V1Z = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[3])]);
                    int64_t V2X = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[4])]);
                    int64_t V2Y = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[5])]);
                    int64_t V2Z = *reinterpret_cast<int64_t*>(&Registers[VerifyRegister(Chunks[6])]);
                    int64_t RX = V2X != 0 ? V1X / V2X : 0;
                    int64_t RY = V2Y != 0 ? V1Y / V2Y : 0;
                    int64_t RZ = V2Z != 0 ? V1Z / V2Z : 0;
                    Registers[Chunks[1]] = *reinterpret_cast<uint64_t*>(&RX);
                    Registers[Chunks[2]] = *reinterpret_cast<uint64_t*>(&RY);
                    Registers[Chunks[3]] = *reinterpret_cast<uint64_t*>(&RZ);
                    ProgramCounter += 1;
                    break;
                }

                case FVADDR: {
                    double V1X = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[1])]);
                    double V1Y = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[2])]);
                    double V1Z = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[3])]);
                    double V2X = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[4])]);
                    double V2Y = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[5])]);
                    double V2Z = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[6])]);
                    double RX = V1X + V2X, RY = V1Y + V2Y, RZ = V1Z + V2Z;
                    Registers[Chunks[1]] = *reinterpret_cast<uint64_t*>(&RX);
                    Registers[Chunks[2]] = *reinterpret_cast<uint64_t*>(&RY);
                    Registers[Chunks[3]] = *reinterpret_cast<uint64_t*>(&RZ);
                    ProgramCounter += 1;
                    break;
                }
                
                case FVSUBR: {
                    double V1X = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[1])]);
                    double V1Y = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[2])]);
                    double V1Z = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[3])]);
                    double V2X = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[4])]);
                    double V2Y = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[5])]);
                    double V2Z = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[6])]);
                    double RX = V1X - V2X, RY = V1Y - V2Y, RZ = V1Z - V2Z;
                    Registers[Chunks[1]] = *reinterpret_cast<uint64_t*>(&RX);
                    Registers[Chunks[2]] = *reinterpret_cast<uint64_t*>(&RY);
                    Registers[Chunks[3]] = *reinterpret_cast<uint64_t*>(&RZ);
                    ProgramCounter += 1;
                    break;
                }
                
                case FVMULR: {
                    double V1X = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[1])]);
                    double V1Y = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[2])]);
                    double V1Z = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[3])]);
                    double V2X = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[4])]);
                    double V2Y = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[5])]);
                    double V2Z = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[6])]);
                    double RX = V1X * V2X, RY = V1Y * V2Y, RZ = V1Z * V2Z;
                    Registers[Chunks[1]] = *reinterpret_cast<uint64_t*>(&RX);
                    Registers[Chunks[2]] = *reinterpret_cast<uint64_t*>(&RY);
                    Registers[Chunks[3]] = *reinterpret_cast<uint64_t*>(&RZ);
                    ProgramCounter += 1;
                    break;
                }
                
                case FVDIVR: {
                    double V1X = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[1])]);
                    double V1Y = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[2])]);
                    double V1Z = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[3])]);
                    double V2X = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[4])]);
                    double V2Y = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[5])]);
                    double V2Z = *reinterpret_cast<double*>(&Registers[VerifyRegister(Chunks[6])]);
                    double RX = V2X != 0.0 ? V1X / V2X : 0.0;
                    double RY = V2Y != 0.0 ? V1Y / V2Y : 0.0;
                    double RZ = V2Z != 0.0 ? V1Z / V2Z : 0.0;
                    Registers[Chunks[1]] = *reinterpret_cast<uint64_t*>(&RX);
                    Registers[Chunks[2]] = *reinterpret_cast<uint64_t*>(&RY);
                    Registers[Chunks[3]] = *reinterpret_cast<uint64_t*>(&RZ);
                    ProgramCounter += 1;
                    break;
                }

                case JMP:
                    ProgramCounter = TRAM[ProgramCounter + 1];
                    break;
                
                case JMPR:
                    ProgramCounter = Registers[VerifyRegister(Chunks[1])];
                    break;
                
                case RET:
                    ProgramCounter = StackPop();
                    break;

                case CALL:
                    StackPush(ProgramCounter + 2);
                    ProgramCounter = TRAM[ProgramCounter + 1];
                    break;
                
                case CMPR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);

                    int64_t Val1 = *reinterpret_cast<int64_t*>(&Registers[Reg1]);
                    int64_t Val2 = *reinterpret_cast<int64_t*>(&Registers[Reg2]);
                    
                    if (Val1 == Val2) {
                        CompareStatus = 1; 
                    }

                    if (Val1 != Val2) {
                        CompareStatus = 4; 
                    }

                    if (Val1 < Val2) {
                        CompareStatus = 2; 
                    }

                    if (Val1 > Val2) {
                        CompareStatus = 3; 
                    }
                    if (Val1 <= Val2) {
                        CompareStatus = 4; 
                    }

                    if (Val1 >= Val2) {
                        CompareStatus = 5; 
                    }

                    ProgramCounter += 1;
                    break;
                }
                
                case BIE:
                    if (CompareStatus == 1) {
                        StackPush(ProgramCounter + 2);
                        ProgramCounter = TRAM[ProgramCounter + 1];
                    } else {
                        ProgramCounter += 2;
                    }
                    CompareStatus = 0;
                    break;
                
                case BIN:
                    if (CompareStatus == 4) {
                        StackPush(ProgramCounter + 2);
                        ProgramCounter = TRAM[ProgramCounter + 1];
                    } else {
                        ProgramCounter += 2;
                    }
                    CompareStatus = 0;
                    break;
                
                case BIG:
                    if (CompareStatus == 3) {
                        StackPush(ProgramCounter + 2);
                        ProgramCounter = TRAM[ProgramCounter + 1];
                    } else {
                        ProgramCounter += 2;
                    }
                    CompareStatus = 0;
                    break;
                
                case BIL:
                    if (CompareStatus == 2) {
                        StackPush(ProgramCounter + 2);
                        ProgramCounter = TRAM[ProgramCounter + 1];
                    } else {
                        ProgramCounter += 2;
                    }
                    CompareStatus = 0;
                    break;
                
                case BIGE:
                    if (CompareStatus == 5) {
                        StackPush(ProgramCounter + 2);
                        ProgramCounter = TRAM[ProgramCounter + 1];
                    } else {
                        ProgramCounter += 2;
                    }
                    CompareStatus = 0;
                    break;
                
                case BILE:
                    if (CompareStatus == 4) {
                        StackPush(ProgramCounter + 2);
                        ProgramCounter = TRAM[ProgramCounter + 1];
                    } else {
                        ProgramCounter += 2;
                    }
                    CompareStatus = 0;
                    break;

                case ANDR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    i8 Reg3 = VerifyRegister(Chunks[3]);
                    Registers[Reg1] = Registers[Reg2] & Registers[Reg3];
                    ProgramCounter += 1;
                    break;
                }
                
                case ORR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    i8 Reg3 = VerifyRegister(Chunks[3]);
                    Registers[Reg1] = Registers[Reg2] | Registers[Reg3];
                    ProgramCounter += 1;
                    break;
                }
                
                case XORR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    i8 Reg3 = VerifyRegister(Chunks[3]);
                    Registers[Reg1] = Registers[Reg2] ^ Registers[Reg3];
                    ProgramCounter += 1;
                    break;
                }
                
                case NOTR: {
                    i8 Reg1 = VerifyRegister(Chunks[1]);
                    i8 Reg2 = VerifyRegister(Chunks[2]);
                    Registers[Reg1] = ~Registers[Reg2];
                    ProgramCounter += 1;
                    break;
                }
                
                case SHLR: {
                    i8 Dest = VerifyRegister(Chunks[1]);
                    i8 Src = VerifyRegister(Chunks[2]);
                    i8 Amt = VerifyRegister(Chunks[3]);
                    Registers[Dest] = Registers[Src] << Registers[Amt];
                    ProgramCounter += 1;
                    break;
                }
                
                case SHRR: {
                    i8 Dest = VerifyRegister(Chunks[1]);
                    i8 Src = VerifyRegister(Chunks[2]);
                    i8 Amt = VerifyRegister(Chunks[3]);
                    Registers[Dest] = Registers[Src] >> Registers[Amt];
                    ProgramCounter += 1;
                    break;
                }
                
                case SARR: {
                    i8 Dest = VerifyRegister(Chunks[1]);
                    i8 Src = VerifyRegister(Chunks[2]);
                    i8 Amt = VerifyRegister(Chunks[3]);
                    int64_t Val = *reinterpret_cast<int64_t*>(&Registers[Src]);
                    int64_t Result = Val >> Registers[Amt];
                    Registers[Dest] = *reinterpret_cast<uint64_t*>(&Result);
                    ProgramCounter += 1;
                    break;
                }

                default:
                    if (GetOpcodeName(Chunks[0]) == "NULL"){
                        cout << "ZVM ERROR: INSTRUCTION NOT FOUND " << int(Chunks[0]) << "\n";
                        cout << Instruction << "\n";
                    } else {
                        cout << "ZVM ERROR: INSTRUCTION NOT IMPLEMENTED " << GetOpcodeName(Chunks[0]) << "\n";
                    }
                    exit(1);
                    break;
            }

            UpdateSpecialAddress();
        }

        void Run() {
            while (true) {
                ExecuteInstruction();
            }
        }
};