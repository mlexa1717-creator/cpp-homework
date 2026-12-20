#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

int main() {
    std::vector<std::pair<int, int>> attempts{
        {24, 105}, {12, 108}, {12, 101}};
    std::sort(attempts.begin(), attempts.end());
    for (const auto& [minute, id] : attempts) {
        std::cout << id << '\n';
    }
}
