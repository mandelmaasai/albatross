#pragma once

// The code from the phone at sign-in: six digits that change every 30 seconds,
// as authenticator apps make them (TOTP, RFC 6238). The phone and the computer
// share a secret and both count the time, so nothing is sent anywhere.
//
// Plain C++, for both the helper that runs as administrator
// (system/profiles.cpp) and Albatross itself.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <string>
#include <vector>

namespace totp {

constexpr int stepSeconds = 30;
// What a secret is made of: 20 random bytes, written as 32 letters.
constexpr std::size_t secretBytes = 20;
// The reserve codes, for when the phone is not at hand. Each works once.
constexpr int reserveCodes = 5;

inline std::array<std::uint8_t, 20> sha1(const std::vector<std::uint8_t> &data)
{
    std::uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    std::vector<std::uint8_t> padded = data;
    padded.push_back(0x80);
    while (padded.size() % 64 != 56)
        padded.push_back(0);
    const std::uint64_t bits = static_cast<std::uint64_t>(data.size()) * 8;
    for (int shift = 56; shift >= 0; shift -= 8)
        padded.push_back(static_cast<std::uint8_t>(bits >> shift));

    const auto rotate = [](std::uint32_t value, int by) {
        return static_cast<std::uint32_t>((value << by) | (value >> (32 - by)));
    };
    for (std::size_t block = 0; block < padded.size(); block += 64) {
        std::uint32_t w[80];
        for (int i = 0; i < 16; ++i) {
            w[i] = 0;
            for (int byte = 0; byte < 4; ++byte)
                w[i] = (w[i] << 8) | padded[block + 4 * i + byte];
        }
        for (int i = 16; i < 80; ++i)
            w[i] = rotate(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            const std::uint32_t f = i < 20   ? (b & c) | (~b & d)
                                    : i < 40 ? b ^ c ^ d
                                    : i < 60 ? (b & c) | (b & d) | (c & d)
                                             : b ^ c ^ d;
            const std::uint32_t k = i < 20   ? 0x5A827999
                                    : i < 40 ? 0x6ED9EBA1
                                    : i < 60 ? 0x8F1BBCDC
                                             : 0xCA62C1D6;
            const std::uint32_t next = rotate(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rotate(b, 30);
            b = a;
            a = next;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
    }
    std::array<std::uint8_t, 20> digest{};
    for (int i = 0; i < 20; ++i)
        digest[i] = static_cast<std::uint8_t>(h[i / 4] >> (24 - 8 * (i % 4)));
    return digest;
}

constexpr const char *letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";

inline std::string toBase32(const std::vector<std::uint8_t> &bytes)
{
    std::string text;
    std::uint32_t held = 0;
    int bits = 0;
    for (const std::uint8_t byte : bytes) {
        held = (held << 8) | byte;
        bits += 8;
        while (bits >= 5) {
            bits -= 5;
            text += letters[(held >> bits) & 31];
        }
    }
    if (bits > 0)
        text += letters[(held << (5 - bits)) & 31];
    return text;
}

// Nothing if it is not a secret.
inline std::vector<std::uint8_t> fromBase32(const std::string &text)
{
    std::vector<std::uint8_t> bytes;
    std::uint32_t held = 0;
    int bits = 0;
    for (const char c : text) {
        const char *found = std::find(letters, letters + 32, c);
        if (found == letters + 32)
            return {};
        held = (held << 5) | static_cast<std::uint32_t>(found - letters);
        bits += 5;
        if (bits >= 8) {
            bits -= 8;
            bytes.push_back(static_cast<std::uint8_t>(held >> bits));
        }
    }
    return bytes;
}

inline std::string codeAt(const std::vector<std::uint8_t> &key, std::uint64_t count)
{
    // HMAC-SHA1 of the count.
    std::vector<std::uint8_t> block = key;
    if (block.size() > 64) {
        const auto digest = sha1(block);
        block.assign(digest.begin(), digest.end());
    }
    block.resize(64, 0);
    std::vector<std::uint8_t> inner, outer;
    for (const std::uint8_t byte : block) {
        inner.push_back(byte ^ 0x36);
        outer.push_back(byte ^ 0x5c);
    }
    for (int shift = 56; shift >= 0; shift -= 8)
        inner.push_back(static_cast<std::uint8_t>(count >> shift));
    const auto first = sha1(inner);
    outer.insert(outer.end(), first.begin(), first.end());
    const auto mac = sha1(outer);

    const int at = mac[19] & 15;
    const std::uint32_t number = ((mac[at] & 0x7fu) << 24) | (mac[at + 1] << 16)
                                 | (mac[at + 2] << 8) | mac[at + 3];
    char code[8];
    std::snprintf(code, sizeof code, "%06u", static_cast<unsigned>(number % 1000000u));
    return code;
}

// A code as it is written down or read out, without the spaces.
inline std::string digits(const std::string &code)
{
    std::string kept;
    std::copy_if(code.begin(), code.end(), std::back_inserter(kept),
                 [](char c) { return c != ' '; });
    return kept;
}

// Whether the code is right now, or was or will be in a moment: two clocks are
// seldom quite the same.
inline bool matches(const std::string &secret, const std::string &code, std::int64_t now)
{
    const std::vector<std::uint8_t> key = fromBase32(secret);
    const std::string typed = digits(code);
    if (key.empty() || typed.size() != 6 || now < stepSeconds)
        return false;
    const std::uint64_t count = static_cast<std::uint64_t>(now) / stepSeconds;
    return codeAt(key, count) == typed || codeAt(key, count - 1) == typed
           || codeAt(key, count + 1) == typed;
}

}
