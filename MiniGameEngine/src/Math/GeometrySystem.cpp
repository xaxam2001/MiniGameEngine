#include "MiniGameEngine/Math/GeometrySystem.h"

#include <chrono>
#include <cmath>
#include <unordered_set>

#include <GLFW/glfw3.h>
#include <imgui.h>

#include "MiniGameEngine/Core/EngineContext.h"
#include "MiniGameEngine/Graphics/Renderer.h"
#include "MiniGameEngine/Input/Input.h"

namespace mge
{
    bool GeometrySystem::Initialize()
    {
        m_FaceMesh.Initialize();
        m_WireMesh.Initialize();
        m_PointMesh.Initialize();

        GenerateRandomCloud();
        return true;
    }

    void GeometrySystem::DeInitialize()
    {
        m_FaceMesh.Destroy();
        m_WireMesh.Destroy();
        m_PointMesh.Destroy();
    }

    void GeometrySystem::GenerateRandomCloud()
    {
        m_Points.clear();
        m_Points.reserve(static_cast<size_t>(m_RandomCount));

        std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

        for (int i = 0; i < m_RandomCount; ++i)
        {
            glm::vec3 p(0.0f);
            if (m_Distribution == PointDistribution::Cube)
            {
                p = glm::vec3(dist(m_Rng), dist(m_Rng), dist(m_Rng)) * m_CloudRadius;
            }
            else if (m_Distribution == PointDistribution::SolidSphere)
            {
                do
                {
                    p = glm::vec3(dist(m_Rng), dist(m_Rng), dist(m_Rng));
                } while (glm::dot(p, p) > 1.0f);
                p *= m_CloudRadius;
            }
            else if (m_Distribution == PointDistribution::SphereSurface)
            {
                do
                {
                    p = glm::vec3(dist(m_Rng), dist(m_Rng), dist(m_Rng));
                } while (glm::dot(p, p) < 1e-4f || glm::dot(p, p) > 1.0f);
                p = glm::normalize(p) * m_CloudRadius;
            }
            else // CoplanarCube : points sur les faces d'un cube (declenche des flips coplanaires)
            {
                // On place d'abord des points coplanaires non-sommets puis les 8 coins pour creer des faces coplanaires
                const float r = m_CloudRadius;
                if (i < 6)
                {
                    // Points decales sur chacune des 6 faces (excentres pour provoquer des flips Delaunay 2D)
                    const glm::vec3 facePts[6] = {
                        {  r,  0.35f * r,  0.20f * r },
                        { -r, -0.30f * r,  0.25f * r },
                        {  0.25f * r,  r, -0.35f * r },
                        { -0.20f * r, -r,  0.30f * r },
                        {  0.35f * r, -0.25f * r,  r },
                        { -0.30f * r,  0.20f * r, -r }
                    };
                    p = facePts[i];
                }
                else if (i < 14)
                {
                    const int c = i - 6;
                    p = glm::vec3((c & 1) ? r : -r, (c & 2) ? r : -r, (c & 4) ? r : -r);
                }
                else
                {
                    // Points supplementaires sur une face aleatoire du cube
                    const int face = i % 6;
                    const float u = dist(m_Rng) * r;
                    const float v = dist(m_Rng) * r;
                    switch (face)
                    {
                        case 0: p = {  r, u, v }; break;
                        case 1: p = { -r, u, v }; break;
                        case 2: p = { u,  r, v }; break;
                        case 3: p = { u, -r, v }; break;
                        case 4: p = { u, v,  r }; break;
                        default: p = { u, v, -r }; break;
                    }
                }
            }

            m_Points.push_back(p);
        }

        m_bNeedsRecompute = true;
    }

    void GeometrySystem::AddPoint(const glm::vec3& p)
    {
        m_Points.push_back(p);
        m_bNeedsRecompute = true;
    }

    void GeometrySystem::AddRandomPoint()
    {
        std::uniform_real_distribution<float> dist(-m_CloudRadius, m_CloudRadius);
        AddPoint({ dist(m_Rng), dist(m_Rng), dist(m_Rng) });
    }

