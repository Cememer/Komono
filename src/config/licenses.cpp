#include "config/licenses.hpp"

#include <borealis/core/assets.hpp>
#include <borealis/core/logger.hpp>

#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>

namespace komono
{

namespace
{

using nlohmann::json;

const std::string LICENSES_DIR = BRLS_ASSET("licenses/");

}  // namespace

std::vector<License> loadLicenses()
{
    const std::string path = LICENSES_DIR + "index.json";
    std::vector<License> licenses;
    try
    {
        std::ifstream file(path);
        for (const json& item : json::parse(file))
            licenses.push_back({item.at("name").get<std::string>(), item.at("license").get<std::string>(),
                                item.at("file").get<std::string>()});
    }
    catch (const json::exception& e)
    {
        brls::Logger::warning("licenses: failed to read {}: {}", path, e.what());
        licenses.clear();
    }
    return licenses;
}

std::string loadLicenseText(const License& license)
{
    const std::string path = LICENSES_DIR + license.file;
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        brls::Logger::warning("licenses: failed to open {}", path);
        return {};
    }
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

}  // namespace komono
