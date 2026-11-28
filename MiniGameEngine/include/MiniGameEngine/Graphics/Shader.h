#pragma once

#include <string>
#include <glm/glm.hpp>

namespace mge
{
    class Shader
    {
        unsigned int m_ProgramID = 0;

        static bool ReadFileWithFallback(const std::string& path, std::string& outSource);
        static unsigned int CompileStage(unsigned int type, const std::string& source, const std::string& label);

    public:
        Shader() = default;
        ~Shader();

        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;

        bool LoadFromFiles(const std::string& vertexPath, const std::string& fragmentPath);
        void Destroy();

        void Bind() const;
        static void Unbind();

        bool IsValid() const { return m_ProgramID != 0; }

        void SetMat4(const std::string& name, const glm::mat4& value) const;
        void SetVec3(const std::string& name, const glm::vec3& value) const;
        void SetVec4(const std::string& name, const glm::vec4& value) const;
        void SetFloat(const std::string& name, float value) const;
        void SetInt(const std::string& name, int value) const;
    };
}