    void GeometrySystem::RemovePoint(size_t index)
    {
        if (index < m_Points.size())
        {
            m_Points.erase(m_Points.begin() + static_cast<ptrdiff_t>(index));
            m_bNeedsRecompute = true;
        }
    }

    void GeometrySystem::RecomputeAlgorithm()
    {
        const auto t0 = std::chrono::high_resolution_clock::now();

        if (m_Mode == GeometryMode::ConvexHull3D)
        {
            m_HullResult = ConvexHull3D::Compute(m_Points, m_bApplyCoplanarDelaunayFlips);
        }
        else
        {
            m_DelaunayResult = Delaunay3D::Compute(m_Points);
        }

        const auto t1 = std::chrono::high_resolution_clock::now();
        m_LastComputeMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

        m_bNeedsRecompute = false;
        m_bNeedsVisualRebuild = true;
    }

    void GeometrySystem::RebuildVisualMeshes()
    {
        m_FaceMesh.Clear();
        m_WireMesh.Clear();
        m_PointMesh.Clear();

        // Highlight hull vertices in gold when in Convex Hull mode
        std::unordered_set<int> highlightedVerts;
        if (m_Mode == GeometryMode::ConvexHull3D)
        {
            highlightedVerts.insert(m_HullResult.hullVertexIndices.begin(),
                                    m_HullResult.hullVertexIndices.end());
        }

        const glm::vec4 defaultPointCol(0.92f, 0.94f, 0.98f, 1.0f);
        const glm::vec4 hullPointCol(1.00f, 0.78f, 0.22f, 1.0f);

        for (int i = 0; i < static_cast<int>(m_Points.size()); ++i)
        {
            const bool isHighlighted = highlightedVerts.count(i) > 0;
            m_PointMesh.AddPoint(m_Points[i], isHighlighted ? hullPointCol : defaultPointCol);
        }

        if (m_Mode == GeometryMode::ConvexHull3D)
        {
            const glm::vec4 faceCol = m_bApplyCoplanarDelaunayFlips
                ? glm::vec4(0.30f, 0.80f, 0.62f, 1.0f)
                : glm::vec4(0.24f, 0.62f, 0.92f, 1.0f);
            const glm::vec4 wireCol(0.95f, 0.97f, 1.00f, 0.90f);
            std::unordered_set<EdgeKey> drawnEdges;

            for (const auto& f : m_HullResult.faces)
            {
                if (!f.bValid) continue;
                const glm::vec3& a = m_Points[f.a];
                const glm::vec3& b = m_Points[f.b];
                const glm::vec3& c = m_Points[f.c];

                m_FaceMesh.AddTriangle(a, b, c, faceCol);

                auto tryAddEdge = [&](int u, int v)
                {
                    if (drawnEdges.insert(EdgeKey(u, v)).second)
                        m_WireMesh.AddLine(m_Points[u], m_Points[v], wireCol);
                };
                tryAddEdge(f.a, f.b);
                tryAddEdge(f.b, f.c);
                tryAddEdge(f.c, f.a);
            }
        }
        else // Delaunay3D
        {
            const glm::vec4 tetFaceCol(0.30f, 0.80f, 0.62f, 1.0f);
            const glm::vec4 tetWireCol(0.85f, 0.98f, 0.92f, 0.85f);

            for (const auto& tet : m_DelaunayResult.tetrahedra)
            {
                if (!tet.bValid) continue;

                glm::vec3 a = m_Points[tet.a];
                glm::vec3 b = m_Points[tet.b];
                glm::vec3 c = m_Points[tet.c];
                glm::vec3 d = m_Points[tet.d];

                if (m_TetShrink < 0.999f)
                {
                    const glm::vec3 center = (a + b + c + d) * 0.25f;
                    a = center + (a - center) * m_TetShrink;
                    b = center + (b - center) * m_TetShrink;
                    c = center + (c - center) * m_TetShrink;
                    d = center + (d - center) * m_TetShrink;
                }

                m_FaceMesh.AddTetrahedron(a, b, c, d, tetFaceCol);
                m_WireMesh.AddWireTetrahedron(a, b, c, d, tetWireCol);
            }
        }

        m_bNeedsVisualRebuild = false;
    }

