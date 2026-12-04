// test_util.h - small helpers shared by the tests.
#pragma once
#include <complex>
#include <utility>
#include <vector>

// Iterative radix-2 FFT, in place. The size must be a power of two.
inline void fft(std::vector<std::complex<double>>& a)
{
    const double PI = 3.14159265358979323846; const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1)
    { std::complex<double> wl = std::polar(1.0, -2 * PI / (double)len);
      for (size_t i = 0; i < n; i += len) { std::complex<double> w = 1; for (size_t k = 0; k < len / 2; ++k) { auto u = a[i + k], v = a[i + k + len / 2] * w; a[i + k] = u + v; a[i + k + len / 2] = u - v; w *= wl; } } }
}
