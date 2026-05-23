#pragma once
#include "MathUtils.h"

enum class Mode2D
{
    Standard,
    Storm,
    Beacon,
    Portal,
    Fog,
    Gravity
};

enum class Mode3D
{
    Standard,
    Rings,
    Portal
};

enum class SkinPattern
{
    Solid,
    Striped,
    Gradient,
    Spotted,
    Zigzag,
    Count
};

struct SkinDef
{
    COLORREF primary;
    COLORREF secondary;
    SkinPattern pattern;
};

inline const std::vector<COLORREF>& ColorPalette()
{
    static const std::vector<COLORREF> pal = {
        RGB(255,80,80),   RGB(255,150,60),  RGB(255,215,70),
        RGB(120,230,90),  RGB(70,215,175),  RGB(80,175,255),
        RGB(115,115,255), RGB(180,100,255), RGB(255,110,195),
        RGB(255,255,255), RGB(155,165,180), RGB(45,50,62)
    };
    return pal;
}

inline int PaletteSize()
{
    return (int)ColorPalette().size();
}

inline const wchar_t* PatternName(SkinPattern p)
{
    switch (p)
    {
    case SkinPattern::Solid:
        return L"纯色";
    case SkinPattern::Striped:
        return L"条纹";
    case SkinPattern::Gradient:
        return L"渐变";
    case SkinPattern::Spotted:
        return L"斑点";
    case SkinPattern::Zigzag:
        return L"锯齿";
    default:
        return L"?";
    }
}

inline SkinDef BuildSkin(int patIdx, int priIdx, int secIdx)
{
    auto& pal = ColorPalette();
    return {
        pal[clampv(priIdx, 0, PaletteSize() - 1)],
        pal[clampv(secIdx, 0, PaletteSize() - 1)],
        static_cast<SkinPattern>(clampv(patIdx, 0, 4))
    };
}

inline COLORREF SkinColor(const SkinDef& sk, int seg, int total)
{
    double t = total <= 1 ? 0.0 : (double)seg / (double)(total - 1);
    switch (sk.pattern)
    {
    case SkinPattern::Striped:
        return (seg % 6 < 3) ? sk.primary : sk.secondary;
    case SkinPattern::Gradient:
        return BlendColor(sk.primary, sk.secondary, t);
    case SkinPattern::Spotted:
        return (seg % 5 == 0) ? sk.secondary : sk.primary;
    case SkinPattern::Zigzag:
        return (seg % 2 == 0) ? sk.primary : sk.secondary;
    default:
        return BlendColor(sk.primary, sk.secondary, t * 0.7);
    }
}

inline SkinDef RandomSkin()
{
    auto& pal = ColorPalette();
    int a = RandInt(0, PaletteSize() - 1);
    int b = RandInt(0, PaletteSize() - 1);
    while (b == a && PaletteSize() > 1)
    {
        b = RandInt(0, PaletteSize() - 1);
    }
    return { pal[a], pal[b], static_cast<SkinPattern>(RandInt(0, 4)) };
}

inline COLORREF PortalColor(int idx)
{
    static const COLORREF c[] = {
        RGB(100,160,255), RGB(255,130,80), RGB(120,230,170),
        RGB(230,130,230), RGB(255,210,80)
    };
    return c[idx % 5];
}

inline std::wstring ModeName2D(Mode2D m)
{
    switch (m)
    {
    case Mode2D::Standard:
        return L"标准";
    case Mode2D::Storm:
        return L"缩圈";
    case Mode2D::Beacon:
        return L"据点";
    case Mode2D::Portal:
        return L"传送门";
    case Mode2D::Fog:
        return L"迷雾";
    case Mode2D::Gravity:
        return L"引力";
    default:
        return L"?";
    }
}

inline std::wstring ModeName3D(Mode3D m)
{
    switch (m)
    {
    case Mode3D::Standard:
        return L"标准";
    case Mode3D::Rings:
        return L"环门";
    case Mode3D::Portal:
        return L"传送门";
    default:
        return L"?";
    }
}

inline std::wstring ModeDesc2D(Mode2D m)
{
    switch (m)
    {
    case Mode2D::Standard:
        return L"自由混战，活到最后\n鼠标转向，左键冲刺（消耗体长）";
    case Mode2D::Storm:
        return L"安全圈会分阶段缩小\n在圈外会持续扣分";
    case Mode2D::Beacon:
        return L"限时3分钟，结束时总分最高者获胜\n处于据点范围内可持续得分\n击杀对手有额外奖励分";
    case Mode2D::Portal:
        return L"场上存在多对传送门\n善用传送门进行攻击或撤退";
    case Mode2D::Fog:
        return L"视野有限，分数越高视野越小\n小地图不显示其他蛇的位置\n同时存在缩圈机制，但缩圈速度较慢";
    case Mode2D::Gravity:
        return L"场上存在引力井，会持续吸引蛇\n触碰中心立即死亡，但周围有大量食物";
    default:
        return L"";
    }
}

inline std::wstring ModeDesc3D(Mode3D m)
{
    switch (m)
    {
    case Mode3D::Standard:
        return L"三维空间混战\nWASD移动，鼠标控制视角\nV键切换第一/第三人称";
    case Mode3D::Rings:
        return L"穿过环门可得分并短暂加速\n环门被触碰后会随机刷新";
    case Mode3D::Portal:
        return L"场上存在多对传送门\n善用传送门进行攻击或撤退";
    default:
        return L"";
    }
}
