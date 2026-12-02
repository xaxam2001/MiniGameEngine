#pragma once

#include <vector>
#include <glm/glm.hpp>

namespace mge
{
    struct LitVertex
    {
        glm::vec3 Position;
        glm::vec3 Normal;
        glm::vec4 Color;
        glm::vec2 UV;
    };

    struct UnlitVertex
    {
        glm::vec3 Position;
        glm::vec4 Color;
    };

    class LitTriangleMesh
    {
        unsigned int m_VAO = 0;
        unsigned int m_VBO = 0;
        std::vector<LitVertex> m_Vertices;
        bool m_bDirty = false;

    public:
        ~LitTriangleMesh();

        void Initialize();
        void Destroy();

        void Clear();
        void AddTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec4& color);
        void AddTetrahedron(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d, const glm::vec4& color);

        void UploadIfDirty();
        void Draw() const;

        size_t VertexCount() const { return m_Vertices.size(); }
        bool Empty() const { return m_Vertices.empty(); }
    };

    class UnlitPrimitiveMesh
    {
        unsigned int m_VAO = 0;
        unsigned int m_VBO = 0;
        std::vector<UnlitVertex> m_Vertices;
        bool m_bDirty = false;

    public:
        ~UnlitPrimitiveMesh();

        void Initialize();
        void Destroy();

        void Clear();
        void AddPoint(const glm::vec3& pos, const glm::vec4& color);
        void AddLine(const glm::vec3& a, const glm::vec3& b, const glm::vec4& color);
        void AddWireTriangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec4& color);
        void AddWireTetrahedron(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d, const glm::vec4& color);

        void UploadIfDirty();
        void DrawPoints() const;
        void DrawLines() const;

        size_t VertexCount() const { return m_Vertices.size(); }
        bool Empty() const { return m_Vertices.empty(); }
    };
}