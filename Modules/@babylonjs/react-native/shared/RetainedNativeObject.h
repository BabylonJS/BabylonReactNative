#pragma once

#include <memory>
#include <utility>
#include <vector>

namespace BabylonNative
{
    class RetainedNativeObject
    {
    public:
        void Update(std::shared_ptr<void> object)
        {
            if (m_current.get() != object.get())
            {
                if (m_current)
                {
                    m_retired.push_back(m_current);
                }
                m_current = std::move(object);
            }
        }

        void ReleaseRetired()
        {
            m_retired.clear();
        }

    private:
        std::shared_ptr<void> m_current{};
        std::vector<std::shared_ptr<void>> m_retired{};
    };
}
