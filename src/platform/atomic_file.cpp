#include "platform/atomic_file.hpp"

#include <borealis/core/logger.hpp>

#include <cstdio>
#include <fstream>

#include "platform/platform.hpp"

namespace komono::platform
{

bool replaceFile(const std::string& path, const std::string& text)
{
    ensureDataDir();

    const std::string tmpPath = path + ".tmp";
    {
        std::ofstream file(tmpPath, std::ios::trunc);
        file << text;
        file.flush();
        if (!file)
        {
            brls::Logger::error("failed to write {}", tmpPath);
            return false;
        }
    }

    // Switch の SD カード (FAT) では既存のファイルへ rename できないため、先に消す
    std::remove(path.c_str());
    if (std::rename(tmpPath.c_str(), path.c_str()) != 0)
    {
        brls::Logger::error("failed to rename {} to {}", tmpPath, path);
        return false;
    }
    return true;
}

}  // namespace komono::platform
