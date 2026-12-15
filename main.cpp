// main.cpp — Лабораторная работа: Генератор Netpbm (PGM P2 / PPM P3)
// C++17, только STL.
// Сборка MinGW:
// g++ -std=c++17 -Wall -Wextra -Werror -pedantic -finput-charset=UTF-8 -fexec-charset=UTF-8 main.cpp -o netpbm_gen.exe
// MSVC: cl /std:c++17 /utf-8 /EHsc main.cpp

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOGDI
#define NOGDI
#endif
#include <windows.h>
#include <wincon.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

constexpr float PI = 3.14159265358979323846f;

// ==================== Color ====================
struct Color {
    float r{0.0f}, g{0.0f}, b{0.0f}, a{1.0f};

    static Color from_bytes(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha = 255) {
        return Color{red / 255.0f, green / 255.0f, blue / 255.0f, alpha / 255.0f};
    }

    static Color from_norm(float red, float green, float blue, float alpha = 1.0f) {
        return Color{
            std::clamp(red, 0.0f, 1.0f),
            std::clamp(green, 0.0f, 1.0f),
            std::clamp(blue, 0.0f, 1.0f),
            std::clamp(alpha, 0.0f, 1.0f)
        };
    }

    uint8_t to_grayscale() const {
        float y = 0.299f * r + 0.587f * g + 0.114f * b;
        y = std::clamp(y, 0.0f, 1.0f);
        return static_cast<uint8_t>(std::round(y * 255.0f));
    }

    Color lerp(const Color& target, float t) const {
        t = std::clamp(t, 0.0f, 1.0f);
        return Color::from_norm(
            r + (target.r - r) * t,
            g + (target.g - g) * t,
            b + (target.b - b) * t,
            a + (target.a - a) * t
        );
    }

    Color blend(const Color& src) const {
        float sa = std::clamp(src.a, 0.0f, 1.0f);
        float out_a = sa + a * (1.0f - sa);
        if (out_a < 1e-6f) return Color{0, 0, 0, 0};
        return Color::from_norm(
            (src.r * sa + r * a * (1.0f - sa)) / out_a,
            (src.g * sa + g * a * (1.0f - sa)) / out_a,
            (src.b * sa + b * a * (1.0f - sa)) / out_a,
            out_a
        );
    }

    static float distance_rgb(const Color& c1, const Color& c2) {
        float dr = (c1.r - c2.r) * 255.0f;
        float dg = (c1.g - c2.g) * 255.0f;
        float db = (c1.b - c2.b) * 255.0f;
        return std::sqrt(dr * dr + dg * dg + db * db);
    }

    Color operator+(const Color& o) const { return Color::from_norm(r + o.r, g + o.g, b + o.b, a); }
    Color operator-(const Color& o) const { return Color::from_norm(r - o.r, g - o.g, b - o.b, a); }
    Color operator*(float k) const { return Color::from_norm(r * k, g * k, b * k, a); }
};

// ==================== Image ====================
class Image {
    int w_{0}, h_{0};
    std::vector<Color> data_;

public:
    Image() = default;

    Image(int w, int h, Color bg = Color{0, 0, 0, 1}) : w_(w), h_(h) {
        if (w <= 0 || h <= 0) throw std::invalid_argument("Размеры изображения должны быть > 0");
        data_.assign(static_cast<size_t>(w) * h, bg);
    }

    int width() const { return w_; }
    int height() const { return h_; }

    Color& at(int x, int y) {
        if (x < 0 || x >= w_ || y < 0 || y >= h_)
            throw std::out_of_range("Доступ к пикселю за пределами изображения");
        return data_[static_cast<size_t>(y) * w_ + x];
    }

    const Color& at(int x, int y) const {
        if (x < 0 || x >= w_ || y < 0 || y >= h_)
            throw std::out_of_range("Доступ к пикселю за пределами изображения");
        return data_[static_cast<size_t>(y) * w_ + x];
    }

    void clear(Color bg) {
        std::fill(data_.begin(), data_.end(), bg);
    }

    void resize(int new_w, int new_h, Color bg = Color{0, 0, 0, 1}) {
        if (new_w <= 0 || new_h <= 0) throw std::invalid_argument("Размеры изображения должны быть > 0");
        w_ = new_w;
        h_ = new_h;
        data_.assign(static_cast<size_t>(w_) * h_, bg);
    }

