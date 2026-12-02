#pragma once

#include <array>
#include <vector>
#include <glm/vec3.hpp>

#include "MiniGameEngine/Math/GeometryTypes.h"

namespace mge
{
    // Statistiques de la surface triangulee (affichees dans l'UI).
    struct SurfaceStats
    {
        int vertices = 0;
        int edges = 0;
        int faces = 0;
        int flips = 0;           // flips Delaunay (cas coplanaire)
        int degenerateFixed = 0; // triangles degeneres (3 points alignes) corriges
        bool EulerOk() const { return vertices - edges + faces == 2; }
    };

    struct ConvexHull3DResult
    {
        std::vector<TriangleFace> faces;    // Triangles CCW vus de l'exterieur
        std::vector<int> hullVertexIndices; // Sommets presents sur l'enveloppe
        SurfaceStats stats;
    };

    // Marquage de l'algorithme incremental (Cours 3, p. 22-25)
    enum class HullMark : uint8_t
    {
        None = 0,
        Red,    // Non visible (conserve)
        Blue,   // Visible (supprime)
        Violet  // Bordure / horizon (duplique en V')
    };

    // Arete orientee s1 -> s2 du graphe d'incidence (Cours 2, p. 16)
    struct HullEdge
    {
        int s1 = -1; // sommet initial
        int s2 = -1; // sommet final
        int fg = -1; // face gauche (parcourt s1 -> s2)
        int fd = -1; // face droite (parcourt s2 -> s1)
        bool alive = true;
        HullMark mark = HullMark::None;
    };

    // Facette triangulaire orientee CCW vue de l'exterieur (Cours 2, p. 16)
    struct HullFace
    {
        std::array<int, 3> v{ -1, -1, -1 }; // sommets CCW
        std::array<int, 3> e{ -1, -1, -1 }; // aretes incidentes CCW : e[i] relie v[i] et v[(i+1)%3]
        bool alive = true;
        HullMark mark = HullMark::None;
    };

    // Graphe d'incidence explicite Sommets / Aretes / Facettes (Cours 2 p. 16, Cours 3 p. 22-25)
    class HullMesh
    {
        const std::vector<glm::vec3>* m_Points;

        int FindOrCreateEdge(int u, int v, int faceIdx);
        void ReplaceEdgeFace(int edgeIdx, int oldFace, int newFace);

    public:
        std::vector<HullFace> faces;
        std::vector<HullEdge> edges;
        std::vector<int> vertexEdge;       // une arete incidente par sommet (-1 si hors enveloppe)
        std::vector<HullMark> vertexMark;  // marquage R/B/V des sommets

        explicit HullMesh(const std::vector<glm::vec3>& points)
            : m_Points(&points),
              vertexEdge(points.size(), -1),
              vertexMark(points.size(), HullMark::None) {}

        const glm::vec3& Pt(int i) const { return (*m_Points)[i]; }

        bool InitTetrahedron(int a, int b, int c, int d);
        void AddPoint(int p);

        // Flip d'une arete (Cours 4, p. 30). Retourne les 4 aretes du bord { A1, A2, A3, A4 }.
        std::array<int, 4> FlipEdge(int edgeIdx);

        ConvexHull3DResult ToResult() const;
    };

    class ConvexHull3D
    {
    public:
        static bool BuildMesh(const std::vector<glm::vec3>& points, HullMesh& mesh);
        // Flipping d'aretes sur les triangles adjacents coplanaires (critere Delaunay 2D) et degeneres (Cours 4, p. 30).
        static void ApplyCoplanarDelaunayFlips(HullMesh& mesh, int& outFlips, int& outDegenerateFixed);
        static ConvexHull3DResult Compute(const std::vector<glm::vec3>& points, bool applyDelaunayFlips = true);
    };
}
