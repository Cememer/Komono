#pragma once

#include <string>

#include "api/konomitv_client.hpp"

namespace komono
{

// API の失敗の理由を、画面に出す文言にする
std::string apiErrorText(const api::ApiError& error);

}  // namespace komono
