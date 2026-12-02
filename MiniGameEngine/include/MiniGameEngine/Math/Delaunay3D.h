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
        
        static Tetrahedron OrientPositively(const std::vector<glm::vec3>& points, const Tetrahedron& tet);

        static std::vector<TriangleFace> FindVisibleBoundaryFaces(
            const std::vector<glm::vec3>& points,
            const std::vector<Tetrahedron>& tetrahedra,
            const glm::vec3& p);

        static bool Needs3To2Flip(
            const std::vector<glm::vec3>& points,
            int d, int e,
            int a, int b, int c);
    
        static int FindContainingTetrahedron(
            const std::vector<glm::vec3>& points,
            const std::vector<Tetrahedron>& tetrahedra,
            const glm::vec3& p);

        static bool Try2To3Flip(
            const std::vector<glm::vec3>& points,
            std::vector<Tetrahedron>& tetrahedra,
            int f0, int f1, int f2,
            std::vector<FaceKey>& outNewFaces,
            std::vector<EdgeKey>& outNewEdges);

        static bool Try3To2Flip(
            const std::vector<glm::vec3>& points,
            std::vector<Tetrahedron>& tetrahedra,
            int d, int e,
            std::vector<FaceKey>& outNewFaces);
        
    public:
        static Delaunay3DResult Compute(const std::vector<glm::vec3>& points);
    };
}