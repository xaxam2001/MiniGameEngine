#pragma once

#include <vector>
#include <glm/vec3.hpp>

#include "MiniGameEngine/Math/GeometryTypes.h"

namespace mge
{
    struct Delaunay3DResult
    {
        std::vector<Tetrahedron> tetrahedra; // Indices into the input points array
    };

    class Delaunay3D
    {
    public:
        static Delaunay3DResult Compute(const std::vector<glm::vec3>& points);
    };
}