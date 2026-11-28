#include "MiniGameEngine/Math/ConvexHull3D.h"

#include <cmath>

namespace mge
{
    namespace
    {
        constexpr double kVisibleEps = 1e-9; // Orient3D > eps => point dans int(E_) => face bleue
        using GeometryPredicates::Orient3D;
    }

    // ------------------------------------------------------------------
    // Utilitaires du graphe d'incidence
    // ------------------------------------------------------------------
    int HullMesh::FindOrCreateEdge(int u, int v, int faceIdx)
    {
        for (int i = 0; i < static_cast<int>(edges.size()); ++i)
        {
            if (edges[i].alive && edges[i].s1 == v && edges[i].s2 == u)
            {
                edges[i].fd = faceIdx; // parcourue en sens inverse => face droite
                return i;
            }
        }
        edges.push_back({ u, v, faceIdx, -1, true, HullMark::None });
        const int id = static_cast<int>(edges.size()) - 1;
        vertexEdge[u] = id;
        vertexEdge[v] = id;
        return id;
    }

    void HullMesh::ReplaceEdgeFace(int edgeIdx, int oldFace, int newFace)
    {
        HullEdge& E = edges[edgeIdx];
        if (E.fg == oldFace)      E.fg = newFace;
        else if (E.fd == oldFace) E.fd = newFace;
    }

    // ------------------------------------------------------------------
    // Etape 1 : Tetraedre initial C4 (4 sommets, 6 aretes, 4 facettes CCW)
    // ------------------------------------------------------------------
    bool HullMesh::InitTetrahedron(int a, int b, int c, int d)
    {
        const glm::vec3 center = (Pt(a) + Pt(b) + Pt(c) + Pt(d)) * 0.25f;

        auto addOutwardFace = [&](int i, int j, int k)
        {
            if (Orient3D(Pt(i), Pt(j), Pt(k), center) > 0.0) std::swap(j, k);
            const int fId = static_cast<int>(faces.size());
            HullFace f;
            f.v = { i, j, k };
            f.e = {
                FindOrCreateEdge(i, j, fId),
                FindOrCreateEdge(j, k, fId),
                FindOrCreateEdge(k, i, fId)
            };
            faces.push_back(f);
        };

        addOutwardFace(a, b, c);
        addOutwardFace(a, b, d);
        addOutwardFace(a, c, d);
        addOutwardFace(b, c, d);
        return true;
    }

    // ------------------------------------------------------------------
    // Etape 2 : Insertion incrementale de P_{q+1} = p (Cours 3, p. 22-25)
    //   1. Marquage des faces (Bleu = visible, Rouge = non visible)
    //   2. Marquage des aretes puis des sommets (Rouge / Bleu / Violet)
    //   3. Suppression des elements bleus
    //   4. Duplication du sous-graphe violet V -> V' et reconnexion avec p
    // ------------------------------------------------------------------
    void HullMesh::AddPoint(int p)
    {
        const int oldEdgeCount = static_cast<int>(edges.size());
        const int nVerts = static_cast<int>(vertexEdge.size());

        // 1. Marquage des faces : Bleu si p in int(E_), Rouge si p in E+
        bool anyBlue = false;
        for (HullFace& F : faces)
        {
            if (!F.alive) continue;
            if (Orient3D(Pt(F.v[0]), Pt(F.v[1]), Pt(F.v[2]), Pt(p)) > kVisibleEps)
            {
                F.mark = HullMark::Blue;
                anyBlue = true;
            }
            else
            {
                F.mark = HullMark::Red;
            }
        }
        if (!anyBlue) return; // Etape 2a : p appartient a Cq

        // 2a. Marquage des aretes (Cours 3, p. 23)
        for (int e = 0; e < oldEdgeCount; ++e)
        {
            if (!edges[e].alive) continue;
            const bool lgBlue = (faces[edges[e].fg].mark == HullMark::Blue);
            const bool rdBlue = (faces[edges[e].fd].mark == HullMark::Blue);
            if (!lgBlue && !rdBlue)    edges[e].mark = HullMark::Red;
            else if (lgBlue && rdBlue) edges[e].mark = HullMark::Blue;
            else                       edges[e].mark = HullMark::Violet;
        }

        // 2b. Marquage des sommets (ordre exact du cours : Rouge -> Bleu -> Violet)
        std::fill(vertexMark.begin(), vertexMark.end(), HullMark::None);
        auto markEndpoints = [&](HullMark target)
        {
            for (int e = 0; e < oldEdgeCount; ++e)
                if (edges[e].alive && edges[e].mark == target)
                {
                    vertexMark[edges[e].s1] = target;
                    vertexMark[edges[e].s2] = target;
                    if (target != HullMark::Blue)
                    {
                        vertexEdge[edges[e].s1] = e;
                        vertexEdge[edges[e].s2] = e;
                    }
                }
        };
        markEndpoints(HullMark::Red);
        markEndpoints(HullMark::Blue);
        markEndpoints(HullMark::Violet);

        // 3. Suppression des elements bleus
        for (HullFace& F : faces)
            if (F.alive && F.mark == HullMark::Blue) F.alive = false;
        for (int e = 0; e < oldEdgeCount; ++e)
            if (edges[e].alive && edges[e].mark == HullMark::Blue) edges[e].alive = false;
        for (int v = 0; v < nVerts; ++v)
            if (vertexMark[v] == HullMark::Blue) vertexEdge[v] = -1;

        // 4a. Duplication de V -> V' : chaque sommet violet S donne une nouvelle arete A' = [S, p]
        std::vector<int> dupEdge(nVerts, -1);
        for (int v = 0; v < nVerts; ++v)
        {
            if (vertexMark[v] != HullMark::Violet) continue;
            edges.push_back({ v, p, -1, -1, true, HullMark::None });
            const int eNew = static_cast<int>(edges.size()) - 1;
            dupEdge[v] = eNew;
            vertexEdge[v] = eNew;
            vertexEdge[p] = eNew;
        }

        // 4b. Duplication de V -> V' : chaque arete violette A donne une nouvelle face F' = (u, v, p)
        //     et reconnexion entre V, V' et p
        for (int e = 0; e < oldEdgeCount; ++e)
        {
            if (!edges[e].alive || edges[e].mark != HullMark::Violet) continue;

            const int fNew = static_cast<int>(faces.size());
            int u = -1, v = -1;

            // On conserve le sens de parcours qu'avait l'ancienne face bleue (CCW vu de l'exterieur)
            if (faces[edges[e].fg].mark == HullMark::Blue)
            {
                u = edges[e].s1;
                v = edges[e].s2;
                edges[e].fg = fNew;
            }
            else
            {
                u = edges[e].s2;
                v = edges[e].s1;
                edges[e].fd = fNew;
            }

            const int eV = dupEdge[v]; // orientee v -> p => F' est sa face gauche
            const int eU = dupEdge[u]; // orientee u -> p => F' la parcourt p -> u => face droite
            edges[eV].fg = fNew;
            edges[eU].fd = fNew;

            faces.push_back({ { u, v, p }, { e, eV, eU }, true, HullMark::None });
        }
    }

