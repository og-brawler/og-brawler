#pragma once
// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2021 Jorrit Rouwe
// docs/SimTrigAcos-rationale.md

#include <bit>
#include <cmath>
#include <cstdint>

namespace brawlerPresentation::simTrigPort
{

inline constexpr float kHalfPi = 0.5f * 3.14159265358979323846f;
inline constexpr std::uint32_t kSignBit = 0x80000000u;

inline std::uint32_t signOf(float x)
{
    return std::bit_cast<std::uint32_t>(x) & kSignBit;
}

inline float xorSign(float x, std::uint32_t sign)
{
    return std::bit_cast<float>(std::bit_cast<std::uint32_t>(x) ^ sign);
}

inline float asin(float value)
{
    const std::uint32_t asinSign = signOf(value);
    float a = xorSign(value, asinSign);
    a = a < 1.0f ? a : 1.0f;

    const bool greater = a > 0.5f;
    const float z2 = 0.5f * (1.0f - a);
    const float z = greater ? z2 : a * a;
    const float x = greater ? std::sqrt(z2) : a;

    float r = ((((4.2163199048e-2f * z + 2.4181311049e-2f) * z + 4.5470025998e-2f) * z + 7.4953002686e-2f) * z
        + 1.6666752422e-1f) * z * x + x;
    r = greater ? kHalfPi - (r + r) : r;
    return xorSign(r, asinSign);
}

inline float acos(float value)
{
    return kHalfPi - asin(value);
}

} // namespace brawlerPresentation::simTrigPort
