#pragma once

#include <glm/glm.hpp>

#include "MiniGameEngine/Core/InfraStructure.h"
#include "MiniGameEngine/Graphics/DynamicMesh.h"
#include "MiniGameEngine/Graphics/OrbitCamera.h"
#include "MiniGameEngine/Graphics/Shader.h"

struct GLFWwindow;

namespace mge
{
    class Input;

    class Renderer : public InfraStructure
    {
        GLFWwindow* m_Window = nullptr;

        Shader m_LitShader;
        Shader m_UnlitShader;
        OrbitCamera m_Camera;

        UnlitPrimitiveMesh m_GridMesh;
        UnlitPrimitiveMesh m_AxesMesh;

        glm::vec3 m_LightDir{ -0.45f, -0.85f, -0.55f };
        glm::vec4 m_ClearColor{ 0.10f, 0.11f, 0.14f, 1.0f };

        int m_ViewportWidth = 1280;
        int m_ViewportHeight = 720;

        glm::mat4 m_ViewMatrix{ 1.0f };
        glm::mat4 m_ProjMatrix{ 1.0f };

        bool m_bShowGrid = true;
        bool m_bShowAxes = true;

        unsigned int m_Texture = 0;
        bool m_bUseTexture = true;

        void BuildReferenceGeometry();
        void BuildProceduralTexture();

    public:
        void SetWindow(GLFWwindow* window) { m_Window = window; }

        bool Initialize() final;
        void DeInitialize() final;

        void Update(const Input& input, float deltaTime);
        void BeginFrame();

        void DrawLitMesh(LitTriangleMesh& mesh,
                         float alpha = 1.0f,
                         bool doubleSided = false,
                         const glm::mat4& model = glm::mat4(1.0f)) const;

        void DrawLines(UnlitPrimitiveMesh& mesh,
                       float lineWidth = 1.5f,
                       const glm::mat4& model = glm::mat4(1.0f)) const;

        void DrawPoints(UnlitPrimitiveMesh& mesh,
                        float pointSize = 8.0f,
                        const glm::mat4& model = glm::mat4(1.0f)) const;

        OrbitCamera& GetCamera() { return m_Camera; }
        glm::vec3& GetLightDir() { return m_LightDir; }
        bool& ShowGrid() { return m_bShowGrid; }
        bool& ShowAxes() { return m_bShowAxes; }
        bool& UseTexture() { return m_bUseTexture; }
    };
}