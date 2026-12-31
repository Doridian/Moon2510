// Orthographic reference sheets for unit_views.py. Meshes arrive posed and assembled.
// Angles and lights are fixed so that differences between revisions stay visible.
#include "../port/platform/png.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

namespace {
constexpr int aa = 2, width = 720 * aa, height = 390 * aa, stride = width * 2;
struct Vertex { float x, y, z, nx, ny, nz, u, v; };
struct Face { uint16_t a, b, c, flags; };
struct Node {
    platform::Pixels texture;
    std::vector<Vertex> vertices;
    std::vector<Face> faces;
};
using Model = std::vector<Node>;

bool read_model(Model &model)
{
    uint32_t count;
    if (fread(&count, sizeof count, 1, stdin) != 1 || count > 4096)
        return false;
    model.resize(count);
    for (auto &n : model) {
        uint32_t sizes[3];
        if (fread(sizes, 4, 3, stdin) != 3 || sizes[0] > 64u << 20 || sizes[1] > 65536 || sizes[2] > 1u << 20)
            return false;
        std::vector<uint8_t> data(sizes[0]);
        std::string why;
        if (fread(data.data(), 1, data.size(), stdin) != data.size()
            || !platform::read_png(data.data(), data.size(), &n.texture, &why))
            return false;
        n.vertices.resize(sizes[1]);
        n.faces.resize(sizes[2]);
        if (fread(n.vertices.data(), sizeof(Vertex), sizes[1], stdin) != sizes[1]
            || fread(n.faces.data(), sizeof(Face), sizes[2], stdin) != sizes[2])
            return false;
        for (auto f : n.faces)
            if (std::max({f.a, f.b, f.c}) >= sizes[1])
                return false;
    }
    return true;
}

uint32_t sample(const platform::Pixels &tex, float u, float v, float shade)
{
    const int w = tex.width, h = tex.height;
    u = (u - std::floor(u)) * w - .5f;
    v = (v - std::floor(v)) * h - .5f;
    int x = std::floor(u), y = std::floor(v);
    u -= x;
    v -= y;
    uint32_t result = 0xff000000;
    for (int i = 0; i < 32; i += 8) {
        auto at = [&](int a, int b) { return (tex.pixels[((b+h)%h)*w + (a+w)%w] >> i) & 255; };
        float value = (1-v)*((1-u)*at(x,y) + u*at(x+1,y)) + v*((1-u)*at(x,y+1) + u*at(x+1,y+1));
        if (i < 24)
            result |= uint32_t(std::min(255.f, value * shade)) << i;
        else if (value < 128)
            return 0;
    }
    return result;
}

std::vector<uint32_t> pixels(stride * height * 3);
std::vector<float> depth(pixels.size(), -std::numeric_limits<float>::infinity());

void triangle(int start, Vertex a, Vertex b, Vertex c, const platform::Pixels &tex)
{
    float area = (b.y-c.y)*(a.x-c.x) + (c.x-b.x)*(a.y-c.y);
    if (area < .0001f)
        return;
    for (int y = std::min({a.y,b.y,c.y}); y <= std::max({a.y,b.y,c.y}); ++y) {
        for (int x = std::min({a.x,b.x,c.x}); x <= std::max({a.x,b.x,c.x}); ++x) {
            float t = ((b.y-c.y)*(x-c.x)+(c.x-b.x)*(y-c.y))/area;
            float h = ((c.y-a.y)*(x-c.x)+(a.x-c.x)*(y-c.y))/area;
            float k = 1-t-h;
            if (t < 0 || h < 0 || k < 0)
                continue;
            auto mix = [&](float Vertex::*field) { return t*(a.*field) + h*(b.*field) + k*(c.*field); };
            int at = start + y*stride + x;
            float z = mix(&Vertex::z);
            if (z < depth[at])
                continue;
            float light = .33f*mix(&Vertex::nx) - .5f*mix(&Vertex::ny) + .8f*mix(&Vertex::nz);
            if (auto colour = sample(tex, mix(&Vertex::u), mix(&Vertex::v), .6f + .53f*std::max(0.f,light))) {
                pixels[at] = colour;
                depth[at] = z;
            }
        }
    }
}

// Use a common bounding box for both versions at each angle.
void view(const Model *models, int count, int cell, float turn, float tilt, bool silhouette = false)
{
    constexpr float rad = .01745329252f;
    float s = std::sin(turn*rad), c = std::cos(turn*rad), st = std::sin(tilt*rad), ct = std::cos(tilt*rad);
    float left = 1e6f, right = -1e6f, top = 1e6f, bottom = -1e6f;
    std::vector<std::vector<Vertex>> projected;
    for (int i = 0; i < count; ++i) {
        for (auto &n : models[i]) {
            auto &vertices = projected.emplace_back(n.vertices);
            for (auto &p : vertices) {
                float x = p.x*c+p.y*s, d = p.x*s-p.y*c, y = d*st-p.z*ct;
                p.z = d*ct+p.z*st;
                p.x = x;
                p.y = y;
                left = std::min(left,x);
                right = std::max(right,x);
                top = std::min(top,y);
                bottom = std::max(bottom,y);
            }
        }
    }
    float scale = aa * std::min(634/std::max(.001f,right-left), 345/std::max(.001f,bottom-top));
    size_t index = 0;
    std::vector<uint8_t> mask(silhouette ? width*height : 0);
    for (int i = 0; i < count; ++i) {
        const int slot = silhouette ? cell : cell+i;
        int start = (slot%2)*width + (slot/2)*height*stride;
        for (auto &n : models[i]) {
            auto &v = projected[index++];
            for (auto &p : v) {
                p.x = std::clamp((p.x-(left+right)*.5f)*scale + width/2, 0.f, float(width-1));
                p.y = std::clamp((p.y-(top+bottom)*.5f)*scale + height/2, 0.f, float(height-1));
            }
            for (auto f : n.faces)
                triangle(start, v[f.a], v[f.b], v[f.c], n.texture);
        }
        if (silhouette) {
            // Both models project into this cell at the same scale and origin.
            // The second render overwrites colour, so keep the first coverage separately.
            constexpr uint32_t original = 0xff5c9eff, added = 0xffeacb39, overlap = 0xff9c968e;
            int common = 0, missing = 0, extra = 0;
            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    int at = start + y*stride + x;
                    auto &before = mask[y*width+x];
                    bool hit = std::isfinite(depth[at]);
                    if (i == 0) {
                        before = hit;
                        depth[at] = -std::numeric_limits<float>::infinity();
                    } else {
                        pixels[at] = before ? (hit ? overlap : original) : (hit ? added : 0xff211a15);
                        common += before && hit;
                        missing += before && !hit;
                        extra += !before && hit;
                    }
                }
            }
            if (i == 1)
                std::fprintf(stderr, "%d %d %d\n", common, missing, extra);
        }
    }
}
}