    void GeometrySystem::HandleShortcuts()
    {
        const Input& input = EngineContext::Instance->Input();
        if (input.IsKeyboardCapturedByUI()) return;

        if (input.IsKeyJustPressed(GLFW_KEY_1))
        {
            m_Mode = GeometryMode::ConvexHull3D;
            m_bNeedsRecompute = true;
        }
        if (input.IsKeyJustPressed(GLFW_KEY_2))
        {
            m_Mode = GeometryMode::Delaunay3D;
            m_bNeedsRecompute = true;
        }
        if (input.IsKeyJustPressed(GLFW_KEY_G))
        {
            GenerateRandomCloud();
        }
        if (input.IsKeyJustPressed(GLFW_KEY_A))
        {
            AddRandomPoint();
        }
        if (input.IsKeyJustPressed(GLFW_KEY_BACKSPACE) && !m_Points.empty())
        {
            RemovePoint(m_Points.size() - 1);
        }
        if (input.IsKeyJustPressed(GLFW_KEY_P)) m_bShowPoints = !m_bShowPoints;
        if (input.IsKeyJustPressed(GLFW_KEY_W)) m_bShowWireframe = !m_bShowWireframe;
        if (input.IsKeyJustPressed(GLFW_KEY_F)) m_bShowFaces = !m_bShowFaces;
    }

    void GeometrySystem::Update(float /*deltaTime*/)
    {
        HandleShortcuts();

        if (m_bNeedsRecompute) RecomputeAlgorithm();
        if (m_bNeedsVisualRebuild) RebuildVisualMeshes();
    }

    void GeometrySystem::Render()
    {
        Renderer& renderer = EngineContext::Instance->Renderer();

        // Draw opaque geometry first, then transparent faces last
        const bool isTransparent = m_FaceAlpha < 0.99f;

        if (m_bShowFaces && !isTransparent)
            renderer.DrawLitMesh(m_FaceMesh, m_FaceAlpha, m_bDoubleSided);

        if (m_bShowWireframe)
            renderer.DrawLines(m_WireMesh, 1.5f);

        if (m_bShowPoints)
            renderer.DrawPoints(m_PointMesh, m_PointSize);

        if (m_bShowFaces && isTransparent)
            renderer.DrawLitMesh(m_FaceMesh, m_FaceAlpha, m_bDoubleSided);
    }

