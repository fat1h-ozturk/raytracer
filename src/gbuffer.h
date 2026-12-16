// gbuffer.h — ML için ilk geçiş dosyasını yazar. Biçim: FORMAT.md, bölüm 2.
#pragma once

#include <string>
#include <vector>

#include "raytracer.h"

// Piksel başına bir satır: x,y,r,g,b,depth,nx,ny,nz,object_id (önce y, sonra x).
void write_gbuffer_csv(const std::string& path, const std::vector<FirstHit>& gbuffer, int width, int height);
