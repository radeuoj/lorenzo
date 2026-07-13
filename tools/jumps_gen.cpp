#include <iostream>
#include <cstdint>

int main() {
    for (int x = 0; x < 7; x++) {
        for (int y = 0; y < 7; y++) {
            // std::cout << x * 7 + y << '\t';
            std::cout << "0b";

            uint64_t m = 0;

            for (int xx = x - 2; xx <= x + 2; xx++) {
                for (int yy = y - 2; yy <= y + 2; yy++) {
                    if (xx < 0 || yy < 0 || xx >= 7 || yy >= 7) {
                        continue;
                    }

                    if (abs(xx - x) == 2 || abs(yy - y) == 2) {
                        // continue;
                        m |= (1ll << (xx * 7 + yy));
                    }

                }
            }

            for (int i = 48; i >= 0; i--) {
                std::cout << ((m & (1ll << i)) != 0);
            }
            // std::cout << m;

            std::cout << ",\n";
        }
    }
}