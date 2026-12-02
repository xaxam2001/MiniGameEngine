#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <glm/glm.hpp>

namespace mge
{
    struct TriangleFace
    {
        int a = -1;
        int b = -1;
        int c = -1;
        bool bValid = true;
    };

    struct Circumsphere
    {
        glm::vec3 center{ 0.0f };
        float radiusSq = 0.0f;
        bool bValid = false;
    };

    struct Tetrahedron
    {
        int a = -1;
        int b = -1;
        int c = -1;
        int d = -1;
        bool bValid = true;
        Circumsphere circumsphere{};

        std::array<TriangleFace, 4> GetFaces() const
        {
            return {
                TriangleFace{ a, b, c, true },
                TriangleFace{ a, b, d, true },
                TriangleFace{ a, c, d, true },
                TriangleFace{ b, c, d, true }
            };
        }

        bool ContainsVertex(int index) const
        {
            return a == index || b == index || c == index || d == index;
        }
    };

    // Undirected edge key (useful for deduplicating wireframes or finding horizon edges)
    struct EdgeKey
    {
        int u = -1;
        int v = -1;

        EdgeKey() = default;
        EdgeKey(int i0, int i1) : u(std::min(i0, i1)), v(std::max(i0, i1)) {}

        bool operator==(const EdgeKey& other) const { return u == other.u && v == other.v; }
    };

    // Unordered face key (useful for finding shared/boundary faces)
    struct FaceKey
    {
        int a = -1;
        int b = -1;
        int c = -1;

        FaceKey() = default;
        FaceKey(int i0, int i1, int i2)
        {
            int arr[3] = { i0, i1, i2 };
            std::sort(arr, arr + 3);
            a = arr[0]; b = arr[1]; c = arr[2];
        }

        bool operator==(const FaceKey& other) const
        {
            return a == other.a && b == other.b && c == other.c;
        }
    };

    namespace GeometryPredicates
    {
        //   > 0  => d is on the positive (front/visible) side of face (a, b, c)
        //   < 0  => d is on the negative (back/interior) side of face (a, b, c)
        //  == 0  => a, b, c, d are coplanar
        inline double Orient3D(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d)
        {
            const glm::dvec3 ad = glm::dvec3(d) - glm::dvec3(a);
            const glm::dvec3 ab = glm::dvec3(b) - glm::dvec3(a);
            const glm::dvec3 ac = glm::dvec3(c) - glm::dvec3(a);
            return glm::dot(glm::cross(ab, ac), ad);
        }

        // Solves the circumsphere passing through 4 non-coplanar vertices in double precision.
        inline Circumsphere ComputeCircumsphere(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d)
        {
            Circumsphere result{};

            const glm::dvec3 da(a);
            const glm::dvec3 u = glm::dvec3(b) - da;
            const glm::dvec3 v = glm::dvec3(c) - da;
            const glm::dvec3 w = glm::dvec3(d) - da;

            // Rows of M are u, v, w; glm::dmat3 constructs from columns, so transpose.
            const glm::dmat3 M = glm::transpose(glm::dmat3(u, v, w));
            const double det = glm::determinant(M);
            if (std::abs(det) < 1e-12)
            {
                result.bValid = false;
                return result;
            }

            const glm::dvec3 rhs(
                0.5 * glm::dot(u, u),
                0.5 * glm::dot(v, v),
                0.5 * glm::dot(w, w)
            );

            const glm::dvec3 offset = glm::inverse(M) * rhs;
            result.center = glm::vec3(da + offset);
            result.radiusSq = static_cast<float>(glm::dot(offset, offset));
            result.bValid = true;
            return result;
        }

        inline bool IsPointInCircumsphere(const Circumsphere& sphere, const glm::vec3& p, float epsilon = 1e-6f)
        {
            if (!sphere.bValid) return false;
            const glm::vec3 diff = p - sphere.center;
            return glm::dot(diff, diff) < (sphere.radiusSq - epsilon);
        }
        
            
        inline int GetOppositeVertex(const Tetrahedron& tet, int f0, int f1, int f2)
        {
            const int verts[4] = { tet.a, tet.b, tet.c, tet.d };
            for (int v : verts)
            {
                if (v != f0 && v != f1 && v != f2)
                    return v;
            }
            return -1;
        }
        
