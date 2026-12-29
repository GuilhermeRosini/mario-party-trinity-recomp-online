// Maths that comes out the same, bit for bit, in the Linux and the Windows program.
//
// sin, pow and their kind are each system's own (glibc's, Microsoft's C runtime's), and round their last bit their own
// way. What the program works out with them at its start and writes into the games' memory (a movement put on another
// body, a sound's rate) then differs between the two, and so does everything placed after it: an online match of a
// Linux and a Windows copy parts within its first frames. These are made of +, -, *, / and the square root alone, which
// every x86-64 rounds the same way, and are for whatever reaches a game's memory. What is only drawn or heard may keep
// the system's.
//
// Good to a float's last bit or so, and to about 1e-15 in double: no replacement for libm where that matters.

#pragma once

#include <cstdint>
#include <cstring>

#if defined(__clang__)
#pragma STDC FP_CONTRACT OFF
#endif

namespace same_math {
    namespace detail {
        constexpr double HALF_PI = 1.5707963267948966;
        constexpr double HALF_PI_REST = 6.123233995736766e-17; // what HALF_PI lacks of the real one
        constexpr double LN2 = 0.6931471805599453;
        constexpr double SQRT2 = 1.4142135623730951;

        inline uint64_t bits(double x) {
            uint64_t b;
            std::memcpy(&b, &x, sizeof b);
            return b;
        }

        inline double from_bits(uint64_t b) {
            double x;
            std::memcpy(&x, &b, sizeof x);
            return x;
        }

        inline double root(double x) { return __builtin_sqrt(x); }
        inline double size(double x) { return from_bits(bits(x) & ~(uint64_t(1) << 63)); }
        inline bool negative(double x) { return (bits(x) >> 63) != 0; }
        inline int64_t nearest(double x) { return int64_t(x < 0 ? x - 0.5 : x + 0.5); }

        // Within an eighth of a turn of 0.
        inline double sin_near(double r) {
            double term = r, sum = r;
            for (int i = 1; i < 10; i++) {
                term *= -(r * r) / double((2 * i) * (2 * i + 1));
                sum += term;
            }
            return sum;
        }

        inline double cos_near(double r) {
            double term = 1, sum = 1;
            for (int i = 1; i < 10; i++) {
                term *= -(r * r) / double((2 * i - 1) * (2 * i));
                sum += term;
            }
            return sum;
        }

        // The sine `ahead` quarter turns on from x.
        inline double sine(double x, int ahead) {
            if (!(size(x) < 1e9)) {
                return 0 * (x - x); // no angle of the program's: 0, or no number for none
            }
            const int64_t quarters = nearest(x / HALF_PI);
            const double r = (x - double(quarters) * HALF_PI) - double(quarters) * HALF_PI_REST;
            switch ((quarters + ahead) & 3) {
            case 0: return sin_near(r);
            case 1: return cos_near(r);
            case 2: return -sin_near(r);
            default: return -cos_near(r);
            }
        }

        // Of x from 0 up.
        inline double atan_up(double x) {
            const bool steep = x > 1;
            if (steep) {
                x = 1 / x;
            }
            // Half the angle, twice, for a series that is soon done.
            x = x / (1 + root(1 + x * x));
            x = x / (1 + root(1 + x * x));
            double power = x, sum = 0;
            for (int k = 0; k < 14; k++) {
                sum += (k % 2 != 0 ? -power : power) / double(2 * k + 1);
                power *= x * x;
            }
            return steep ? HALF_PI - 4 * sum : 4 * sum;
        }

        inline double arc(double y, double x) {
            if (y != y || x != x) {
                return y + x;
            }
            const double up = size(y), along = size(x);
            double angle = up == 0 ? 0 : along == 0 ? HALF_PI : atan_up(up / along);
            if (negative(x)) {
                angle = 2 * HALF_PI - angle;
            }
            return negative(y) ? -angle : angle;
        }

        // Of a normal x over 0.
        inline double ln(double x) {
            uint64_t b = bits(x);
            int power = int(b >> 52) - 1023;
            double m = from_bits((b & ((uint64_t(1) << 52) - 1)) | (uint64_t(1023) << 52));
            if (m > SQRT2) {
                m /= 2;
                power++;
            }
            const double s = (m - 1) / (m + 1);
            double term = s, sum = 0;
            for (int k = 0; k < 13; k++) {
                sum += term / double(2 * k + 1);
                term *= s * s;
            }
            return double(power) * LN2 + 2 * sum;
        }

        // e to the x, for x whose answer is a normal number.
        inline double e_to(double x) {
            const int64_t twos = nearest(x / LN2);
            const double r = x - double(twos) * LN2;
            double term = 1, sum = 1;
            for (int i = 1; i < 16; i++) {
                term *= r / double(i);
                sum += term;
            }
            return sum * from_bits(uint64_t(twos + 1023) << 52);
        }
    }

    inline float sin(float x) { return float(detail::sine(x, 0)); }
    inline float cos(float x) { return float(detail::sine(x, 1)); }
    inline float atan2(float y, float x) { return float(detail::arc(y, x)); }
    // x from -1 to 1.
    inline float asin(float x) { return float(detail::arc(x, detail::root(1 - double(x) * double(x)))); }
    inline float hypot(float x, float y) { return float(detail::root(double(x) * double(x) + double(y) * double(y))); }

    // x over 0, as in all three below.
    inline double log(double x) { return detail::ln(x); }
    inline double exp2(double x) { return detail::e_to(x * detail::LN2); }
    // 0 to a power over 0 is 0.
    inline double pow(double x, double y) { return x == 0 ? 0 : detail::e_to(y * detail::ln(x)); }
    inline float pow(float x, float y) { return float(pow(double(x), double(y))); }
}
