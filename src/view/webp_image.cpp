#include "view/webp_image.hpp"

#include <webp/decode.h>

#include <algorithm>

namespace komono
{

std::optional<RgbaImage> decodeWebp(const std::string& data, int maxWidth, int maxHeight)
{
    const auto* bytes = reinterpret_cast<const uint8_t*>(data.data());

    WebPDecoderConfig config;
    if (!WebPInitDecoderConfig(&config) || WebPGetFeatures(bytes, data.size(), &config.input) != VP8_STATUS_OK)
        return std::nullopt;

    const double scale = std::min({1.0, static_cast<double>(maxWidth) / config.input.width,
                                   static_cast<double>(maxHeight) / config.input.height});
    RgbaImage image;
    image.width  = std::max(1, static_cast<int>(config.input.width * scale));
    image.height = std::max(1, static_cast<int>(config.input.height * scale));
    image.pixels.resize(static_cast<size_t>(image.width) * image.height * 4);

    config.options.use_scaling       = 1;
    config.options.scaled_width      = image.width;
    config.options.scaled_height     = image.height;
    config.output.colorspace         = MODE_RGBA;
    config.output.is_external_memory = 1;
    config.output.u.RGBA.rgba        = image.pixels.data();
    config.output.u.RGBA.stride      = image.width * 4;
    config.output.u.RGBA.size        = image.pixels.size();

    const VP8StatusCode status = WebPDecode(bytes, data.size(), &config);
    WebPFreeDecBuffer(&config.output);
    if (status != VP8_STATUS_OK)
        return std::nullopt;
    return image;
}

}  // namespace komono
