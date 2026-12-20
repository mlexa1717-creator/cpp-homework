#include <iostream>
#include <memory>
#include <string>

int main() {
    auto first = std::make_shared<const std::string>("AB");
    auto copy = first;
    first = std::make_shared<const std::string>("XY");
    std::cout << *copy << ' ' << *first << '\n';
}
