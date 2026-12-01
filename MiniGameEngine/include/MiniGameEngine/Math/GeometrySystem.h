#pragma once

#include <random>
#include <vector>
#include <glm/vec3.hpp>

#include "MiniGameEngine/Core/BaseSystem.h"
#include "MiniGameEngine/Graphics/DynamicMesh.h"
#include "MiniGameEngine/Math/ConvexHull3D.h"
#include "MiniGameEngine/Math/Delaunay3D.h"

namespace mge
{
    enum class GeometryMode : int
    {
        ConvexHull3D = 0,
        Delaunay3D = 1
    };

    enum class PointDistribution : int
    {
        Cube = 0,
        SolidSphere = 1,
        SphereSurface = 2,
        CoplanarCube = 3
    };

    class GeometrySystem : public BaseSystem
    {
        // Point cloud & generation state
        std::vector<glm::vec3> m_Points;
        std::mt19937 m_Rng{ 42 };
        int m_RandomCount = 24;
        float m_CloudRadius = 2.5f;
        PointDistribution m_Distribution = PointDistribution::SolidSphere;
        glm::vec3 m_NewPointInput{ 0.0f, 0.0f, 0.0f };

        // Algorithm state
        GeometryMode m_Mode = GeometryMode::ConvexHull3D;
        bool m_bApplyCoplanarDelaunayFlips = true;
        ConvexHull3DResult m_HullResult;
        Delaunay3DResult m_DelaunayResult;
        double m_LastComputeMs = 0.0;

        bool m_bNeedsRecompute = true;
        bool m_bNeedsVisualRebuild = true;

        // Visualization settings
        bool m_bShowPoints = true;
        bool m_bShowWireframe = true;
        bool m_bShowFaces = true;
        bool m_bDoubleSided = false;
        float m_FaceAlpha = 0.45f;
        float m_PointSize = 9.0f;
        float m_TetShrink = 0.90f; // Shrinks each Delaunay tetrahedron toward its centroid

        // GPU Meshes
        LitTriangleMesh m_FaceMesh;
        UnlitPrimitiveMesh m_WireMesh;
        UnlitPrimitiveMesh m_PointMesh;

        void GenerateRandomCloud();
        void AddPoint(const glm::vec3& p);
        void AddRandomPoint();
        void RemovePoint(size_t index);

        void RecomputeAlgorithm();
        void RebuildVisualMeshes();
        void HandleShortcuts();

    public:
        bool Initialize() override;
        void DeInitialize() override;

        void Update(float deltaTime) override;
        void Render() override;
        void OnImGuiRender() override;
    };
}