    Color* data() { return data_.data(); }
    const Color* data() const { return data_.data(); }
};

// ==================== IPNMExporter ====================
class IPNMExporter {
public:
    virtual ~IPNMExporter() = default;
    virtual void write(const Image& img, std::ostream& out) const = 0;
};

static void write_wrapped_token(std::ostream& out, const std::string& token, int& line_len, int max_len = 70) {
    if (line_len > 0 && line_len + 1 + static_cast<int>(token.size()) > max_len) {
        out << '\n';
        line_len = 0;
    } else if (line_len > 0) {
        out << ' ';
        ++line_len;
    }
    out << token;
    line_len += static_cast<int>(token.size());
}

class P2Exporter : public IPNMExporter {
public:
    void write(const Image& img, std::ostream& out) const override {
        out << "P2\n" << img.width() << " " << img.height() << "\n255\n";
        int line_len = 0;
        for (int y = 0; y < img.height(); ++y) {
            for (int x = 0; x < img.width(); ++x) {
                std::string tok = std::to_string(img.at(x, y).to_grayscale());
                write_wrapped_token(out, tok, line_len);
            }
        }
        if (line_len > 0) out << '\n';
    }
};

class P3Exporter : public IPNMExporter {
public:
    void write(const Image& img, std::ostream& out) const override {
        out << "P3\n" << img.width() << " " << img.height() << "\n255\n";
        int line_len = 0;
        for (int y = 0; y < img.height(); ++y) {
            for (int x = 0; x < img.width(); ++x) {
                const Color& c = img.at(x, y);
                uint8_t r = static_cast<uint8_t>(std::round(std::clamp(c.r, 0.0f, 1.0f) * 255.0f));
                uint8_t g = static_cast<uint8_t>(std::round(std::clamp(c.g, 0.0f, 1.0f) * 255.0f));
                uint8_t b = static_cast<uint8_t>(std::round(std::clamp(c.b, 0.0f, 1.0f) * 255.0f));
                write_wrapped_token(out, std::to_string(r), line_len);
                write_wrapped_token(out, std::to_string(g), line_len);
                write_wrapped_token(out, std::to_string(b), line_len);
            }
        }
        if (line_len > 0) out << '\n';
    }
};

// ==================== Canvas ====================
class Canvas {
    Image img_;
    Color pen_{1, 1, 1, 1};
    bool antialias_{true};

public:
    Canvas(int w, int h, Color bg) : img_(w, h, bg) {}

    Image& image() { return img_; }
    const Image& image() const { return img_; }

    void set_pen(const Color& c) { pen_ = c; }
    Color pen() const { return pen_; }
    void set_antialias(bool aa) { antialias_ = aa; }

    void set_pixel_clipped(int x, int y, const Color& c, bool blend = false) {
        if (x < 0 || x >= img_.width() || y < 0 || y >= img_.height()) return;
        if (blend) {
            img_.at(x, y) = img_.at(x, y).blend(c);
        } else {
            img_.at(x, y) = c;
        }
    }

    void draw_pixel_alpha(int x, int y, const Color& c, float coverage) {
        if (x < 0 || x >= img_.width() || y < 0 || y >= img_.height()) return;
        coverage = std::clamp(coverage, 0.0f, 1.0f);
        if (coverage <= 0.0f) return;
        Color src = c;
        src.a = std::clamp(c.a * coverage, 0.0f, 1.0f);
        img_.at(x, y) = img_.at(x, y).blend(src);
    }

    void set_pixel_strict(int x, int y, const Color& c) {
        img_.at(x, y) = c;
    }

    void save(const std::string& filename, const IPNMExporter& exporter) const {
        std::ofstream ofs(filename);
        if (!ofs) throw std::runtime_error("Не удалось открыть файл для записи: " + filename);
        exporter.write(img_, ofs);
        if (!ofs) throw std::runtime_error("Ошибка записи в файл: " + filename);
    }
};

// ==================== IShape ====================
class IShape {
public:
    virtual ~IShape() = default;
    virtual void draw(Canvas& canvas) const = 0;
};

// ==================== LineSegment ====================
enum class LineAlgorithm { WU_AA, BRESENHAM_THICK };