        inline bool SegmentIntersectsTriangleInterior(
        const glm::dvec3& p0,
        const glm::dvec3& p1,
        const glm::dvec3& a,
        const glm::dvec3& b,
        const glm::dvec3& c,
        double eps = 1e-7)
        {
            const glm::dvec3 dir = p1 - p0;
            const double segLenSq = glm::dot(dir, dir);
            if (segLenSq <= eps * eps)
                return false;

            const glm::dvec3 e1 = b - a;
            const glm::dvec3 e2 = c - a;
            const glm::dvec3 h = glm::cross(dir, e2);
            const double det = glm::dot(e1, h);

            if (std::abs(det) <= eps)
                return false; // Segment is parallel to triangle plane

            const double invDet = 1.0 / det;
            const glm::dvec3 s = p0 - a;
            const double u = invDet * glm::dot(s, h);
            if (u <= eps || u >= 1.0 - eps)
                return false;

            const glm::dvec3 q = glm::cross(s, e1);
            const double v = invDet * glm::dot(dir, q);
            if (v <= eps || (u + v) >= 1.0 - eps)
                return false;

            const double t = invDet * glm::dot(e2, q);
            return (t > eps && t < 1.0 - eps); // Strictly between endpoints p0 and p1
        }
        
        inline bool PointInOrOnTetrahedron(
        const std::vector<glm::vec3>& points,
        const Tetrahedron& tet,
        const glm::vec3& p,
        double eps = 1e-6)
        {
            const glm::vec3& a = points[tet.a];
            const glm::vec3& b = points[tet.b];
            const glm::vec3& c = points[tet.c];
            const glm::vec3& d = points[tet.d];

            const double s0 = Orient3D(a, b, c, d);
            const double p0 = Orient3D(a, b, c, p);
            if (std::abs(s0) > eps && ((s0 > 0.0 && p0 < -eps) || (s0 < 0.0 && p0 > eps)))
                return false;

            const double s1 = Orient3D(a, b, d, c);
            const double p1 = Orient3D(a, b, d, p);
            if (std::abs(s1) > eps && ((s1 > 0.0 && p1 < -eps) || (s1 < 0.0 && p1 > eps)))
                return false;

            const double s2 = Orient3D(a, c, d, b);
            const double p2 = Orient3D(a, c, d, p);
            if (std::abs(s2) > eps && ((s2 > 0.0 && p2 < -eps) || (s2 < 0.0 && p2 > eps)))
                return false;

            const double s3 = Orient3D(b, c, d, a);
            const double p3 = Orient3D(b, c, d, p);
            if (std::abs(s3) > eps && ((s3 > 0.0 && p3 < -eps) || (s3 < 0.0 && p3 > eps)))
                return false;

            return true;
        }

        inline bool TetHasFace(const Tetrahedron& tet, const FaceKey& targetKey)
        {
            for (const TriangleFace& face : tet.GetFaces())
            {
                if (FaceKey(face.a, face.b, face.c) == targetKey)
                    return true;
            }
            return false;
        }

        inline void GetOtherTwoVertices(const Tetrahedron& tet, int d, int e, int& outU, int& outV)
        {
            const int verts[4] = { tet.a, tet.b, tet.c, tet.d };
            int found = 0;
            for (int v : verts)
            {
                if (v != d && v != e)
                {
                    if (found == 0) outU = v;
                    else outV = v;
                    ++found;
                }
            }
        }
    }
}

namespace std
{
    template<>
    struct hash<mge::EdgeKey>
    {
        size_t operator()(const mge::EdgeKey& e) const noexcept
        {
            return (static_cast<size_t>(static_cast<uint32_t>(e.u)) << 32) ^
                    static_cast<size_t>(static_cast<uint32_t>(e.v));
        }
    };

    template<>
    struct hash<mge::FaceKey>
    {
        size_t operator()(const mge::FaceKey& f) const noexcept
        {
            size_t h1 = std::hash<int>{}(f.a);
            size_t h2 = std::hash<int>{}(f.b);
            size_t h3 = std::hash<int>{}(f.c);
            return h1 ^ (h2 * 2654435761u) ^ (h3 * 2246822519u);
        }
    };
}