    void GeometrySystem::OnImGuiRender()
    {
        Renderer& renderer = EngineContext::Instance->Renderer();

        ImGui::SetNextWindowPos(ImVec2(16, 16), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(330, 580), ImGuiCond_FirstUseEver);
        ImGui::Begin("3D Computational Geometry");

        // --- Algorithm Mode ---
        int modeIdx = static_cast<int>(m_Mode);
        if (ImGui::RadioButton("Convex Hull 3D [1]", &modeIdx, 0) ||
            ImGui::RadioButton("Delaunay 3D [2]", &modeIdx, 1))
        {
            m_Mode = static_cast<GeometryMode>(modeIdx);
            m_bNeedsRecompute = true;
        }
        if (m_Mode == GeometryMode::ConvexHull3D)
        {
            if (ImGui::Checkbox("Delaunay Flips (coplanar)", &m_bApplyCoplanarDelaunayFlips))
                m_bNeedsRecompute = true;
        }

        ImGui::Separator();

        // --- Stats ---
        ImGui::Text("Points: %zu", m_Points.size());
        if (m_Mode == GeometryMode::ConvexHull3D)
        {
            const SurfaceStats& st = m_HullResult.stats;
            ImGui::Text("Hull: V=%d  E=%d  F=%d  (Euler %s)", st.vertices, st.edges, st.faces, st.EulerOk() ? "OK" : "KO");
            ImGui::Text("Coplanar flips: %d  (degenerate fixed: %d)", st.flips, st.degenerateFixed);
        }
        else
        {
            ImGui::Text("Tetrahedra: %zu", m_DelaunayResult.tetrahedra.size());
        }
        ImGui::Text("Compute Time: %.3f ms", m_LastComputeMs);

        ImGui::Separator();

        // --- Random Cloud Generator ---
        if (ImGui::CollapsingHeader("Point Cloud Generator", ImGuiTreeNodeFlags_DefaultOpen))
        {
            const char* distNames[] = { "Cube", "Solid Sphere", "Sphere Surface", "Coplanar Cube" };
            int distIdx = static_cast<int>(m_Distribution);
            if (ImGui::Combo("Distribution", &distIdx, distNames, 4))
                m_Distribution = static_cast<PointDistribution>(distIdx);

            ImGui::SliderInt("Count", &m_RandomCount, 4, 250);
            ImGui::SliderFloat("Radius", &m_CloudRadius, 0.5f, 6.0f);

            if (ImGui::Button("Regenerate [G]", ImVec2(-1, 0)))
                GenerateRandomCloud();
        }

        // --- Manual Point Editing ---
        if (ImGui::CollapsingHeader("Manual Points", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::DragFloat3("XYZ", &m_NewPointInput.x, 0.05f, -10.0f, 10.0f);
            if (ImGui::Button("Add Point"))
                AddPoint(m_NewPointInput);
            ImGui::SameLine();
            if (ImGui::Button("Add Random [A]"))
                AddRandomPoint();

            if (ImGui::Button("Remove Last [Bksp]") && !m_Points.empty())
                RemovePoint(m_Points.size() - 1);
            ImGui::SameLine();
            if (ImGui::Button("Clear All"))
            {
                m_Points.clear();
                m_bNeedsRecompute = true;
            }

            if (ImGui::TreeNode("Point List"))
            {
                int indexToRemove = -1;
                for (size_t i = 0; i < m_Points.size(); ++i)
                {
                    ImGui::PushID(static_cast<int>(i));
                    if (ImGui::DragFloat3("##pt", &m_Points[i].x, 0.02f))
                        m_bNeedsRecompute = true;
                    ImGui::SameLine();
                    if (ImGui::SmallButton("X"))
                        indexToRemove = static_cast<int>(i);
                    ImGui::PopID();
                }
                if (indexToRemove >= 0)
                    RemovePoint(static_cast<size_t>(indexToRemove));
                ImGui::TreePop();
            }
        }

        // --- Display Settings ---
        if (ImGui::CollapsingHeader("Visualization", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::Checkbox("Points [P]", &m_bShowPoints);
            ImGui::SameLine();
            ImGui::Checkbox("Wireframe [W]", &m_bShowWireframe);
            ImGui::SameLine();
            ImGui::Checkbox("Faces [F]", &m_bShowFaces);

            ImGui::SliderFloat("Face Alpha", &m_FaceAlpha, 0.05f, 1.0f);
            ImGui::SliderFloat("Point Size", &m_PointSize, 3.0f, 18.0f);
            ImGui::Checkbox("Double-Sided Lighting", &m_bDoubleSided);
            ImGui::SetItemTooltip("Uncheck to tint inward-facing triangles dark red (useful to debug Convex Hull winding).");

            if (m_Mode == GeometryMode::Delaunay3D)
            {
                if (ImGui::SliderFloat("Tet Shrink", &m_TetShrink, 0.35f, 1.0f))
                    m_bNeedsVisualRebuild = true;
            }

            ImGui::Checkbox("Texture", &renderer.UseTexture());
            ImGui::SameLine();
            ImGui::Checkbox("Grid", &renderer.ShowGrid());
            ImGui::SameLine();
            ImGui::Checkbox("Axes", &renderer.ShowAxes());

            if (ImGui::Button("Reset Camera [R]", ImVec2(-1, 0)))
                renderer.GetCamera().Reset();
        }

        ImGui::Separator();
        ImGui::TextDisabled("LMB: Orbit | RMB/MMB: Pan | Scroll: Zoom | Esc: Quit");
        ImGui::End();
    }
}