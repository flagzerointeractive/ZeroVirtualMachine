#include "ZVM.hpp"

int main(int argc, char* argv[]) {
    
    ZVM vm;

    vm.Init();
    
    if (argc > 1) {
        vm.LoadProgram(argv[1]);
        vm.Run();
    } else {
        cout << "Usage: " << argv[0] << " <program.zx>\n";
        return 1;
    }
    
    return 0;
}