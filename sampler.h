// Sahibi: Kerem Köken: Izgaralı supersampling ve eşit bütçe dağıtımı
#pragma once

#include "raytracer.h"

#include <string>
#include <vector>

constexpr int kMaxSpp = 64;

Vec3 pixel_dir(const Scene& sc, int w, int h, double x, double y);
std::vector<int> weights_to_budget(const std::vector<float>& w, int avg_spp);
void write_floats(const std::string& path, const std::vector<float>& data);
void render(const Scene& sc, int w, int h, const std::vector<int>& spp, const std::string& out_path);