class LineSegment : public IShape {
    float x0_, y0_, x1_, y1_;
    Color color_;
    LineAlgorithm algo_;
    int thickness_;

public:
    LineSegment(float x0, float y0, float x1, float y1, Color color,
                LineAlgorithm algo = LineAlgorithm::WU_AA, int thickness = 1)
        : x0_(x0), y0_(y0), x1_(x1), y1_(y1), color_(color), algo_(algo), thickness_(thickness) {
        if (thickness_ < 1) throw std::invalid_argument("Толщина линии должна быть >= 1");
    }

    static void draw_wu(Canvas& canvas, float x0, float y0, float x1, float y1, Color c) {
        bool steep = std::abs(y1 - y0) > std::abs(x1 - x0);
        if (steep) {
            std::swap(x0, y0);
            std::swap(x1, y1);
        }
        if (x0 > x1) {
            std::swap(x0, x1);
            std::swap(y0, y1);
        }

        float dx = x1 - x0;
        float dy = y1 - y0;
        float gradient = (std::abs(dx) < 1e-6f) ? 1.0f : dy / dx;

        auto rfpart = [](float v) { return 1.0f - (v - std::floor(v)); };
        auto fpart = [](float v) { return v - std::floor(v); };

        float xend = std::round(x0);
        float yend = y0 + gradient * (xend - x0);
        float xgap = rfpart(x0 + 0.5f);
        int xpxl1 = static_cast<int>(xend);
        int ypxl1 = static_cast<int>(std::floor(yend));

        if (steep) {
            canvas.draw_pixel_alpha(ypxl1, xpxl1, c, rfpart(yend) * xgap);
            canvas.draw_pixel_alpha(ypxl1 + 1, xpxl1, c, fpart(yend) * xgap);
        } else {
            canvas.draw_pixel_alpha(xpxl1, ypxl1, c, rfpart(yend) * xgap);
            canvas.draw_pixel_alpha(xpxl1, ypxl1 + 1, c, fpart(yend) * xgap);
        }
        float intery = yend + gradient;

        xend = std::round(x1);
        yend = y1 + gradient * (xend - x1);
        xgap = rfpart(x1 + 0.5f);
        int xpxl2 = static_cast<int>(xend);
        int ypxl2 = static_cast<int>(std::floor(yend));

        if (xpxl1 != xpxl2) {
            if (steep) {
                canvas.draw_pixel_alpha(ypxl2, xpxl2, c, rfpart(yend) * xgap);
                canvas.draw_pixel_alpha(ypxl2 + 1, xpxl2, c, fpart(yend) * xgap);
            } else {
                canvas.draw_pixel_alpha(xpxl2, ypxl2, c, rfpart(yend) * xgap);
                canvas.draw_pixel_alpha(xpxl2, ypxl2 + 1, c, fpart(yend) * xgap);
            }
        }

        for (int x = xpxl1 + 1; x < xpxl2; ++x) {
            int y = static_cast<int>(std::floor(intery));
            float frac = intery - y;
            if (steep) {
                canvas.draw_pixel_alpha(y, x, c, 1.0f - frac);
                canvas.draw_pixel_alpha(y + 1, x, c, frac);
            } else {
                canvas.draw_pixel_alpha(x, y, c, 1.0f - frac);
                canvas.draw_pixel_alpha(x, y + 1, c, frac);
            }
            intery += gradient;
        }
    }

    static void draw_thick_bresenham(Canvas& canvas, float x0, float y0, float x1, float y1, Color c, int thickness) {
        float dx = x1 - x0;
        float dy = y1 - y0;
        float len = std::sqrt(dx * dx + dy * dy);

        if (len < 1e-6f) {
            int rad = thickness / 2;
            int ix = static_cast<int>(std::round(x0));
            int iy = static_cast<int>(std::round(y0));
            for (int oy = -rad; oy <= rad; ++oy)
                for (int ox = -rad; ox <= rad; ++ox)
                    canvas.set_pixel_clipped(ix + ox, iy + oy, c, false);
            return;
        }

        float nx = -dy / len;
        float ny = dx / len;

        int steps = static_cast<int>(std::ceil(len * 2.0f));
        if (steps < 1) steps = 1;

        float half_t = (thickness - 1) * 0.5f;
        for (int s = 0; s <= steps; ++s) {
            float t = static_cast<float>(s) / steps;
            float px = x0 + dx * t;
            float py = y0 + dy * t;

            int p_steps = std::max(1, thickness * 2);
            for (int p = -p_steps; p <= p_steps; ++p) {
                float offset = (static_cast<float>(p) / p_steps) * half_t;
                float qx = px + nx * offset;
                float qy = py + ny * offset;
                int ix = static_cast<int>(std::round(qx));
                int iy = static_cast<int>(std::round(qy));
                canvas.set_pixel_clipped(ix, iy, c, false);
            }
        }
    }

