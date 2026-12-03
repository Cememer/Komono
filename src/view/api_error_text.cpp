#include "view/api_error_text.hpp"

#include <borealis/core/i18n.hpp>

namespace komono
{

std::string apiErrorText(const api::ApiError& error)
{
    switch (error.kind)
    {
        case api::ApiErrorKind::Network:
            return brls::getStr("komono/api_error/network");
        case api::ApiErrorKind::Http:
            return brls::getStr("komono/api_error/http", error.httpStatus);
        case api::ApiErrorKind::Parse:
            return brls::getStr("komono/api_error/parse");
    }
    return {};
}

std::string apiErrorTextWithDetail(const api::ApiError& error)
{
    const std::string text = apiErrorText(error);
    if (error.detail.empty() || error.kind == api::ApiErrorKind::Http)
        return text;
    return text + "\n" + error.detail;
}

}  // namespace komono
