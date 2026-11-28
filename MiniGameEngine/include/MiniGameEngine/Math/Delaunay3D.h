#pragma once

#include <vector>
#include <glm/vec3.hpp>

#include "MiniGameEngine/Math/ConvexHull3D.h"

namespace mge
{
    // Enveloppe convexe triangulee + flips : triangulation de Delaunay de la surface.
    struct Delaunay3DResult
    {
        std::vector<TriangleFace> faces;     // Indices dans le tableau de points
        std::vector<int> hullVertexIndices;
        SurfaceStats stats;
    };

    class Delaunay3D
    {
    public:
        static Delaunay3DResult Compute(const std::vector<glm::vec3>& points);
    };
}
