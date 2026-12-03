#pragma once

#include <ctime>
#include <string>

namespace komono::api
{

// "2024-01-01T14:00:00+09:00" のような ISO 8601 の日時を読む。
// 秒の小数と末尾の Z も受け付ける。UTC との差の無い日時は UTC とみなす。
// 読めなければ false を返す
bool parseIsoDateTime(const std::string& text, std::time_t& unixTime, int& utcOffsetMinutes);

}  // namespace komono::api
