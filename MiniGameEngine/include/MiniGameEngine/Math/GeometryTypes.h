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

    // Unordered face key (useful for finding shared/boundary faces in Bowyer-Watson)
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
        // Signed 6x volume of tetrahedron (a, b, c, d) in double precision.
        // Using right-hand rule on triangle (a, b, c) with normal n = cross(b - a, c - a):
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