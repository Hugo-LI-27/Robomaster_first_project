#include <iostream>
#include <memory>
#include <numeric>
#include <vector>

// A toolchain check only: no simulator or game logic.
int main()
{
    static_assert(__cplusplus >= 201703L, "This environment requires C++17.");
    const std::vector<int> values{1, 2, 3, 4};
    const auto total = std::make_unique<int>(
        std::accumulate(values.begin(), values.end(), 0));

    if (*total != 10) {
        std::cerr << "FAIL: C++ runtime check\n";
        return 1;
    }
    std::cout << "PASS: C++17, vector, iterators and unique_ptr; sum=" << *total
              << "; GCC " << __VERSION__ << '\n';
    return 0;
}