    static void draw_arc_wu(Canvas& canvas, float cx, float cy, float radius,
                            float a0, float a1, Color c) {
        if (radius <= 0.0f) return;
        int steps = std::max(16, static_cast<int>(std::abs(a1 - a0) * radius * 2.0f));
        float prev_x = cx + radius * std::cos(a0);
        float prev_y = cy + radius * std::sin(a0);
        for (int i = 1; i <= steps; ++i) {
            float ang = a0 + (a1 - a0) * (static_cast<float>(i) / steps);
            float cur_x = cx + radius * std::cos(ang);
            float cur_y = cy + radius * std::sin(ang);
            draw_wu(canvas, prev_x, prev_y, cur_x, cur_y, c);
            prev_x = cur_x;
            prev_y = cur_y;
        }
    }

    void draw(Canvas& canvas) const override {
        if (algo_ == LineAlgorithm::WU_AA) {
            draw_wu(canvas, x0_, y0_, x1_, y1_, color_);
        } else {
            draw_thick_bresenham(canvas, x0_, y0_, x1_, y1_, color_, thickness_);
        }
    }
};

// ==================== Rectangle ====================
class Rectangle : public IShape {
    int cx_, cy_, w_, h_;
    Color border_, fill_;
    int thickness_;
    bool filled_;

public:
    Rectangle(int cx, int cy, int w, int h, Color border, Color fill,
              int thickness = 1, bool filled = false)
        : cx_(cx), cy_(cy), w_(w), h_(h), border_(border), fill_(fill),
          thickness_(thickness), filled_(filled) {
        if (w_ <= 0 || h_ <= 0) throw std::invalid_argument("Ширина и высота прямоугольника должны быть > 0");
        if (thickness_ < 1) throw std::invalid_argument("Толщина линии должна быть >= 1");
    }

    void draw(Canvas& canvas) const override {
        int x_min = cx_ - w_ / 2;
        int y_min = cy_ - h_ / 2;
        int x_max = x_min + w_ - 1;
        int y_max = y_min + h_ - 1;

        if (filled_) {
            for (int y = y_min; y <= y_max; ++y) {
                for (int x = x_min; x <= x_max; ++x) {
                    canvas.set_pixel_clipped(x, y, fill_, false);
                }
            }
        }

        for (int t = 0; t < thickness_; ++t) {
            int xl = x_min + t;
            int xr = x_max - t;
            int yt = y_min + t;
            int yb = y_max - t;
            if (xl > xr || yt > yb) break;

            for (int x = xl; x <= xr; ++x) {
                canvas.set_pixel_clipped(x, yt, border_, false);
                canvas.set_pixel_clipped(x, yb, border_, false);
            }
            for (int y = yt; y <= yb; ++y) {
                canvas.set_pixel_clipped(xl, y, border_, false);
                canvas.set_pixel_clipped(xr, y, border_, false);
            }
        }
    }
};

// ==================== NestedSquares ====================
class NestedSquares : public IShape {
    int cx_, cy_, side_, count_, step_;
    Color c_start_, c_end_;
    int thickness_;

public:
    NestedSquares(int cx, int cy, int side, int count, int step,
                  Color c_start, Color c_end, int thickness = 2)
        : cx_(cx), cy_(cy), side_(side), count_(count), step_(step),
          c_start_(c_start), c_end_(c_end), thickness_(thickness) {
        if (side_ <= 0 || count_ <= 0 || step_ <= 0)
            throw std::invalid_argument("Параметры вложенных квадратов должны быть > 0");
        if (thickness_ < 1) throw std::invalid_argument("Толщина должна быть >= 1");
    }

