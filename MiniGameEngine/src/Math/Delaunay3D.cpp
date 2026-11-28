#include "MiniGameEngine/Math/Delaunay3D.h"

#include <cmath>
#include <queue>

namespace mge
{
    namespace
    {
        constexpr double kCoplanarEps   = 1e-6; // |Orient3D| <= eps => 4 points coplanaires
        constexpr double kDegenerateEps = 1e-7; // |(b-a)x(c-a)| <= eps => triangle degenere
        constexpr double kCircleEps     = 1e-7;
        using GeometryPredicates::Orient3D;

        bool IsDegenerate(const HullMesh& m, const HullFace& f)
        {
            const glm::dvec3 a(m.Pt(f.v[0])), b(m.Pt(f.v[1])), c(m.Pt(f.v[2]));
            return glm::length(glm::cross(b - a, c - a)) <= kDegenerateEps;
        }

        // Arete la plus longue d'un triangle degenere (3 points alignes) :
        // son sommet oppose est le point du milieu.
        int LongestEdgeId(const HullMesh& m, const HullFace& f)
        {
            int bestEdge = f.e[0];
            double bestLenSq = -1.0;
            for (int i = 0; i < 3; ++i)
            {
                const glm::dvec3 d = glm::dvec3(m.Pt(f.v[(i + 1) % 3])) - glm::dvec3(m.Pt(f.v[i]));
                const double lenSq = glm::dot(d, d);
                if (lenSq > bestLenSq) { bestLenSq = lenSq; bestEdge = f.e[i]; }
            }
            return bestEdge;
        }

        // Critere de Delaunay 2D dans le plan commun de 4 points coplanaires (a, b, c, d) :
        // Projection isometrique dans une base orthonormee (u, v) du plan, puis
        // calcul du centre O et rayon r du cercle circonscrit (Cours 2 p. 13)
        // et test de puissance Sigma(d) = ||d - O||^2 - r^2 < 0 (Cours 4 p. 28-29).
        bool InCircumcircle2D(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d)
        {
            const glm::dvec3 ab = glm::dvec3(b) - glm::dvec3(a);
            const glm::dvec3 ac = glm::dvec3(c) - glm::dvec3(a);
            const glm::dvec3 ad = glm::dvec3(d) - glm::dvec3(a);

            const glm::dvec3 n = glm::cross(ab, ac);
            const double lenAB = glm::length(ab);
            const double lenN = glm::length(n);
            if (lenAB <= kDegenerateEps || lenN <= kDegenerateEps) return false;

            const glm::dvec3 u = ab / lenAB;
            const glm::dvec3 v = glm::cross(n / lenN, u);

            // Coordonnees 2D dans (u, v) : A=(0,0), B=(bx,0), C=(cx,cy), D=(dx,dy)
            const double bx = lenAB;
            const double cx = glm::dot(ac, u), cy = glm::dot(ac, v);
            const double dx = glm::dot(ad, u), dy = glm::dot(ad, v);
            if (std::abs(cy) <= kDegenerateEps) return false;

            // Systeme lineaire du cercle circonscrit (Cours 2, p. 13)
            const double ox = 0.5 * bx;
            const double oy = (cx * cx + cy * cy - 2.0 * cx * ox) / (2.0 * cy);
            const double rSq = ox * ox + oy * oy;

            // Puissance de D par rapport au cercle circonscrit (Cours 4, p. 28-29)
            const double distSq = (dx - ox) * (dx - ox) + (dy - oy) * (dy - oy);
            return (distSq - rSq) < -kCircleEps * (1.0 + rSq);
        }

