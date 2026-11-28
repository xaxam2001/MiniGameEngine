#include "MiniGameEngine/Math/ConvexHull3D.h"

#include <cmath>
#include <unordered_set>

namespace mge
{
    ConvexHull3DResult ConvexHull3D::Compute(const std::vector<glm::vec3>& points)
    {
        ConvexHull3DResult result;
        if (points.size() < 4) return result;

        // ---------------------------------------------------------------------
        // STEP 1: Find 4 non-coplanar points to form the initial tetrahedron
        // ---------------------------------------------------------------------
        int i0 = 0, i1 = -1, i2 = -1, i3 = -1;

        for (int i = 1; i < static_cast<int>(points.size()); ++i)
        {
            if (glm::length(points[i] - points[i0]) > 1e-5f)
            {
                i1 = i;
                break;
            }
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

        // Helper to emit a face oriented outward relative to an interior reference point
        const glm::vec3 centroid = (points[i0] + points[i1] + points[i2] + points[i3]) * 0.25f;
        auto makeOutwardFace = [&](int a, int b, int c) -> TriangleFace
        {
            if (GeometryPredicates::Orient3D(points[a], points[b], points[c], centroid) > 0.0)
                return TriangleFace{ a, c, b, true };
            return TriangleFace{ a, b, c, true };
        };

        result.faces.push_back(makeOutwardFace(i0, i1, i2));
        result.faces.push_back(makeOutwardFace(i0, i1, i3));
        result.faces.push_back(makeOutwardFace(i0, i2, i3));
        result.faces.push_back(makeOutwardFace(i1, i2, i3));

        // ---------------------------------------------------------------------
        // TODO (STEP 2): Incremental 3D Convex Hull
        // For each remaining point p_idx not in { i0, i1, i2, i3 }:
        //   1. Find all visible faces where Orient3D(f.a, f.b, f.c, points[p_idx]) > eps
        //   2. If none are visible, p_idx is inside the current hull -> skip
        //   3. Collect directed boundary (horizon) edges of the visible face set
        //      (an edge (u -> v) is on the horizon iff its twin (v -> u) is NOT in visible faces)
        //   4. Remove all visible faces from result.faces
        //   5. For each horizon edge (u -> v), add a new face (u, v, p_idx)
        // ---------------------------------------------------------------------

        // Populate hullVertexIndices from final faces
        std::unordered_set<int> usedVerts;
        for (const auto& f : result.faces)
        {
            if (!f.bValid) continue;
            usedVerts.insert(f.a);
            usedVerts.insert(f.b);
            usedVerts.insert(f.c);
        }
        result.hullVertexIndices.assign(usedVerts.begin(), usedVerts.end());

        return result;
    }
}