    void draw(Canvas& canvas) const override {
        for (int i = 0; i < count_; ++i) {
            int s_i = side_ - 2 * i * step_;
            if (s_i <= 0) break;

            float t = (count_ > 1) ? static_cast<float>(i) / (count_ - 1) : 0.0f;
            Color c_i = c_start_.lerp(c_end_, t);

            Rectangle rect(cx_, cy_, s_i, s_i, c_i, c_i, thickness_, false);
            rect.draw(canvas);
        }
    }
};

// ==================== FloodFill ====================
struct Point {
    int x, y;
};

class FloodFill {
public:
    static void fill(Canvas& canvas, int sx, int sy, Color fill_color, float tolerance) {
        Image& img = canvas.image();
        int w = img.width();
        int h = img.height();
        if (sx < 0 || sx >= w || sy < 0 || sy >= h)
            throw std::out_of_range("Затравочная точка вне границ холста");

        Color target = img.at(sx, sy);
        std::vector<uint8_t> visited(static_cast<size_t>(w) * h, 0);
        std::queue<Point> q;
        q.push({sx, sy});
        visited[static_cast<size_t>(sy) * w + sx] = 1;

        const int dx[4] = {1, -1, 0, 0};
        const int dy[4] = {0, 0, 1, -1};

        while (!q.empty()) {
            Point p = q.front();
            q.pop();

            Color& cur = img.at(p.x, p.y);
            if (Color::distance_rgb(cur, target) <= tolerance) {
                cur = fill_color;
                for (int k = 0; k < 4; ++k) {
                    int nx = p.x + dx[k];
                    int ny = p.y + dy[k];
                    if (nx >= 0 && nx < w && ny >= 0 && ny < h) {
                        size_t idx = static_cast<size_t>(ny) * w + nx;
                        if (!visited[idx]) {
                            visited[idx] = 1;
                            if (Color::distance_rgb(img.at(nx, ny), target) <= tolerance) {
                                q.push({nx, ny});
                            }
                        }
                    }
                }
            }
        }
    }
};

// ==================== Polygon ====================
class Polygon : public IShape {
    std::vector<Point> pts_;
    Color border_, fill_;
    bool filled_;
    int thickness_;

public:
    Polygon(std::vector<Point> pts, Color border, Color fill, bool filled = false, int thickness = 1)
        : pts_(std::move(pts)), border_(border), fill_(fill), filled_(filled), thickness_(thickness) {
        if (pts_.size() < 3) throw std::invalid_argument("Многоугольник должен иметь минимум 3 вершины");
        if (thickness_ < 1) throw std::invalid_argument("Толщина должна быть >= 1");
    }

    void draw(Canvas& canvas) const override {
        for (size_t i = 0; i < pts_.size(); ++i) {
            const Point& a = pts_[i];
            const Point& b = pts_[(i + 1) % pts_.size()];
            LineSegment seg(static_cast<float>(a.x), static_cast<float>(a.y),
                            static_cast<float>(b.x), static_cast<float>(b.y),
                            border_,
                            thickness_ == 1 ? LineAlgorithm::WU_AA : LineAlgorithm::BRESENHAM_THICK,
                            thickness_);
            seg.draw(canvas);
        }

        if (filled_) {
            int cx = 0, cy = 0;
            for (const auto& p : pts_) {
                cx += p.x;
                cy += p.y;
            }
            cx /= static_cast<int>(pts_.size());
            cy /= static_cast<int>(pts_.size());

            for (size_t i = 0; i < pts_.size(); ++i) {
                const Point& a = pts_[i];
                const Point& b = pts_[(i + 1) % pts_.size()];
                LineSegment seg(static_cast<float>(a.x), static_cast<float>(a.y),
                                static_cast<float>(b.x), static_cast<float>(b.y),
                                border_, LineAlgorithm::BRESENHAM_THICK, 1);
                seg.draw(canvas);
            }
            FloodFill::fill(canvas, cx, cy, fill_, 0.0f);
            for (size_t i = 0; i < pts_.size(); ++i) {
                const Point& a = pts_[i];
                const Point& b = pts_[(i + 1) % pts_.size()];
                LineSegment seg(static_cast<float>(a.x), static_cast<float>(a.y),
                                static_cast<float>(b.x), static_cast<float>(b.y),
                                border_, LineAlgorithm::WU_AA, thickness_);
                seg.draw(canvas);
            }
        }
    }
};

