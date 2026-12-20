#include <iostream>
#include <vector>

bool available(const std::vector<int>& first,
               const std::vector<int>& second, int seat) {
    return first.at(seat - 1) == 0 && second.at(seat - 1) == 0;
}

int main() {
    std::vector<int> first{0, 0, 1}, second{1, 0, 0};
    std::cout << available(first, second, 1) << ' '
              << available(first, second, 2) << '\n';
}
