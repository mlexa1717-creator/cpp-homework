#include <iostream>
#include <string>
#include <vector>

int main() {
    std::vector<std::string> base{"Утро", "", "Вечер"};
    auto draft = base;
    draft.front() = base.back();
    draft.pop_back();
    std::cout << base.front() << '|' << draft.front() << '\n';
}