// ==================== Variant 2: TruchetChessboard ====================
class TruchetChessboard {
public:
    static void generate(Canvas& canvas, int cells_x, int cells_y,
                         Color c0, Color c1, Color pattern_color,
                         bool arcs_mode) {
        if (cells_x <= 0 || cells_y <= 0)
            throw std::invalid_argument("Количество клеток должно быть > 0");

        int w = canvas.image().width();
        int h = canvas.image().height();
        float cell_w = static_cast<float>(w) / cells_x;
        float cell_h = static_cast<float>(h) / cells_y;

        for (int iy = 0; iy < cells_y; ++iy) {
            for (int ix = 0; ix < cells_x; ++ix) {
                int x0 = static_cast<int>(std::round(ix * cell_w));
                int y0 = static_cast<int>(std::round(iy * cell_h));
                int x1 = static_cast<int>(std::round((ix + 1) * cell_w)) - 1;
                int y1 = static_cast<int>(std::round((iy + 1) * cell_h)) - 1;

                Color base = ((ix + iy) % 2 == 0) ? c0 : c1;
                for (int y = y0; y <= y1; ++y) {
                    for (int x = x0; x <= x1; ++x) {
                        canvas.set_pixel_clipped(x, y, base, false);
                    }
                }

                bool orient = ((ix * iy) % 2 == 0);

                if (!arcs_mode) {
                    if (orient) {
                        LineSegment::draw_wu(canvas, static_cast<float>(x0), static_cast<float>(y0),
                                             static_cast<float>(x1), static_cast<float>(y1), pattern_color);
                    } else {
                        LineSegment::draw_wu(canvas, static_cast<float>(x0), static_cast<float>(y1),
                                             static_cast<float>(x1), static_cast<float>(y0), pattern_color);
                    }
                } else {
                    float radius = std::min(cell_w, cell_h) * 0.5f;
                    float cx_left = x0;
                    float cx_right = x1 + 1.0f;
                    float cy_top = y0;
                    float cy_bottom = y1 + 1.0f;

                    if (orient) {
                        LineSegment::draw_arc_wu(canvas, cx_left, cy_top, radius, 0.0f, PI * 0.5f, pattern_color);
                        LineSegment::draw_arc_wu(canvas, cx_right, cy_bottom, radius, PI, PI * 1.5f, pattern_color);
                    } else {
                        LineSegment::draw_arc_wu(canvas, cx_left, cy_bottom, radius, PI * 1.5f, PI * 2.0f, pattern_color);
                        LineSegment::draw_arc_wu(canvas, cx_right, cy_top, radius, PI * 0.5f, PI, pattern_color);
                    }
                }
            }
        }
    }
};

// ==================== Ввод с валидацией ====================
static int read_int(const std::string& prompt, int min_val = std::numeric_limits<int>::min(),
                    int max_val = std::numeric_limits<int>::max()) {
    while (true) {
        std::cout << prompt;
        std::string s;
        if (!std::getline(std::cin, s)) throw std::runtime_error("Обрыв потока ввода");
        size_t first = s.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
            throw std::invalid_argument("Пустой ввод вместо целого числа");
        size_t last = s.find_last_not_of(" \t\r\n");
        s = s.substr(first, last - first + 1);

        try {
            size_t pos = 0;
            int v = std::stoi(s, &pos);
            if (pos != s.size()) throw std::invalid_argument("Лишние символы");
            if (v < min_val || v > max_val)
                throw std::invalid_argument("Значение вне диапазона");
            return v;
        } catch (const std::invalid_argument&) {
            std::cout << "  [Ошибка ввода]: введите целое число.\n";
        } catch (const std::out_of_range&) {
            std::cout << "  [Ошибка ввода]: число слишком велико.\n";
        }
    }
}

static float read_float(const std::string& prompt, float min_val, float max_val) {
    while (true) {
        std::cout << prompt;
        std::string s;
        if (!std::getline(std::cin, s)) throw std::runtime_error("Обрыв потока ввода");
        try {
            size_t pos = 0;
            float v = std::stof(s, &pos);
            if (pos != s.size()) throw std::invalid_argument("Некорректное число");
            if (v < min_val || v > max_val)
                throw std::invalid_argument("Значение вне диапазона");
            return v;
        } catch (const std::invalid_argument&) {
            std::cout << "  [Ошибка ввода]: введите вещественное число.\n";
        } catch (const std::out_of_range&) {
            std::cout << "  [Ошибка ввода]: число вне допустимых пределов.\n";
        }
    }
}

