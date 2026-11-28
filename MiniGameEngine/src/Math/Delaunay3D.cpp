#include "MiniGameEngine/Math/Delaunay3D.h"

#include <cmath>

namespace mge
{
    Delaunay3DResult Delaunay3D::Compute(const std::vector<glm::vec3>& points)
    {
        Delaunay3DResult result;
        if (points.size() < 4) return result;

        // ---------------------------------------------------------------------
        // PLACEHOLDER: First non-coplanar tetrahedron so you can verify rendering
        // Replace everything below with your Bowyer-Watson 3D implementation.
        // ---------------------------------------------------------------------
        int i0 = 0, i1 = -1, i2 = -1, i3 = -1;
        for (int i = 1; i < static_cast<int>(points.size()); ++i)
        {
            if (glm::length(points[i] - points[i0]) > 1e-5f) { i1 = i; break; }
        }
        if (i1 == -1) return result;

        for (int i = 1; i < static_cast<int>(points.size()); ++i)
        {
            if (i == i1) continue;
            if (glm::length(glm::cross(points[i1] - points[i0], points[i] - points[i0])) > 1e-5f)
            {
                i2 = i;
                break;
            }
        }
        if (i2 == -1) return result;

        for (int i = 1; i < static_cast<int>(points.size()); ++i)
        {
            if (i == i1 || i == i2) continue;
            if (std::abs(GeometryPredicates::Orient3D(points[i0], points[i1], points[i2], points[i])) > 1e-6)
            {
                i3 = i;
                break;
            }
        }
        if (i3 == -1) return result;

        Tetrahedron dummy{ i0, i1, i2, i3, true, {} };
        dummy.circumsphere = GeometryPredicates::ComputeCircumsphere(
            points[i0], points[i1], points[i2], points[i3]);
        result.tetrahedra.push_back(dummy);

        // ---------------------------------------------------------------------
        // TODO: Bowyer-Watson 3D Delaunay Triangulation
        // 1. Copy points into a working vector and append 4 super-tetrahedron vertices
        //    large enough to strictly enclose the entire point cloud bounding box.
        // 2. Initialize active tetrahedra list with that single super-tetrahedron
        //    (precomputing its circumsphere with GeometryPredicates::ComputeCircumsphere).
        // 3. For each original point index p in [0 .. points.size() - 1]:
        //      a. Find all "bad" tetrahedra whose circumsphere contains points[p]
        //         using GeometryPredicates::IsPointInCircumsphere(tet.circumsphere, points[p]).
        //      b. Count occurrences of each FaceKey across all bad tetrahedra's 4 faces.
        //         Faces appearing exactly ONCE form the polygonal cavity boundary.
        //      c. Remove all bad tetrahedra from the active list.
        //      d. For each boundary face (a, b, c), create a new Tetrahedron{ a, b, c, p }
        //         and compute its circumsphere (skip degenerate/coplanar ones).
        // 4. Filter out any tetrahedron that references any of the 4 super-tetrahedron indices.
        // 5. Store the surviving tetrahedra in result.tetrahedra.
        // ---------------------------------------------------------------------

        return result;
    }
}