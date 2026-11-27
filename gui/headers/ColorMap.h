#pragma once
#include <QColor>
#include <QRgb>
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>

// Maps a normalized value t in [0, 1] to a color using a precomputed
// 256-entry lookup table built by linear interpolation between stops.
class ColorMap {
public:
    struct Stop { double pos; QColor color; };

    static constexpr int kSize = 256;

    // Default: inferno (perceptually uniform, monotonic luminance)
    ColorMap() : ColorMap(infernoStops()) {}
    explicit ColorMap(const std::vector<Stop>& stops) { setStops(stops); }

    static ColorMap inferno()   { return ColorMap(infernoStops()); }
    static ColorMap blackBody() { return ColorMap(blackBodyStops()); }

    static std::vector<Stop> infernoStops()
    {
        // Sampled from matplotlib's "inferno" colormap
        return {
            {0.0, QColor(  0,   0,   4)},
            {0.1, QColor( 22,  11,  57)},
            {0.2, QColor( 66,  10, 104)},
            {0.3, QColor(106,  23, 110)},
            {0.4, QColor(147,  38, 103)},
            {0.5, QColor(188,  55,  84)},
            {0.6, QColor(221,  81,  58)},
            {0.7, QColor(243, 120,  25)},
            {0.8, QColor(252, 165,  10)},
            {0.9, QColor(246, 215,  70)},
            {1.0, QColor(252, 255, 164)},
        };
    }

    static std::vector<Stop> blackBodyStops()
    {
        // Czarny -> czerwony -> żółty -> biały
        return {
            {0.00, QColor(  0,   0,   0)},
            {0.33, QColor(255,   0,   0)},
            {0.66, QColor(255, 255,   0)},
            {1.00, QColor(255, 255, 255)},
        };
    }

    // Needs at least two stops; otherwise the current table is kept.
    void setStops(std::vector<Stop> stops)
    {
        if (stops.size() < 2) return;
        std::sort(stops.begin(), stops.end(),
                  [](const Stop& a, const Stop& b) { return a.pos < b.pos; });

        for (int i = 0; i < kSize; ++i) {
            const double t = double(i) / (kSize - 1);

            size_t k = 1;
            while (k < stops.size() - 1 && stops[k].pos < t) ++k;

            const Stop& a = stops[k - 1];
            const Stop& b = stops[k];
            const double denom = b.pos - a.pos;
            const double f = std::clamp(denom > 0.0 ? (t - a.pos) / denom : 1.0, 0.0, 1.0);

            const int r  = int(std::lround(a.color.red()   + f * (b.color.red()   - a.color.red())));
            const int g  = int(std::lround(a.color.green() + f * (b.color.green() - a.color.green())));
            const int bl = int(std::lround(a.color.blue()  + f * (b.color.blue()  - a.color.blue())));
            m_lut[i] = qRgb(r, g, bl);
        }
    }

    // t in [0, 1]; out-of-range values are clamped, NaN maps to 0
    QRgb color(double t) const
    {
        if (std::isnan(t)) t = 0.0;
        t = std::clamp(t, 0.0, 1.0);
        return m_lut[size_t(std::lround(t * (kSize - 1)))];
    }

private:
    std::array<QRgb, kSize> m_lut{};
};
