// Independent easing functions reconstructed from the official signatures and
// the local 18008C930-18008D400 static code/constant evidence.
#define XCGUI_REBUILD_IMPLEMENTATION
#include "xcgui_rebuild.h"
#include <cmath>

namespace {
constexpr double pi = 3.14159265358979323846;
constexpr double elastic_frequency = 20.420352248333657;

float pow10(float value) { return static_cast<float>(std::pow(2.0, static_cast<double>(value * 10.0f))); }
// The original passes (p - 1.0f) to the shared 2^x helper and scales by 10.0 in
// double, which is observably different from scaling in float by one ULP.
double pow2_scaled_exact(float p) { return std::pow(2.0, (static_cast<double>(p) - 1.0) * 10.0); }
float pow2_scaled(float p) { return static_cast<float>(pow2_scaled_exact(p)); }
float expo_in(float p) { return p == 0.0f ? p : pow2_scaled(p); }
float expo_out(float p) { return p == 1.0f ? p : 1.0f - pow10(-p); }
float expo_inout(float p) {
    if (p == 0.0f || p == 1.0f) { return p; }
    if (p < 0.5f) { return expo_in(p * 2.0f) * 0.5f; }
    return 1.0f - expo_in(2.0f - p * 2.0f) * 0.5f;
}
float bounce_out(float p) {
    const double x = p;
    if (x < 0.3636363636363636) { return static_cast<float>(p * 121.0f * p * 0.0625); }
    if (x < 0.7272727272727273) { return static_cast<float>(x * 9.074999999999999 * x - x * 9.9 + 3.4); }
    if (x < 0.9) { return static_cast<float>(x * 12.06648199445983 * x - x * 19.63545706371191 + 8.898060941828255); }
    return static_cast<float>(x * 10.8 * x - x * 20.52 + 10.72);
}
float elastic_in(float p) { return static_cast<float>(pow2_scaled_exact(p) * std::sin(static_cast<double>(p) * elastic_frequency)); }
float elastic_out(float p) { return static_cast<float>(std::sin(static_cast<double>(p + 1.0f) * -elastic_frequency) * std::pow(2.0, static_cast<double>(-p * 10.0f)) + 1.0); }
float elastic_inout(float p) {
    if (p < 0.5f) { return static_cast<float>(std::sin(static_cast<double>(p * 2.0f) * elastic_frequency) * 0.5 * std::pow(2.0, static_cast<double>((p * 20.0f - 10.0f)))); }
    return static_cast<float>((std::sin(static_cast<double>(p * 2.0f) * -elastic_frequency) * std::pow(2.0, static_cast<double>(10.0f - p * 20.0f)) + 2.0) * 0.5);
}
} // namespace

extern "C" float WINAPI XEase_Linear(float pos) { return pos; }

