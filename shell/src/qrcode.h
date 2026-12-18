#pragma once

// The square picture that a phone's camera reads (a QR code), for giving an
// authenticator app its secret. Only what that takes: text of up to 134 bytes,
// with the least error correction, in the six smallest sizes (ISO/IEC 18004).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace qr {

// The rows of the picture, '1' for a dark square. Nothing if the text is too long.
inline std::vector<std::string> make(const std::string &text)
{
    // By size: bytes of data, of correction in each block, and the blocks.
    constexpr int sizes[6][3] = {{19, 7, 1}, {34, 10, 1}, {55, 15, 1},
                                 {80, 20, 1}, {108, 26, 1}, {136, 18, 2}};
    int version = 0;
    while (version < 6 && text.size() + 2 > static_cast<std::size_t>(sizes[version][0]))
        ++version;
    if (version == 6)
        return {};
    const int dataBytes = sizes[version][0];
    const int correction = sizes[version][1];
    const int blocks = sizes[version][2];
    const int size = 21 + 4 * version;

    // The data: that it is bytes, how many, the bytes, and filling.
    std::vector<int> bits;
    const auto put = [&bits](unsigned value, int length) {
        for (int i = length - 1; i >= 0; --i)
            bits.push_back((value >> i) & 1);
    };
    put(4, 4);
    put(static_cast<unsigned>(text.size()), 8);
    for (const char c : text)
        put(static_cast<unsigned char>(c), 8);
    put(0, std::min<int>(4, dataBytes * 8 - static_cast<int>(bits.size())));
    while (bits.size() % 8 != 0)
        bits.push_back(0);
    for (int filling = 0; static_cast<int>(bits.size()) < dataBytes * 8; ++filling)
        put(filling % 2 == 0 ? 0xEC : 0x11, 8);

    std::vector<std::uint8_t> data(dataBytes, 0);
    for (int i = 0; i < dataBytes * 8; ++i)
        data[i / 8] = static_cast<std::uint8_t>(data[i / 8] | (bits[i] << (7 - i % 8)));

    // Reed-Solomon, over the numbers 0 to 255.
    const auto times = [](int a, int b) {
        int product = 0;
        for (int i = 7; i >= 0; --i) {
            product = (product << 1) ^ ((product >> 7) * 0x11D);
            product ^= ((b >> i) & 1) * a;
        }
        return product;
    };
    std::vector<int> divisor(correction, 0);
    divisor.back() = 1;
    for (int i = 0, root = 1; i < correction; ++i, root = times(root, 2)) {
        for (int j = 0; j < correction; ++j) {
            divisor[j] = times(divisor[j], root);
            if (j + 1 < correction)
                divisor[j] ^= divisor[j + 1];
        }
    }
    const int perBlock = dataBytes / blocks;
    std::vector<std::vector<int>> remainders(blocks, std::vector<int>(correction, 0));
    for (int block = 0; block < blocks; ++block) {
        std::vector<int> &remainder = remainders[block];
        for (int i = 0; i < perBlock; ++i) {
            const int factor = data[block * perBlock + i] ^ remainder.front();
            remainder.erase(remainder.begin());
            remainder.push_back(0);
            for (int j = 0; j < correction; ++j)
                remainder[j] ^= times(divisor[j], factor);
        }
    }
    // A byte from each block in turn, the data first.
    std::vector<int> all;
    for (int i = 0; i < perBlock; ++i) {
        for (int block = 0; block < blocks; ++block)
            all.push_back(data[block * perBlock + i]);
    }
    for (int i = 0; i < correction; ++i) {
        for (int block = 0; block < blocks; ++block)
            all.push_back(remainders[block][i]);
    }

    std::vector<std::string> picture(size, std::string(size, '0'));
    std::vector<std::vector<bool>> fixed(size, std::vector<bool>(size, false));
    const auto set = [&](int x, int y, bool dark) {
        picture[y][x] = dark ? '1' : '0';
        fixed[y][x] = true;
    };

    // The lines that count the squares, the three corners and the small mark.
    for (int i = 0; i < size; ++i) {
        set(6, i, i % 2 == 0);
        set(i, 6, i % 2 == 0);
    }
    const auto rings = [&](int cx, int cy, int reach, bool corner) {
        for (int dy = -reach; dy <= reach; ++dy) {
            for (int dx = -reach; dx <= reach; ++dx) {
                const int x = cx + dx;
                const int y = cy + dy;
                if (x < 0 || y < 0 || x >= size || y >= size)
                    continue;
                const int ring = std::max(std::abs(dx), std::abs(dy));
                set(x, y, corner ? ring != 2 && ring != 4 : ring != 1);
            }
        }
    };
    rings(3, 3, 4, true);
    rings(size - 4, 3, 4, true);
    rings(3, size - 4, 4, true);
    if (version > 0)
        rings(size - 7, size - 7, 2, false);

    // Which mask was used and how much correction there is, twice.
    const auto format = [&](int mask) {
        const int value = (1 << 3) | mask;
        int remainder = value;
        for (int i = 0; i < 10; ++i)
            remainder = (remainder << 1) ^ ((remainder >> 9) * 0x537);
        const int word = ((value << 10) | remainder) ^ 0x5412;
        const auto bit = [word](int i) { return ((word >> i) & 1) != 0; };
        for (int i = 0; i <= 5; ++i)
            set(8, i, bit(i));
        set(8, 7, bit(6));
        set(8, 8, bit(7));
        set(7, 8, bit(8));
        for (int i = 9; i < 15; ++i)
            set(14 - i, 8, bit(i));
        for (int i = 0; i < 8; ++i)
            set(size - 1 - i, 8, bit(i));
        for (int i = 8; i < 15; ++i)
            set(8, size - 15 + i, bit(i));
        set(8, size - 8, true);
    };
    format(0);

    // The bytes go up and down in pairs of columns, from the right.
    std::size_t next = 0;
    for (int right = size - 1; right >= 1; right -= 2) {
        if (right == 6)
            right = 5;
        for (int step = 0; step < size; ++step) {
            for (int side = 0; side < 2; ++side) {
                const int x = right - side;
                const int y = ((right + 1) & 2) == 0 ? size - 1 - step : step;
                if (!fixed[y][x] && next < all.size() * 8) {
                    picture[y][x] = (all[next / 8] >> (7 - next % 8)) & 1 ? '1' : '0';
                    ++next;
                }
            }
        }
    }

    // A mask breaks up what would be hard to read. The one that leaves the
    // least such is used.
    const auto masked = [&](int mask) {
        std::vector<std::string> result = picture;
        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                const bool flips[8] = {(x + y) % 2 == 0,
                                       y % 2 == 0,
                                       x % 3 == 0,
                                       (x + y) % 3 == 0,
                                       (x / 3 + y / 2) % 2 == 0,
                                       x * y % 2 + x * y % 3 == 0,
                                       (x * y % 2 + x * y % 3) % 2 == 0,
                                       ((x + y) % 2 + x * y % 3) % 2 == 0};
                if (!fixed[y][x] && flips[mask])
                    result[y][x] = result[y][x] == '1' ? '0' : '1';
            }
        }
        return result;
    };
    const auto penalty = [size](const std::vector<std::string> &rows) {
        int total = 0;
        int dark = 0;
        for (int turned = 0; turned < 2; ++turned) {
            for (int i = 0; i < size; ++i) {
                std::string line;
                for (int j = 0; j < size; ++j)
                    line += turned ? rows[j][i] : rows[i][j];
                // Long runs, and what looks like a corner.
                for (int j = 0, run = 0; j < size; ++j) {
                    run = j > 0 && line[j] == line[j - 1] ? run + 1 : 1;
                    total += run == 5 ? 3 : run > 5 ? 1 : 0;
                }
                for (const char *like : {"10111010000", "00001011101"}) {
                    for (auto at = line.find(like); at != std::string::npos;
                         at = line.find(like, at + 1)) {
                        total += 40;
                    }
                }
            }
        }
        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                dark += rows[y][x] == '1';
                if (x + 1 < size && y + 1 < size && rows[y][x] == rows[y][x + 1]
                    && rows[y][x] == rows[y + 1][x] && rows[y][x] == rows[y + 1][x + 1]) {
                    total += 3;
                }
            }
        }
        return total + 10 * (std::abs(dark * 100 / (size * size) - 50) / 5);
    };
    int best = 0;
    int least = -1;
    for (int mask = 0; mask < 8; ++mask) {
        format(mask);
        const int score = penalty(masked(mask));
        if (least < 0 || score < least) {
            least = score;
            best = mask;
        }
    }
    format(best);
    return masked(best);
}

}
