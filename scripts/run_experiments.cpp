#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::string quote_arg(const std::string& arg) {
    return "\"" + arg + "\"";
}

void run_command(const std::vector<std::string>& args) {
    std::string cmd;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (i > 0) cmd += " ";
        cmd += quote_arg(args[i]);
    }
    const int ret = std::system(cmd.c_str());
    if (ret != 0) {
        throw std::runtime_error("Komut basarisiz oldu (kod " + std::to_string(ret) + "): " + cmd);
    }
}

} // namespace

int main(int argc, char* argv[]) {
    std::string build_dir = "build";
    std::string scenes_dir = "data/scenes";
    std::string out_dir = "data/out";
    int count = 6;
    int seed = 42;
    int width = 256;
    int height = 256;
    bool skip_render = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--build-dir" && i + 1 < argc) {
            build_dir = argv[++i];
        } else if (arg == "--scenes-dir" && i + 1 < argc) {
            scenes_dir = argv[++i];
        } else if (arg == "--out-dir" && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (arg == "--count" && i + 1 < argc) {
            count = std::stoi(argv[++i]);
        } else if (arg == "--seed" && i + 1 < argc) {
            seed = std::stoi(argv[++i]);
        } else if (arg == "--width" && i + 1 < argc) {
            width = std::stoi(argv[++i]);
        } else if (arg == "--height" && i + 1 < argc) {
            height = std::stoi(argv[++i]);
        } else if (arg == "--skip-render") {
            skip_render = true;
        } else if (arg == "--help") {
            std::cout << "Kullanim: run_experiments [--build-dir build] [--scenes-dir data/scenes] "
                      << "[--out-dir data/out] [--count 6] [--seed 42] [--width 256] [--height 256] [--skip-render]\n";
            return 0;
        }
    }

    try {
#ifdef _WIN32
        const fs::path gen_bin = fs::path(build_dir) / "gen_scenes.exe";
        const fs::path rt_bin = fs::path(build_dir) / "raytracer.exe";
#else
        const fs::path gen_bin = fs::path(build_dir) / "gen_scenes";
        const fs::path rt_bin = fs::path(build_dir) / "raytracer";
#endif

        if (!fs::exists(gen_bin)) {
            throw std::runtime_error("gen_scenes bulunamadi: " + gen_bin.string() + ". Once CMake ile derleyin.");
        }

        run_command({
            gen_bin.string(),
            "--out-dir", scenes_dir,
            "--count", std::to_string(count),
            "--seed", std::to_string(seed)
        });

        if (skip_render) {
            return 0;
        }

        if (!fs::exists(rt_bin)) {
            throw std::runtime_error("raytracer bulunamadi: " + rt_bin.string());
        }

        std::vector<fs::path> scene_files;
        for (const auto& entry : fs::directory_iterator(scenes_dir)) {
            if (!entry.is_regular_file()) continue;
            const std::string fname = entry.path().filename().string();
            if (fname.rfind("scene_", 0) == 0 && entry.path().extension() == ".txt") {
                scene_files.push_back(entry.path());
            }
        }
        std::sort(scene_files.begin(), scene_files.end());

        for (const auto& scene_path : scene_files) {
            const fs::path scene_out = fs::path(out_dir) / scene_path.stem();
            fs::create_directories(scene_out);

            std::cout << "[RUN] " << scene_path.string() << " -> " << scene_out.string() << "\n";
            run_command({
                rt_bin.string(),
                "--scene", scene_path.string(),
                "--out", scene_out.string(),
                "--width", std::to_string(width),
                "--height", std::to_string(height)
            });
        }
    } catch (const std::exception& ex) {
        std::cerr << "Hata: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
//CMakeList.txt eklentisi
//add_executable(run_experiments scripts/run_experiments.cpp)
