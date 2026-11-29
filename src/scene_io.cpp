#include "scene_io.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

namespace rt {

namespace {

[[noreturn]] void throw_parse_error(int line_num, const std::string& msg) {
    throw std::runtime_error("Sahne okuma hatasi (Satir " + std::to_string(line_num) + "): " + msg);
}

void ensure_no_trailing_tokens(std::istringstream& iss, int line_num, const std::string& keyword) {
    std::string extra;
    if (iss >> extra) {
        throw_parse_error(line_num, "'" + keyword + "' komutu icin fazladan parametre: '" + extra + "'");
    }
}

} // namespace

SceneData load_scene_from_file(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Sahne dosyasi acilamadi: " + filepath);
    }

    SceneData scene;
    bool has_format = false;
    int line_num = 0;
    std::string raw_line;

    while (std::getline(file, raw_line)) {
        ++line_num;

        const std::size_t comment_pos = raw_line.find('#');
        if (comment_pos != std::string::npos) {
            raw_line = raw_line.substr(0, comment_pos);
        }

        std::istringstream iss(raw_line);
        std::string keyword;
        if (!(iss >> keyword)) {
            continue;
        }

        if (keyword == "format") {
            int ver = 0;
            if (!(iss >> ver)) {
                throw_parse_error(line_num, "'format' icin gecerli bir tam sayi surum numarasi bekleniyordu.");
            }
            ensure_no_trailing_tokens(iss, line_num, keyword);
            if (ver != 1) {
                throw_parse_error(line_num, "Desteklenmeyen format surumu: " + std::to_string(ver) + " (beklenen: 1)");
            }
            scene.format_version = ver;
            has_format = true;

        } else if (keyword == "camera") {
            CameraSpec cam;
            if (!(iss >> cam.position.x >> cam.position.y >> cam.position.z >> cam.yaw_deg >> cam.pitch_deg)) {
                throw_parse_error(line_num, "'camera' icin 5 sayi bekleniyordu (px py pz yaw_deg pitch_deg).");
            }
            ensure_no_trailing_tokens(iss, line_num, keyword);
            scene.camera = cam;

        } else if (keyword == "viewport") {
            ViewportSpec vp;
            if (!(iss >> vp.width >> vp.height >> vp.distance)) {
                throw_parse_error(line_num, "'viewport' icin 3 sayi bekleniyordu (vw vh d).");
            }
            ensure_no_trailing_tokens(iss, line_num, keyword);
            if (vp.width <= 0.0 || vp.height <= 0.0 || vp.distance <= 0.0) {
                throw_parse_error(line_num, "'viewport' boyutlari ve uzakligi pozitif olmalidir.");
            }
            scene.viewport = vp;

        } else if (keyword == "ambient") {
            double intensity = 0.0;
            if (!(iss >> intensity)) {
                throw_parse_error(line_num, "'ambient' icin 1 sayi bekleniyordu (intensity).");
            }
            ensure_no_trailing_tokens(iss, line_num, keyword);
            if (intensity < 0.0) {
                throw_parse_error(line_num, "'ambient' yogunlugu negatif olamaz.");
            }
            scene.ambient_intensity = intensity;

        } else if (keyword == "point") {
            PointLightSpec pl;
            if (!(iss >> pl.intensity >> pl.position.x >> pl.position.y >> pl.position.z)) {
                throw_parse_error(line_num, "'point' icin 4 sayi bekleniyordu (intensity x y z).");
            }
            ensure_no_trailing_tokens(iss, line_num, keyword);
            if (pl.intensity < 0.0) {
                throw_parse_error(line_num, "'point' isik yogunlugu negatif olamaz.");
            }
            scene.point_lights.push_back(pl);

        } else if (keyword == "directional") {
            DirectionalLightSpec dl;
            if (!(iss >> dl.intensity >> dl.direction.x >> dl.direction.y >> dl.direction.z)) {
                throw_parse_error(line_num, "'directional' icin 4 sayi bekleniyordu (intensity dx dy dz).");
            }
            ensure_no_trailing_tokens(iss, line_num, keyword);
            if (dl.intensity < 0.0) {
                throw_parse_error(line_num, "'directional' isik yogunlugu negatif olamaz.");
            }
            if (dl.direction.x == 0.0 && dl.direction.y == 0.0 && dl.direction.z == 0.0) {
                throw_parse_error(line_num, "'directional' yon vektoru sifir vektoru (0 0 0) olamaz.");
            }
            scene.directional_lights.push_back(dl);

        } else if (keyword == "sphere") {
            SphereSpec sp;
            if (!(iss >> sp.center.x >> sp.center.y >> sp.center.z
                      >> sp.radius
                      >> sp.color.x >> sp.color.y >> sp.color.z
                      >> sp.specular >> sp.reflective)) {
                throw_parse_error(line_num, "'sphere' icin 9 sayi bekleniyordu (cx cy cz radius r g b specular reflective).");
            }
            ensure_no_trailing_tokens(iss, line_num, keyword);
            if (sp.radius <= 0.0) {
                throw_parse_error(line_num, "'sphere' yaricapi pozitif olmalidir.");
            }
            if (sp.color.x < 0.0 || sp.color.y < 0.0 || sp.color.z < 0.0) {
                throw_parse_error(line_num, "'sphere' renk degerleri negatif olamaz.");
            }
            if (sp.reflective < 0.0 || sp.reflective > 1.0) {
                throw_parse_error(line_num, "'sphere' reflective degeri 0 ile 1 arasinda olmalidir.");
            }
            sp.object_id = static_cast<int>(scene.spheres.size());
            scene.spheres.push_back(sp);

        } else {
            throw_parse_error(line_num, "Bilinmeyen anahtar kelime: '" + keyword + "'");
        }
    }