static Color read_color(const std::string& prompt) {
    while (true) {
        std::cout << prompt << " (R G B, 0..255): ";
        std::string line;
        if (!std::getline(std::cin, line)) throw std::runtime_error("Обрыв потока ввода");
        std::istringstream iss(line);
        int r, g, b;
        if ((iss >> r >> g >> b) && !(iss >> std::ws && !iss.eof())) {
            if (r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255) {
                return Color::from_bytes(static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b));
            }
            std::cout << "  [Ошибка]: каналы должны быть в диапазоне 0..255.\n";
        } else {
            std::cout << "  [Ошибка]: введите три целых числа через пробел.\n";
        }
    }
}

static std::string read_filename(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string s;
        if (!std::getline(std::cin, s)) throw std::runtime_error("Обрыв потока ввода");
        if (!s.empty()) return s;
        std::cout << "  [Ошибка]: имя файла не может быть пустым.\n";
    }
}

static void save_with_format_dialog(const Canvas& canvas, const std::string& default_base) {
    int fmt = read_int("Формат файла (1 - PPM P3, 2 - PGM P2): ", 1, 2);
    std::string def = default_base + (fmt == 1 ? ".ppm" : ".pgm");
    std::string fname = read_filename("Имя файла для сохранения (по умолчанию " + def + "): ");
    if (fname.empty()) fname = def;

    if (fmt == 1) {
        P3Exporter exp;
        canvas.save(fname, exp);
    } else {
        P2Exporter exp;
        canvas.save(fname, exp);
    }
    std::cout << "[Информация]: Данные успешно записаны в файл " << fname
              << " (размер: " << canvas.image().width() << "x" << canvas.image().height() << ").\n";
}

// ==================== Меню ====================
static void print_menu() {
    std::cout << "\n=== Графический генератор Netpbm (C++17 Engine) ===\n"
              << "1. Отрисовка прямоугольника и вложенных квадратов\n"
              << "2. Отрезок: алгоритм Ву (Anti-Aliased) / Толстый Брезенхем\n"
              << "3. Алгоритм заливки области (Flood Fill) и многоугольник\n"
              << "4. Вариант 2: Процедурная доска с плитами Трюше\n"
              << "0. Выход из программы\n";
}

static void task1_shapes() {
    std::cout << "\n--- Задание 1: Прямоугольник и вложенные квадраты ---\n";
    int w = read_int("Ширина холста: ", 1, 4096);
    int h = read_int("Высота холста: ", 1, 4096);
    Color bg = read_color("Цвет фона");

    int choice = read_int("Режим (1 - Один прямоугольник, 2 - Вложенные квадраты): ", 1, 2);
    Canvas canvas(w, h, bg);

    if (choice == 1) {
        int cx = read_int("Центр cx: ");
        int cy = read_int("Центр cy: ");
        int rw = read_int("Ширина W: ", 1);
        int rh = read_int("Высота H: ", 1);
        int filled = read_int("Заливка (0 - нет, 1 - да): ", 0, 1);
        int thick = read_int("Толщина линии: ", 1, 50);
        Color border = read_color("Цвет контура");
        Color fill = read_color("Цвет заливки");

        Rectangle rect(cx, cy, rw, rh, border, fill, thick, filled != 0);
        rect.draw(canvas);
    } else {
        int cx = read_int("Центр cx: ");
        int cy = read_int("Центр cy: ");
        int side = read_int("Начальная сторона S: ", 1);
        int count = read_int("Количество квадратов N: ", 1);
        int step = read_int("Шаг уменьшения d: ", 1);
        Color c_start = read_color("Начальный цвет C_start");
        Color c_end = read_color("Конечный цвет C_end");

        NestedSquares ns(cx, cy, side, count, step, c_start, c_end, 2);
        ns.draw(canvas);
    }

    std::cout << "[Успех]: Объекты скомпонованы.\n";
    save_with_format_dialog(canvas, "shapes");
}

