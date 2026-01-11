#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <cmath>
#include <algorithm>
#include <iomanip>

using namespace std;

struct Color {
    int r, g, b;
};

class Point {
public:
    double x, y;
    Point(double x = 0, double y = 0) : x(x), y(y) {}
};

class Canvas {
public:
    int width, height;
    vector<Color> pixels;

    Canvas(int w, int h, Color bg_color = { 255, 255, 255 }) : width(w), height(h) {
        pixels.assign(width * height, bg_color);
    }

    void set_pixel(int x, int y, Color color) {
        if (x >= 0 && x < width && y >= 0 && y < height) {
            pixels[y * width + x] = color;
        }
    }

    void save_ppm(const string& filename) {
        ofstream f(filename);
        if (!f.is_open()) return;

        f << "P3\n" << width << " " << height << "\n255\n";
        for (int i = 0; i < pixels.size(); ++i) {
            f << pixels[i].r << " " << pixels[i].g << " " << pixels[i].b << " ";
            if ((i + 1) % width == 0) f << "\n";
        }
        f.close();
        cout << "File " << filename << " saved." << endl;
    }
};

double cross_product_z(Point a, Point b, Point c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

Point* intersect(Point p1, Point p2, Point cp1, Point cp2) {
    double det = (p1.x - p2.x) * (cp1.y - cp2.y) - (p1.y - p2.y) * (cp1.x - cp2.x);
    if (abs(det) < 1e-9) return nullptr;

    double t = ((p1.x - cp1.x) * (cp1.y - cp2.y) - (p1.y - cp1.y) * (cp1.x - cp2.x)) / det;
    return new Point(p1.x + t * (p2.x - p1.x), p1.y + t * (p2.y - p1.y));
}

bool is_inside(Point p, Point cp1, Point cp2) {
    return cross_product_z(cp1, cp2, p) >= 0;
}

vector<Point> sutherland_hodgman_clip(const vector<Point>& subject_polygon, const vector<Point>& clipper_polygon) {
    vector<Point> output_list = subject_polygon;

    for (int i = 0; i < clipper_polygon.size(); ++i) {
        vector<Point> input_list = output_list;
        output_list.clear();

        if (input_list.empty()) break;

        Point cp1 = clipper_polygon[(i > 0) ? i - 1 : clipper_polygon.size() - 1];
        Point cp2 = clipper_polygon[i];

        for (int j = 0; j < input_list.size(); ++j) {
            Point curr_point = input_list[j];
            Point prev_point = input_list[(j > 0) ? j - 1 : input_list.size() - 1];

            bool curr_in = is_inside(curr_point, cp1, cp2);
            bool prev_in = is_inside(prev_point, cp1, cp2);

            if (curr_in) {
                if (!prev_in) {
                    Point* inters = intersect(prev_point, curr_point, cp1, cp2);
                    if (inters) {
                        output_list.push_back(*inters);
                        delete inters;
                    }
                }
                output_list.push_back(curr_point);
            }
            else if (prev_in) {
                Point* inters = intersect(prev_point, curr_point, cp1, cp2);
                if (inters) {
                    output_list.push_back(*inters);
                    delete inters;
                }
            }
        }
    }
    return output_list;
}

void bresenham_line(Canvas& canvas, Point p1, Point p2, Color color) {
    int x1 = (int)p1.x, y1 = (int)p1.y;
    int x2 = (int)p2.x, y2 = (int)p2.y;

    int dx = abs(x2 - x1), dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        canvas.set_pixel(x1, y1, color);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx) { err += dx; y1 += sy; }
    }
}

void scanline_fill(Canvas& canvas, const vector<Point>& polygon, Color color) {
    if (polygon.empty()) return;

    double minY = polygon[0].y, maxY = polygon[0].y;
    for (const auto& p : polygon) {
        if (p.y < minY) minY = p.y;
        if (p.y > maxY) maxY = p.y;
    }

    int start_y = max(0, (int)minY);
    int end_y = min(canvas.height - 1, (int)maxY);

    for (int y = start_y; y <= end_y; ++y) {
        vector<double> intersections;
        int n = polygon.size();
        for (int i = 0; i < n; ++i) {
            Point p1 = polygon[i];
            Point p2 = polygon[(i + 1) % n];

            if ((int)p1.y == (int)p2.y) continue;
            if ((p1.y < y && p2.y >= y) || (p2.y < y && p1.y >= y)) {
                double x = p1.x + (double(y) - p1.y) * (p2.x - p1.x) / (p2.y - p1.y);
                intersections.push_back(x);
            }
        }
        sort(intersections.begin(), intersections.end());
        for (size_t i = 0; i + 1 < intersections.size(); i += 2) {
            int x_start = max(0, (int)ceil(intersections[i]));
            int x_end = min(canvas.width - 1, (int)floor(intersections[i + 1]));
            for (int x = x_start; x <= x_end; ++x) {
                canvas.set_pixel(x, y, color);
            }
        }
    }
}

int main() {
    int W = 800, H = 600;
    Canvas canvas(W, H, { 255, 255, 255 });

    vector<Point> poly_points = {
        Point(50, 100),
        Point(200, 500),
        Point(400, 200),
        Point(600, 500),
        Point(750, 100)
    };

    vector<Point> clipper_points = {
        Point(400, 50),
        Point(700, 300),
        Point(550, 550),
        Point(250, 550),
        Point(100, 300)
    };

    vector<Point> clipped_poly = sutherland_hodgman_clip(poly_points, clipper_points);

    scanline_fill(canvas, clipped_poly, { 0, 191, 255 });

    for (int i = 0; i < clipper_points.size(); ++i)
        bresenham_line(canvas, clipper_points[i], clipper_points[(i + 1) % clipper_points.size()], { 128, 128, 128 });

    for (int i = 0; i < poly_points.size(); ++i)
        bresenham_line(canvas, poly_points[i], poly_points[(i + 1) % poly_points.size()], { 255, 100, 100 });

    for (int i = 0; i < clipped_poly.size(); ++i)
        bresenham_line(canvas, clipped_poly[i], clipped_poly[(i + 1) % clipped_poly.size()], { 0, 0, 139 });

    canvas.save_ppm("result.ppm");

    return 0;
}