    if (!has_format) {
        throw std::runtime_error("Sahne okuma hatasi (" + filepath + "): Dosyada zorunlu 'format 1' satiri eksik.");
    }

    return scene;
}

void save_scene_to_file(const std::string& filepath, const SceneData& scene) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        throw std::runtime_error("Sahne dosyasi yazilamadi: " + filepath);
    }

    out << std::fixed << std::setprecision(6);
    out << "format " << scene.format_version << "\n";
    out << "camera " << scene.camera.position.x << " " << scene.camera.position.y << " " << scene.camera.position.z
        << " " << scene.camera.yaw_deg << " " << scene.camera.pitch_deg << "\n";
    out << "viewport " << scene.viewport.width << " " << scene.viewport.height << " " << scene.viewport.distance << "\n";
    out << "ambient " << scene.ambient_intensity << "\n";

    for (const auto& pl : scene.point_lights) {
        out << "point " << pl.intensity << " " << pl.position.x << " " << pl.position.y << " " << pl.position.z << "\n";
    }
    for (const auto& dl : scene.directional_lights) {
        out << "directional " << dl.intensity << " " << dl.direction.x << " " << dl.direction.y << " " << dl.direction.z << "\n";
    }
    for (const auto& sp : scene.spheres) {
        out << "sphere " << sp.center.x << " " << sp.center.y << " " << sp.center.z << " "
            << sp.radius << " "
            << sp.color.x << " " << sp.color.y << " " << sp.color.z << " "
            << sp.specular << " " << sp.reflective << "\n";
    }
}

void write_gbuffer_csv(const std::string& filepath, const std::vector<GBufferPixel>& pixels) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        throw std::runtime_error("gbuffer.csv dosyasi acilamadi: " + filepath);
    }

    out << "x,y,r,g,b,depth,nx,ny,nz,object_id\n";
    out << std::fixed << std::setprecision(6);

    for (const auto& p : pixels) {
        out << p.x << "," << p.y << ","
            << p.r << "," << p.g << "," << p.b << ","
            << p.depth << ","
            << p.nx << "," << p.ny << "," << p.nz << ","
            << p.object_id << "\n";
    }
}

}
