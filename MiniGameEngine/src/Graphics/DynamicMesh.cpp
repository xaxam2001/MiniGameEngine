#include "MiniGameEngine/Graphics/DynamicMesh.h"

#include <cstddef>
#include <GL/glew.h>

namespace mge
{
    // ==================== LitTriangleMesh ====================

    LitTriangleMesh::~LitTriangleMesh()
    {
        Destroy();
    }

    void LitTriangleMesh::Initialize()
    {
        if (m_VAO != 0) return;

        glGenVertexArrays(1, &m_VAO);
        glGenBuffers(1, &m_VBO);

        glBindVertexArray(m_VAO);
        glBindBuffer(GL_ARRAY_BUFFER, m_VBO);

        // layout(location = 0) Position
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(LitVertex),
                              reinterpret_cast<void*>(offsetof(LitVertex, Position)));

        // layout(location = 1) Normal
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(LitVertex),
                              reinterpret_cast<void*>(offsetof(LitVertex, Normal)));

        // layout(location = 2) Color
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(LitVertex),
                              reinterpret_cast<void*>(offsetof(LitVertex, Color)));

        // layout(location = 3) UV
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(LitVertex),
                              reinterpret_cast<void*>(offsetof(LitVertex, UV)));

        glBindVertexArray(0);
    }

    void LitTriangleMesh::Destroy()
    {
        if (m_VBO != 0) { glDeleteBuffers(1, &m_VBO); m_VBO = 0; }
        if (m_VAO != 0) { glDeleteVertexArrays(1, &m_VAO); m_VAO = 0; }
        m_Vertices.clear();
        m_bDirty = false;
    }

    void LitTriangleMesh::Clear()
    {
        m_Vertices.clear();
        m_bDirty = true;
    }

    void LitTriangleMesh::AddTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec4& color)
    {
        glm::vec3 cross = glm::cross(b - a, c - a);
        float lenSq = glm::dot(cross, cross);
        glm::vec3 normal = (lenSq > 1e-12f) ? (cross / std::sqrt(lenSq)) : glm::vec3(0.0f, 1.0f, 0.0f);

        // Projection planaire (axe dominant de la normale) : les triangles coplanaires partagent la meme texture
        const glm::vec3 an = glm::abs(normal);
        auto uv = [&](const glm::vec3& p) -> glm::vec2
        {
            if (an.x >= an.y && an.x >= an.z) return glm::vec2(p.y, p.z) * 0.5f;
            if (an.y >= an.z)                 return glm::vec2(p.x, p.z) * 0.5f;
            return glm::vec2(p.x, p.y) * 0.5f;
        };

        m_Vertices.push_back({ a, normal, color, uv(a) });
        m_Vertices.push_back({ b, normal, color, uv(b) });
        m_Vertices.push_back({ c, normal, color, uv(c) });
        m_bDirty = true;
    }

    void LitTriangleMesh::AddTetrahedron(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d, const glm::vec4& color)
    {
        // Ensure outward-facing normals relative to the tetrahedron centroid
        glm::vec3 center = (a + b + c + d) * 0.25f;

        auto emitOutward = [&](const glm::vec3& p0, const glm::vec3& p1, const glm::vec3& p2)
        {
            glm::vec3 n = glm::cross(p1 - p0, p2 - p0);
            if (glm::dot(n, p0 - center) < 0.0f)
                AddTriangle(p0, p2, p1, color);
            else
                AddTriangle(p0, p1, p2, color);
        };

        emitOutward(a, b, c);
        emitOutward(a, b, d);
        emitOutward(a, c, d);
        emitOutward(b, c, d);
    }

    void LitTriangleMesh::UploadIfDirty()
    {
        if (!m_bDirty || m_VBO == 0) return;

        glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(m_Vertices.size() * sizeof(LitVertex)),
                     m_Vertices.empty() ? nullptr : m_Vertices.data(),
                     GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        m_bDirty = false;
    }

    void LitTriangleMesh::Draw() const
    {
        if (m_VAO == 0 || m_Vertices.empty()) return;

        glBindVertexArray(m_VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_Vertices.size()));
        glBindVertexArray(0);
    }

    // ==================== UnlitPrimitiveMesh ====================

    UnlitPrimitiveMesh::~UnlitPrimitiveMesh()
    {
        Destroy();
    }

    void UnlitPrimitiveMesh::Initialize()
    {
        if (m_VAO != 0) return;

        glGenVertexArrays(1, &m_VAO);
        glGenBuffers(1, &m_VBO);

        glBindVertexArray(m_VAO);
        glBindBuffer(GL_ARRAY_BUFFER, m_VBO);

        // layout(location = 0) Position
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(UnlitVertex),
                              reinterpret_cast<void*>(offsetof(UnlitVertex, Position)));

        // layout(location = 1) Color
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(UnlitVertex),
                              reinterpret_cast<void*>(offsetof(UnlitVertex, Color)));

        glBindVertexArray(0);
    }

    void UnlitPrimitiveMesh::Destroy()
    {
        if (m_VBO != 0) { glDeleteBuffers(1, &m_VBO); m_VBO = 0; }
        if (m_VAO != 0) { glDeleteVertexArrays(1, &m_VAO); m_VAO = 0; }
        m_Vertices.clear();
        m_bDirty = false;
    }

    void UnlitPrimitiveMesh::Clear()
    {
        m_Vertices.clear();
        m_bDirty = true;
    }

    void UnlitPrimitiveMesh::AddPoint(const glm::vec3& pos, const glm::vec4& color)
    {
        m_Vertices.push_back({ pos, color });
        m_bDirty = true;
    }

    void UnlitPrimitiveMesh::AddLine(const glm::vec3& a, const glm::vec3& b, const glm::vec4& color)
    {
        m_Vertices.push_back({ a, color });
        m_Vertices.push_back({ b, color });
        m_bDirty = true;
    }

    void UnlitPrimitiveMesh::AddWireTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec4& color)
    {
        AddLine(a, b, color);
        AddLine(b, c, color);
        AddLine(c, a, color);
    }

    void UnlitPrimitiveMesh::AddWireTetrahedron(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d, const glm::vec4& color)
    {
        AddLine(a, b, color);
        AddLine(a, c, color);
        AddLine(a, d, color);
        AddLine(b, c, color);
        AddLine(b, d, color);
        AddLine(c, d, color);
    }

    void UnlitPrimitiveMesh::UploadIfDirty()
    {
        if (!m_bDirty || m_VBO == 0) return;

        glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(m_Vertices.size() * sizeof(UnlitVertex)),
                     m_Vertices.empty() ? nullptr : m_Vertices.data(),
                     GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        m_bDirty = false;
    }

    void UnlitPrimitiveMesh::DrawPoints() const
    {
        if (m_VAO == 0 || m_Vertices.empty()) return;

        glBindVertexArray(m_VAO);
        glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(m_Vertices.size()));
        glBindVertexArray(0);
    }

    void UnlitPrimitiveMesh::DrawLines() const
    {
        if (m_VAO == 0 || m_Vertices.empty()) return;

        glBindVertexArray(m_VAO);
        glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(m_Vertices.size()));
        glBindVertexArray(0);
    }
}