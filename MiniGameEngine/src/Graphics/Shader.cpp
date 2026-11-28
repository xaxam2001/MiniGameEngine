#include "MiniGameEngine/Graphics/Shader.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

#include <GL/glew.h>
#include <glm/gtc/type_ptr.hpp>

namespace mge
{
    Shader::~Shader()
    {
        Destroy();
    }

    bool Shader::ReadFileWithFallback(const std::string& path, std::string& outSource)
    {
        const std::vector<std::string> candidates = {
            path,
            "../" + path,
            "../../" + path,
            "../../../" + path
        };

        for (const auto& candidate : candidates)
        {
            std::ifstream file(candidate, std::ios::in);
            if (file.is_open())
            {
                std::stringstream ss;
                ss << file.rdbuf();
                outSource = ss.str();
                return true;
            }
        }

        std::cerr << "[Shader] Failed to locate shader file: " << path << "\n";
        return false;
    }

    unsigned int Shader::CompileStage(unsigned int type, const std::string& source, const std::string& label)
    {
        unsigned int id = glCreateShader(type);
        const char* src = source.c_str();
        glShaderSource(id, 1, &src, nullptr);
        glCompileShader(id);

        int success = 0;
        glGetShaderiv(id, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            int logLen = 0;
            glGetShaderiv(id, GL_INFO_LOG_LENGTH, &logLen);
            std::string log(static_cast<size_t>(logLen), '\0');
            glGetShaderInfoLog(id, logLen, nullptr,  &log[0]);
            std::cerr << "[Shader] Compilation failed (" << label << "):\n" << log << "\n";
            glDeleteShader(id);
            return 0;
        }
        return id;
    }

    bool Shader::LoadFromFiles(const std::string& vertexPath, const std::string& fragmentPath)
    {
        Destroy();

        std::string vertSrc, fragSrc;
        if (!ReadFileWithFallback(vertexPath, vertSrc)) return false;
        if (!ReadFileWithFallback(fragmentPath, fragSrc)) return false;

        unsigned int vs = CompileStage(GL_VERTEX_SHADER, vertSrc, vertexPath);
        unsigned int fs = CompileStage(GL_FRAGMENT_SHADER, fragSrc, fragmentPath);
        if (!vs || !fs)
        {
            if (vs) glDeleteShader(vs);
            if (fs) glDeleteShader(fs);
            return false;
        }

        m_ProgramID = glCreateProgram();
        glAttachShader(m_ProgramID, vs);
        glAttachShader(m_ProgramID, fs);
        glLinkProgram(m_ProgramID);

        int success = 0;
        glGetProgramiv(m_ProgramID, GL_LINK_STATUS, &success);
        if (!success)
        {
            int logLen = 0;
            glGetProgramiv(m_ProgramID, GL_INFO_LOG_LENGTH, &logLen);
            std::string log(static_cast<size_t>(logLen), '\0');
            glGetProgramInfoLog(m_ProgramID, logLen, nullptr,  &log[0]);
            std::cerr << "[Shader] Link failed:\n" << log << "\n";
            glDeleteProgram(m_ProgramID);
            m_ProgramID = 0;
        }

        glDeleteShader(vs);
        glDeleteShader(fs);
        return m_ProgramID != 0;
    }

    void Shader::Destroy()
    {
        if (m_ProgramID != 0)
        {
            glDeleteProgram(m_ProgramID);
            m_ProgramID = 0;
        }
    }

    void Shader::Bind() const
    {
        glUseProgram(m_ProgramID);
    }

    void Shader::Unbind()
    {
        glUseProgram(0);
    }

    void Shader::SetMat4(const std::string& name, const glm::mat4& value) const
    {
        int loc = glGetUniformLocation(m_ProgramID, name.c_str());
        if (loc != -1) glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(value));
    }

    void Shader::SetVec3(const std::string& name, const glm::vec3& value) const
    {
        int loc = glGetUniformLocation(m_ProgramID, name.c_str());
        if (loc != -1) glUniform3fv(loc, 1, glm::value_ptr(value));
    }

    void Shader::SetVec4(const std::string& name, const glm::vec4& value) const
    {
        int loc = glGetUniformLocation(m_ProgramID, name.c_str());
        if (loc != -1) glUniform4fv(loc, 1, glm::value_ptr(value));
    }

    void Shader::SetFloat(const std::string& name, float value) const
    {
        int loc = glGetUniformLocation(m_ProgramID, name.c_str());
        if (loc != -1) glUniform1f(loc, value);
    }

    void Shader::SetInt(const std::string& name, int value) const
    {
        int loc = glGetUniformLocation(m_ProgramID, name.c_str());
        if (loc != -1) glUniform1i(loc, value);
    }
}