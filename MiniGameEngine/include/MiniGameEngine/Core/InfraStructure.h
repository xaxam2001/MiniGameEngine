#pragma once

#include <string>

namespace mge
{
    class InfraStructure
    {
    public:
        virtual ~InfraStructure() = default;

#ifdef _DEBUG
        std::string m_DebugName;
        const std::string& DebugName() const { return m_DebugName; }
#endif

        virtual bool Initialize() = 0;
        virtual void DeInitialize() = 0;
    };
}