#include <iostream>
#include <set>
#include <string>

int main() {
    std::set<std::string> ready{"manual", "zip"};
    ready.insert("api");
    std::cout << *ready.begin() << '\n';
}