int main(int argc, char **argv)
{
    Model models[2];
    if (!read_model(models[0]) || (argc > 1 && !read_model(models[1])))
        return 1;
    for (int y = 0; y < 3*height; y++)
        std::fill_n(pixels.begin()+y*stride, stride, 0xff211a15 + 0x10101*((y%height)*16/height));
    if (argc > 1 && std::strcmp(argv[1], "silhouette") == 0) {
        view(models,2,0,0,0,true);
        view(models,2,1,0,90,true);
        view(models,2,2,90,0,true);
        view(models,2,3,-90,0,true);
        view(models,2,4,41,28,true);
        view(models,2,5,218,39,true);
    } else if (argc > 1) {
        view(models,2,0,41,28);
        view(models,2,2,0,2);
        view(models,2,4,218,39);
    } else {
        view(models,1,0,0,0);
        view(models,1,1,0,90);
        view(models,1,2,90,0);
        view(models,1,3,-90,0);
        view(models,1,4,41,28);
        view(models,1,5,218,39);
    }
    for (int y = 0; y < 3*height; y += aa) {
        for (int x = 0; x < stride; x += aa) {
            for (int shift = 0; shift < 32; shift += 8) {
                int sum = 0;
                for (int dy = 0; dy < aa; ++dy)
                    for (int dx = 0; dx < aa; ++dx)
                        sum += (pixels[(y+dy)*stride+x+dx] >> shift) & 255;
                putchar(sum/(aa*aa));
            }
        }
    }
    return ferror(stdout) ? 1 : 0;
}
