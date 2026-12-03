#include "api/datetime.hpp"

#include <cstdio>

namespace komono::api
{

namespace
{

// 1970-01-01 からの日数 (グレゴリオ暦)。H. Hinnant の days_from_civil による
long long daysFromCivil(int y, int m, int d)
{
    y -= m <= 2;
    const int era      = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return static_cast<long long>(era) * 146097 + static_cast<long long>(doe) - 719468;
}

}  // namespace

bool parseIsoDateTime(const std::string& text, std::time_t& unixTime, int& utcOffsetMinutes)
{
    int year, month, day, hour, minute, second;
    int consumed = 0;
    if (std::sscanf(text.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d%n", &year, &month, &day, &hour, &minute, &second,
                    &consumed) != 6)
        return false;
    if (month < 1 || month > 12 || day < 1 || day > 31 || hour > 23 || minute > 59 || second > 60)
        return false;

    // 秒の小数は読み飛ばす
    size_t pos = static_cast<size_t>(consumed);
    if (pos < text.size() && text[pos] == '.')
    {
        pos++;
        while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9')
            pos++;
    }

    int offset = 0;
    if (pos < text.size())
    {
        const char sign = text[pos];
        if (sign == 'Z' || sign == 'z')
        {
            offset = 0;
        }
        else if (sign == '+' || sign == '-')
        {
            int offsetHour, offsetMinute;
            if (std::sscanf(text.c_str() + pos + 1, "%2d:%2d", &offsetHour, &offsetMinute) != 2)
                return false;
            offset = (offsetHour * 60 + offsetMinute) * (sign == '-' ? -1 : 1);
        }
        else
        {
            return false;
        }
    }

    const long long localSeconds =
        daysFromCivil(year, month, day) * 86400LL + hour * 3600LL + minute * 60LL + second;
    unixTime         = static_cast<std::time_t>(localSeconds - offset * 60LL);
    utcOffsetMinutes = offset;
    return true;
}

}  // namespace komono::api
