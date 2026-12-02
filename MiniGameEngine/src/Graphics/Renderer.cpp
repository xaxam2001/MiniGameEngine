#include "MiniGameEngine/Graphics/Renderer.h"

#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "MiniGameEngine/Input/Input.h"

namespace mge
{
    void Renderer::BuildReferenceGeometry()
    {
        m_GridMesh.Initialize();
        m_GridMesh.Clear();

        constexpr int halfExtent = 5;
        const glm::vec4 gridColor(0.28f, 0.30f, 0.35f, 0.65f);
        const glm::vec4 majorColor(0.38f, 0.40f, 0.46f, 0.85f);

        for (int i = -halfExtent; i <= halfExtent; ++i)
        {
            const float f = static_cast<float>(i);
            const glm::vec4 col = (i == 0) ? majorColor : gridColor;
            m_GridMesh.AddLine({ f, 0.0f, -static_cast<float>(halfExtent) },
                               { f, 0.0f,  static_cast<float>(halfExtent) }, col);
            m_GridMesh.AddLine({ -static_cast<float>(halfExtent), 0.0f, f },
                               {  static_cast<float>(halfExtent), 0.0f, f }, col);
        }
        m_GridMesh.UploadIfDirty();

        m_AxesMesh.Initialize();
        m_AxesMesh.Clear();
        constexpr float axisLen = 2.5f;
        m_AxesMesh.AddLine({ 0.0f, 0.0f, 0.0f }, { axisLen, 0.0f, 0.0f }, { 0.90f, 0.25f, 0.25f, 1.0f }); // X
        m_AxesMesh.AddLine({ 0.0f, 0.0f, 0.0f }, { 0.0f, axisLen, 0.0f }, { 0.25f, 0.85f, 0.35f, 1.0f }); // Y
        m_AxesMesh.AddLine({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, axisLen }, { 0.25f, 0.55f, 0.95f, 1.0f }); // Z
        m_AxesMesh.UploadIfDirty();
    }

    // Texture procedurale : damier doux + fines lignes (pas de dependance a un chargeur d'images)
    void Renderer::BuildProceduralTexture()
    {
        constexpr int size = 128;
        std::vector<unsigned char> pixels(size * size * 4);
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x)
            {
                const bool checker = ((x / 32) + (y / 32)) % 2 == 0;
                const bool line = (x % 32 == 0) || (y % 32 == 0);
                unsigned char v = checker ? 235 : 190;
                if (line) v = 120;
                unsigned char* px = &pixels[(y * size + x) * 4];
                px[0] = px[1] = px[2] = v;
                px[3] = 255;
            }

        glGenTextures(1, &m_Texture);
        glBindTexture(GL_TEXTURE_2D, m_Texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    bool Renderer::Initialize()
    {
#ifdef _DEBUG
        m_DebugName = "Renderer";
#endif
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);

        glEnable(GL_PROGRAM_POINT_SIZE);
        glEnable(GL_MULTISAMPLE);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        bool ok = true;
        ok &= m_LitShader.LoadFromFiles("shaders/lit.vert", "shaders/lit.frag");
        ok &= m_UnlitShader.LoadFromFiles("shaders/unlit.vert", "shaders/unlit.frag");

        if (!ok)
        {
            std::cerr << "[Renderer] Failed to load shaders.\n";
            return false;
        }

        BuildReferenceGeometry();
        BuildProceduralTexture();
        return true;
    }

    void Renderer::DeInitialize()
    {
        m_GridMesh.Destroy();
        m_AxesMesh.Destroy();
        if (m_Texture != 0) { glDeleteTextures(1, &m_Texture); m_Texture = 0; }
        m_LitShader.Destroy();
        m_UnlitShader.Destroy();
    }

    void Renderer::Update(const Input& input, float deltaTime)
    {
        m_Camera.Update(input, deltaTime);
    }

    void Renderer::BeginFrame()
    {
        if (m_Window)
        {
            glfwGetFramebufferSize(m_Window, &m_ViewportWidth, &m_ViewportHeight);
            if (m_ViewportWidth > 0 && m_ViewportHeight > 0)
            {
                glViewport(0, 0, m_ViewportWidth, m_ViewportHeight);
            }
        }

        glClearColor(m_ClearColor.r, m_ClearColor.g, m_ClearColor.b, m_ClearColor.a);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const float aspect = (m_ViewportHeight > 0)
            ? static_cast<float>(m_ViewportWidth) / static_cast<float>(m_ViewportHeight)
            : 16.0f / 9.0f;

        m_ViewMatrix = m_Camera.GetViewMatrix();
        m_ProjMatrix = m_Camera.GetProjectionMatrix(aspect);

        if (m_bShowGrid) DrawLines(m_GridMesh, 1.0f);
        if (m_bShowAxes) DrawLines(m_AxesMesh, 2.5f);
    }

    void Renderer::DrawLitMesh(LitTriangleMesh& mesh, float alpha, bool doubleSided, const glm::mat4& model) const
    {
        mesh.UploadIfDirty();
        if (mesh.Empty() || !m_LitShader.IsValid()) return;

        const bool isTransparent = alpha < 0.99f;

        // Slight depth bias prevents overlaid wireframe lines from Z-fighting
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0f, 1.0f);

        if (isTransparent) glDepthMask(GL_FALSE);

        m_LitShader.Bind();
        m_LitShader.SetMat4("uModel", model);
        m_LitShader.SetMat4("uView", m_ViewMatrix);
        m_LitShader.SetMat4("uProj", m_ProjMatrix);
        m_LitShader.SetVec3("uLightDir", m_LightDir);
        m_LitShader.SetVec3("uViewPos", m_Camera.GetPosition());
        m_LitShader.SetFloat("uAlpha", alpha);
        m_LitShader.SetInt("uDoubleSided", doubleSided ? 1 : 0);
        m_LitShader.SetInt("uUseTexture", m_bUseTexture ? 1 : 0);
        m_LitShader.SetInt("uTexture", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_Texture);

        mesh.Draw();

        glBindTexture(GL_TEXTURE_2D, 0);

        Shader::Unbind();

        if (isTransparent) glDepthMask(GL_TRUE);
        glDisable(GL_POLYGON_OFFSET_FILL);
    }

    void Renderer::DrawLines(UnlitPrimitiveMesh& mesh, float lineWidth, const glm::mat4& model) const
    {
        mesh.UploadIfDirty();
        if (mesh.Empty() || !m_UnlitShader.IsValid()) return;

        glLineWidth(lineWidth);

        m_UnlitShader.Bind();
        m_UnlitShader.SetMat4("uMVP", m_ProjMatrix * m_ViewMatrix * model);
        m_UnlitShader.SetFloat("uPointSize", 1.0f);
        m_UnlitShader.SetInt("uIsPoint", 0);

        mesh.DrawLines();

        Shader::Unbind();
    }

    void Renderer::DrawPoints(UnlitPrimitiveMesh& mesh, float pointSize, const glm::mat4& model) const
    {
        mesh.UploadIfDirty();
        if (mesh.Empty() || !m_UnlitShader.IsValid()) return;

        m_UnlitShader.Bind();
        m_UnlitShader.SetMat4("uMVP", m_ProjMatrix * m_ViewMatrix * model);
        m_UnlitShader.SetFloat("uPointSize", pointSize);
        m_UnlitShader.SetInt("uIsPoint", 1);

        mesh.DrawPoints();

        Shader::Unbind();
    }
}