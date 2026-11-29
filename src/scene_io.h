#pragma once

#include <string>
#include <vector>

namespace rt {

struct Vec3f {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct CameraSpec {
    Vec3f position{0.0, 0.0, 0.0};
    double yaw_deg = 0.0;
    double pitch_deg = 0.0;
};

struct ViewportSpec {
    double width = 1.0;
    double height = 1.0;
    double distance = 1.0;
};

struct PointLightSpec {
    double intensity = 0.0;
    Vec3f position{0.0, 0.0, 0.0};
};

struct DirectionalLightSpec {
    double intensity = 0.0;
    Vec3f direction{0.0, 0.0, 0.0};
};

struct SphereSpec {
    int object_id = 0;
    Vec3f center{0.0, 0.0, 0.0};
    double radius = 1.0;
    Vec3f color{1.0, 1.0, 1.0};
    double specular = -1.0;
    double reflective = 0.0;
};

struct SceneData {
    int format_version = 1;
    CameraSpec camera;
    ViewportSpec viewport;
    double ambient_intensity = 0.0;
    std::vector<PointLightSpec> point_lights;
    std::vector<DirectionalLightSpec> directional_lights;
    std::vector<SphereSpec> spheres;
};

struct GBufferPixel {
    int x = 0;
    int y = 0;
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    double depth = -1.0;
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    int object_id = -1;
};

SceneData load_scene_from_file(const std::string& filepath);
void save_scene_to_file(const std::string& filepath, const SceneData& scene);
void write_gbuffer_csv(const std::string& filepath, const std::vector<GBufferPixel>& pixels);

}
