#pragma once

#include <vector>
#include <glm/vec3.hpp>

#include "MiniGameEngine/Math/GeometryTypes.h"

namespace mge
{
    struct ConvexHull3DResult
    {
        std::vector<TriangleFace> faces;       // Outward-facing CCW triangles (indices into points)
        std::vector<int> hullVertexIndices;    // Optional: indices of vertices on the hull
    };

    class ConvexHull3D
    {
    public:
        static ConvexHull3DResult Compute(const std::vector<glm::vec3>& points);
    };
}