static void task2_line() {
    std::cout << "\n--- Отрезок линии (Алгоритм Ву / Брезенхем) ---\n";
    int w = read_int("Ширина холста: ", 1, 4096);
    int h = read_int("Высота холста: ", 1, 4096);
    float x0 = static_cast<float>(read_int("Координата x0: "));
    float y0 = static_cast<float>(read_int("Координата y0: "));
    float x1 = static_cast<float>(read_int("Координата x1: "));
    float y1 = static_cast<float>(read_int("Координата y1: "));
    int algo = read_int("Выберите алгоритм (1 - Ву [Anti-Aliased], 2 - Брезенхем [Толщина]): ", 1, 2);
    int thick = 1;
    if (algo == 2) thick = read_int("Толщина линии T >= 1: ", 1, 50);

    Color line_color = read_color("Цвет линии RGB");
    Color bg = read_color("Цвет фона RGB");

    Canvas canvas(w, h, bg);
    LineSegment seg(x0, y0, x1, y1, line_color,
                    algo == 1 ? LineAlgorithm::WU_AA : LineAlgorithm::BRESENHAM_THICK, thick);
    seg.draw(canvas);

    std::cout << "[Успех]: Объекты скомпонованы. Отрезок отрисован.\n";
    save_with_format_dialog(canvas, "line_wu");
}

static void task3_floodfill_polygon() {
    std::cout << "\n--- Задание 3: Многоугольник и Flood Fill ---\n";
    int w = read_int("Ширина холста: ", 1, 4096);
    int h = read_int("Высота холста: ", 1, 4096);
    Color bg = read_color("Цвет фона");

    Canvas canvas(w, h, bg);

    int n = read_int("Количество вершин многоугольника (>=3): ", 3, 100);
    std::vector<Point> pts;
    for (int i = 0; i < n; ++i) {
        int x = read_int("Вершина " + std::to_string(i + 1) + " x: ");
        int y = read_int("Вершина " + std::to_string(i + 1) + " y: ");
        pts.push_back({x, y});
    }

    Color border = read_color("Цвет границы многоугольника");
    Color fill = read_color("Цвет заливки многоугольника");
    int use_poly_fill = read_int("Залить через Polygon (1) или отдельным Flood Fill (2)?: ", 1, 2);

    if (use_poly_fill == 1) {
        Polygon poly(pts, border, fill, true, 1);
        poly.draw(canvas);
    } else {
        Polygon poly(pts, border, bg, false, 1);
        poly.draw(canvas);
        int sx = read_int("Затравочная точка x: ");
        int sy = read_int("Затравочная точка y: ");
        float tol = read_float("Допуск цвета epsilon (0..442): ", 0.0f, 442.0f);
        FloodFill::fill(canvas, sx, sy, fill, tol);
    }

    std::cout << "[Успех]: Многоугольник и заливка выполнены.\n";
    save_with_format_dialog(canvas, "polygon_fill");
}

static void task4_variant2() {
    std::cout << "\n--- Вариант 2: Шахматная доска и плиты Трюше ---\n";
    int w = read_int("Ширина холста: ", 1, 4096);
    int h = read_int("Высота холста: ", 1, 4096);
    int nx = read_int("Количество клеток по X: ", 1, 200);
    int ny = read_int("Количество клеток по Y: ", 1, 200);
    Color c0 = read_color("Базовый цвет клетки C0");
    Color c1 = read_color("Базовый цвет клетки C1");
    Color pat = read_color("Цвет узора (дуги / диагонали)");
    int mode = read_int("Тип узора (1 - Дуги Трюше [Wu], 2 - Диагональные отрезки [Wu]): ", 1, 2);

    Canvas canvas(w, h, c0);
    TruchetChessboard::generate(canvas, nx, ny, c0, c1, pat, mode == 1);

    std::cout << "[Успех]: Шахматная доска с узорами сгенерирована.\n";
    save_with_format_dialog(canvas, "truchet_chess");
}

int main() {
#if defined(_WIN32)
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    try {
        while (true) {
            print_menu();
            int act = read_int("Выберите пункт меню: ", 0, 4);
            if (act == 0) {
                std::cout << "Выход из системы... Завершение работы.\n";
                break;
            }
            try {
                switch (act) {
                    case 1: task1_shapes(); break;
                    case 2: task2_line(); break;
                    case 3: task3_floodfill_polygon(); break;
                    case 4: task4_variant2(); break;
                    default: break;
                }
            } catch (const std::exception& e) {
                std::cout << "[Ошибка выполнения]: " << e.what() << "\n";
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "[Критическая ошибка]: " << e.what() << "\n";
        return 1;
    }
    return 0;
}