extern "C" float WINAPI XEase_Quad(float p, ease_type_ flag) {
    if (flag == easeIn) { return p * p; }
    if (flag == easeOut) { return -(p - 2.0f) * p; }
    if (p < 0.5f) { return 2.0f * p * p; }
    return 4.0f * p - 2.0f * p * p - 1.0f;
}
extern "C" float WINAPI XEase_Cubic(float p, ease_type_ flag) {
    if (flag == easeIn) { return p * p * p; }
    if (flag == easeOut) { const float x = p - 1.0f; return x * x * x + 1.0f; }
    if (p < 0.5f) { return 4.0f * p * p * p; }
    const float x = 2.0f * p - 2.0f;
    return x * 0.5f * x * x + 1.0f;
}
extern "C" float WINAPI XEase_Quart(float p, ease_type_ flag) {
    if (flag == easeIn) { return p * p * p * p; }
    if (flag == easeOut) { const float x = p - 1.0f; return x * x * x * (1.0f - p) + 1.0f; }
    if (p < 0.5f) { return 8.0f * p * p * p * p; }
    const float x = p - 1.0f;
    return 1.0f - 8.0f * x * x * x * x;
}
extern "C" float WINAPI XEase_Quint(float p, ease_type_ flag) {
    if (flag == easeIn) { return p * p * p * p * p; }
    if (flag == easeOut) { const float x = p - 1.0f; return x * x * x * x * x + 1.0f; }
    if (p < 0.5f) { return 16.0f * p * p * p * p * p; }
    const float x = 2.0f * p - 2.0f;
    return x * 0.5f * x * x * x * x + 1.0f;
}
extern "C" float WINAPI XEase_Sine(float p, ease_type_ flag) {
    if (flag == easeIn) { return static_cast<float>(std::sin(static_cast<double>(p - 1.0f) * pi * 0.5) + 1.0); }
    if (flag == easeOut) { return static_cast<float>(std::sin(static_cast<double>(p) * pi * 0.5)); }
    return static_cast<float>((1.0 - std::cos(static_cast<double>(p) * pi)) * 0.5);
}
extern "C" float WINAPI XEase_Expo(float p, ease_type_ flag) {
    if (flag == easeIn) { return expo_in(p); }
    if (flag == easeOut) { return expo_out(p); }
    return expo_inout(p);
}
extern "C" float WINAPI XEase_Circ(float p, ease_type_ flag) {
    if (flag == easeIn) {
        const float remainder = 1.0f - p * p;
        return static_cast<float>(1.0 - std::sqrt(static_cast<double>(remainder)));
    }
    if (flag == easeOut) { return static_cast<float>(std::sqrt(static_cast<double>((2.0f - p) * p))); }
    if (p < 0.5f) { return static_cast<float>((1.0 - std::sqrt(static_cast<double>(1.0f - p * p * 4.0f))) * 0.5); }
    const float value = -(2.0f * p - 3.0f) * (2.0f * p - 1.0f);
    return static_cast<float>((std::sqrt(static_cast<double>(value)) + 1.0) * 0.5);
}
extern "C" float WINAPI XEase_Elastic(float p, ease_type_ flag) {
    if (flag == easeIn) { return elastic_in(p); }
    if (flag == easeOut) { return elastic_out(p); }
    return elastic_inout(p);
}
extern "C" float WINAPI XEase_Back(float p, ease_type_ flag) {
    if (flag == easeIn) { return p * p * (p * 2.70158f - 1.70158f); }
    if (flag == easeOut) { const float x = p - 1.0f; return x * x * (x * 2.70158f + 1.70158f) + 1.0f; }
    if (p < 0.5f) { return (p * 14.379636f - 5.1898179f) * (p * p); }
    const float x = p - 1.0f;
    return (x * 14.379636f + 5.1898179f) * (x * x) + 1.0f;
}
extern "C" float WINAPI XEase_Bounce(float p, ease_type_ flag) {
    if (flag == easeIn) { return 1.0f - bounce_out(1.0f - p); }
    if (flag == easeOut) { return bounce_out(p); }
    if (p < 0.5f) { return (1.0f - bounce_out(1.0f - p * 2.0f)) * 0.5f; }
    return bounce_out(p * 2.0f - 1.0f) * 0.5f + 0.5f;
}
extern "C" float WINAPI XEase_Ex(float p, int flag) {
    const int method = static_cast<short>(flag);
    const ease_type_ direction = (flag & 0x10000) ? easeIn : (flag & 0x20000) ? easeOut : easeInOut;
    switch (method) {
        case 1: return XEase_Quad(p, direction);
        case 2: return XEase_Cubic(p, direction);
        case 3: return XEase_Quart(p, direction);
        case 4: return XEase_Quint(p, direction);
        case 5: return XEase_Sine(p, direction);
        case 6: return XEase_Expo(p, direction);
        case 7: return XEase_Circ(p, direction);
        case 8: return XEase_Elastic(p, direction);
        case 9: return XEase_Back(p, direction);
        case 10: return XEase_Bounce(p, direction);
        default: return p;
    }
}