    // ------------------------------------------------------------------
    // Flip d'arete sur le graphe d'incidence (Cours 4, p. 30)
    //   Avant : T1 = (S1, S2, S3), T2 = (S2, S1, S4), A = S1 -> S2
    //   Apres : T1 = (S4, S3, S1), T2 = (S3, S4, S2), A = S4 -> S3
    // ------------------------------------------------------------------
    std::array<int, 4> HullMesh::FlipEdge(int edgeIdx)
    {
        HullEdge& A = edges[edgeIdx];
        const int t1 = A.fg, t2 = A.fd;
        const int s1 = A.s1, s2 = A.s2;

        int k1 = 0;
        while (faces[t1].e[k1] != edgeIdx) ++k1;
        const int s3 = faces[t1].v[(k1 + 2) % 3];
        const int a2 = faces[t1].e[(k1 + 1) % 3]; // S2 -> S3
        const int a1 = faces[t1].e[(k1 + 2) % 3]; // S3 -> S1

        int k2 = 0;
        while (faces[t2].e[k2] != edgeIdx) ++k2;
        const int s4 = faces[t2].v[(k2 + 2) % 3];
        const int a4 = faces[t2].e[(k2 + 1) % 3]; // S1 -> S4
        const int a3 = faces[t2].e[(k2 + 2) % 3]; // S4 -> S2

        A.s1 = s4;
        A.s2 = s3;

        faces[t1].v = { s4, s3, s1 };
        faces[t1].e = { edgeIdx, a1, a4 };

        faces[t2].v = { s3, s4, s2 };
        faces[t2].e = { edgeIdx, a3, a2 };

        ReplaceEdgeFace(a4, t2, t1);
        ReplaceEdgeFace(a2, t1, t2);

        vertexEdge[s1] = a1;
        vertexEdge[s2] = a3;
        vertexEdge[s3] = edgeIdx;
        vertexEdge[s4] = edgeIdx;

        return { a1, a2, a3, a4 };
    }

    // ------------------------------------------------------------------
    ConvexHull3DResult HullMesh::ToResult() const
    {
        ConvexHull3DResult result;
        for (const HullFace& f : faces)
            if (f.alive) result.faces.push_back({ f.v[0], f.v[1], f.v[2], true });

        for (int i = 0; i < static_cast<int>(vertexEdge.size()); ++i)
            if (vertexEdge[i] >= 0) result.hullVertexIndices.push_back(i);

        int aliveEdges = 0;
        for (const HullEdge& e : edges)
            if (e.alive) ++aliveEdges;

        result.stats.faces = static_cast<int>(result.faces.size());
        result.stats.vertices = static_cast<int>(result.hullVertexIndices.size());
        result.stats.edges = aliveEdges;
        return result;
    }

    // ------------------------------------------------------------------
    bool ConvexHull3D::BuildMesh(const std::vector<glm::vec3>& points, HullMesh& mesh)
    {
        const int n = static_cast<int>(points.size());
        if (n < 4) return false;

        // 1. Recherche de 4 points non coplanaires pour C4
        int i0 = 0, i1 = -1, i2 = -1, i3 = -1;
        for (int i = 1; i < n && i1 < 0; ++i)
            if (glm::length(points[i] - points[i0]) > 1e-5f) i1 = i;
        if (i1 < 0) return false;

        for (int i = 1; i < n && i2 < 0; ++i)
            if (i != i1 && glm::length(glm::cross(points[i1] - points[i0], points[i] - points[i0])) > 1e-5f) i2 = i;
        if (i2 < 0) return false;

        for (int i = 1; i < n && i3 < 0; ++i)
            if (i != i1 && i != i2 && std::abs(Orient3D(points[i0], points[i1], points[i2], points[i])) > 1e-6) i3 = i;
        if (i3 < 0) return false;

        mesh.InitTetrahedron(i0, i1, i2, i3);

        // 2. Insertion incrementale des points restants
        for (int p = 0; p < n; ++p)
            if (p != i0 && p != i1 && p != i2 && p != i3)
                mesh.AddPoint(p);
        return true;
    }

    ConvexHull3DResult ConvexHull3D::Compute(const std::vector<glm::vec3>& points)
    {
        HullMesh mesh(points);
        if (!BuildMesh(points, mesh)) return {};
        return mesh.ToResult();
    }
}
