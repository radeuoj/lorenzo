#include <iostream>
#include <random>

int main() {
    std::random_device rd;     
    std::mt19937_64 eng(rd());

    std::uniform_int_distribution<uint64_t> distr;

    for (int i = 0; i < 49; i++)
        std::cout << distr(eng) << "ull,\n";
}