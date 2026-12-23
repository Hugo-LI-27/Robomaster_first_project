#include <iostream>
#include <memory>
#include <vector>

int main()
{
    std::vector<std::unique_ptr<int>> values;
    values.push_back(std::make_unique<int>(20));
    values.push_back(std::make_unique<int>(22));

    int total = 0;
    for (const auto& value : values) {
        total += *value;
    }
    if (total != 42) {
        std::cerr << "C++ runtime check failed\n";
        return 1;
    }

    std::cout << "CPP_ENVIRONMENT_OK\n"
              << "Compiler: " << __VERSION__ << '\n'
              << "C++ standard: " << __cplusplus << '\n'
              << "vector / unique_ptr check: " << total << '\n';
    return 0;
}