        // Indique si l'arete edgeIdx doit etre flippee (cas degenere ou cas coplanaire non Delaunay).
        bool ShouldFlip(const HullMesh& m, int edgeIdx, bool& outIsDegenerate)
        {
            outIsDegenerate = false;
            const HullEdge& E = m.edges[edgeIdx];
            if (!E.alive || E.fg < 0 || E.fd < 0) return false;

            const HullFace& T1 = m.faces[E.fg];
            const HullFace& T2 = m.faces[E.fd];
            if (!T1.alive || !T2.alive) return false;

            int k1 = 0; while (T1.e[k1] != edgeIdx) ++k1;
            int k2 = 0; while (T2.e[k2] != edgeIdx) ++k2;

            const int s1 = E.s1, s2 = E.s2;
            const int s3 = T1.v[(k1 + 2) % 3];
            const int s4 = T2.v[(k2 + 2) % 3];
            if (s3 == s4) return false;

            const glm::dvec3 p1(m.Pt(s1)), p2(m.Pt(s2)), p3(m.Pt(s3)), p4(m.Pt(s4));
            const bool deg1 = IsDegenerate(m, T1);
            const bool deg2 = IsDegenerate(m, T2);

            // Cas 1 : l'un des deux triangles est degenere (3 points alignes)
            // On flippe sa plus longue arete si l'autre triangle est valide (decoupe propre du voisin)
            if (deg1 || deg2)
            {
                if (deg1 && deg2) return false;
                if (deg1 && LongestEdgeId(m, T1) != edgeIdx) return false;
                if (deg2 && LongestEdgeId(m, T2) != edgeIdx) return false;

                const double areaNew1 = glm::length(glm::cross(p3 - p4, p1 - p4));
                const double areaNew2 = glm::length(glm::cross(p4 - p3, p2 - p3));
                if (areaNew1 <= kDegenerateEps || areaNew2 <= kDegenerateEps) return false;

                outIsDegenerate = true;
                return true;
            }

            // Cas 2 : deux triangles non coplanaires => deja Delaunay (sphere circonscrite vide sur conv(S))
            if (std::abs(Orient3D(m.Pt(s1), m.Pt(s2), m.Pt(s3), m.Pt(s4))) > kCoplanarEps)
                return false;

            // Cas 3 : deux triangles adjacents coplanaires => critere de Delaunay 2D
            // Verifier la stricte convexite du quadrilatere (S1, S4, S2, S3)
            const glm::dvec3 n = glm::cross(p2 - p1, p3 - p1);
            const double c1 = glm::dot(glm::cross(p3 - p4, p1 - p4), n); // aire signee de (S4, S3, S1)
            const double c2 = glm::dot(glm::cross(p4 - p3, p2 - p3), n); // aire signee de (S3, S4, S2)
            if (c1 <= kDegenerateEps || c2 <= kDegenerateEps) return false;

            return InCircumcircle2D(m.Pt(s1), m.Pt(s2), m.Pt(s3), m.Pt(s4));
        }
    }

    // ------------------------------------------------------------------
    // Triangulation de Delaunay 3D par enveloppe convexe + flipping d'aretes
    // (Cours 4, p. 30 : file d'aretes candidates Ac)
    // ------------------------------------------------------------------
    Delaunay3DResult Delaunay3D::Compute(const std::vector<glm::vec3>& points)
    {
        Delaunay3DResult out;

        // 1. Enveloppe convexe incrementale 3D (deja Delaunay hors cas coplanaires)
        HullMesh mesh(points);
        if (!ConvexHull3D::BuildMesh(points, mesh)) return out;

        // 2. Initialisation de la file Ac avec toutes les aretes vivantes
        std::queue<int> Ac;
        std::vector<char> inQueue(mesh.edges.size(), 0);
        for (int e = 0; e < static_cast<int>(mesh.edges.size()); ++e)
        {
            if (mesh.edges[e].alive)
            {
                Ac.push(e);
                inQueue[e] = 1;
            }
        }

        // 3. Algorithme de flipping d'aretes (Cours 4, p. 30)
        int flips = 0, degenerateFixed = 0;
        const int maxFlips = 20 * static_cast<int>(mesh.faces.size()) + 100;

        while (!Ac.empty() && flips < maxFlips)
        {
            const int e = Ac.front();
            Ac.pop();
            inQueue[e] = 0;

            bool isDeg = false;
            if (!ShouldFlip(mesh, e, isDeg)) continue;

            const auto boundary = mesh.FlipEdge(e); // { A1, A2, A3, A4 }
            ++flips;
            if (isDeg) ++degenerateFixed;

            for (int nbEdge : boundary)
            {
                if (!inQueue[nbEdge])
                {
                    Ac.push(nbEdge);
                    inQueue[nbEdge] = 1;
                }
            }
        }

        ConvexHull3DResult hull = mesh.ToResult();
        out.faces = std::move(hull.faces);
        out.hullVertexIndices = std::move(hull.hullVertexIndices);
        out.stats = hull.stats;
        out.stats.flips = flips;
        out.stats.degenerateFixed = degenerateFixed;
        return out;
    }
}
