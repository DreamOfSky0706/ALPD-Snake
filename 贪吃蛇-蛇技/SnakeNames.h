#pragma once
#include "Common.h"
#include <string>
#include <vector>

namespace SnakeNames
{
    inline const wchar_t* shenChars[] =
    {
        L"沈", L"申", L"神", L"深", L"身", L"审", L"慎", L"伸", L"绅", L"甚"
    };

    inline const wchar_t* jianChars[] =
    {
        L"坚", L"建", L"剑", L"见", L"简", L"健", L"鉴", L"渐", L"间", L"监",
        L"尖", L"践", L"件", L"检", L"减", L"荐"
    };

    inline constexpr int SHEN_COUNT = 10;
    inline constexpr int JIAN_COUNT = 16;

    inline std::wstring Generate()
    {
        int si = RandInt(0, SHEN_COUNT - 1);
        int ji = RandInt(0, JIAN_COUNT - 1);
        return std::wstring(shenChars[si]) + jianChars[ji];
    }

    inline std::vector<std::wstring> GenerateUnique(int n)
    {
        std::vector<std::wstring> names;
        int maxAttempt = n * 20;
        for (int att = 0; att < maxAttempt && (int)names.size() < n; ++att)
        {
            std::wstring nm = Generate();
            bool dup = false;
            for (const auto& existing : names)
            {
                if (existing == nm)
                {
                    dup = true;
                    break;
                }
            }
            if (!dup)
            {
                names.push_back(nm);
            }
        }
        while ((int)names.size() < n)
        {
            names.push_back(L"审尖");
        }
        return names;
    }

    inline bool IsSpecial(const std::wstring& name)
    {
        return name == L"沈坚";
    }
}