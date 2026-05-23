#pragma once
#include "Common.h"
#include <cstdint>
#include <cstring>
#include <vector>

enum : uint8_t
{
    NET_READY = 0x01,
    NET_UNREADY = 0x02,
    NET_MODE_SEL = 0x03,
    NET_INPUT = 0x10,
    NET_STATE = 0x20,
    NET_PLAYER_LIST = 0xF0
};

#pragma pack(push, 1)
struct NetModeSelection
{
    uint8_t type{ NET_MODE_SEL };
    uint8_t dim{};
    uint8_t modeIdx{};
    uint8_t diffOrExtra{};
};

struct NetInput2D
{
    uint8_t type{ NET_INPUT };
    float dirX{};
    float dirY{};
    uint8_t boosting{};
};

struct NetInput3D
{
    uint8_t type{ NET_INPUT };
    float wishX{};
    float wishY{};
    float wishZ{};
    uint8_t boosting{};
};

struct NetInputClassic
{
    uint8_t type{ NET_INPUT };
    int8_t dx{};
    int8_t dy{};
};
#pragma pack(pop)

class BinWriter
{
    std::vector<char> buf_;
public:
    void putU8(uint8_t v)
    {
        buf_.push_back((char)v);
    }
    void putU16(uint16_t v)
    {
        buf_.push_back((char)(v & 0xFF));
        buf_.push_back((char)((v >> 8) & 0xFF));
    }
    void putI16(int16_t v)
    {
        putU16((uint16_t)v);
    }
    void putF(float v)
    {
        const char* p = (const char*)&v;
        for (int i = 0; i < 4; ++i)
        {
            buf_.push_back(p[i]);
        }
    }
    void write(const char* src, int count)
    {
        for (int i = 0; i < count; ++i)
        {
            buf_.push_back(src[i]);
        }
    }
    const char* data() const
    {
        return buf_.data();
    }
    uint32_t size() const
    {
        return (uint32_t)buf_.size();
    }
};

class BinReader
{
    const char* data_;
    uint32_t len_;
    uint32_t pos_{};
public:
    BinReader(const char* d, uint32_t l) : data_(d), len_(l)
    {
    }
    uint8_t getU8()
    {
        return pos_ < len_ ? (uint8_t)data_[pos_++] : 0;
    }
    uint16_t getU16()
    {
        uint8_t lo = getU8();
        uint8_t hi = getU8();
        return (uint16_t)(lo | (hi << 8));
    }
    int16_t getI16()
    {
        return (int16_t)getU16();
    }
    float getF()
    {
        float v = 0;
        if (pos_ + 4 <= len_)
        {
            memcpy(&v, data_ + pos_, 4);
            pos_ += 4;
        }
        return v;
    }
    void read(char* dst, int count)
    {
        for (int i = 0; i < count && pos_ < len_; ++i)
        {
            dst[i] = data_[pos_++];
        }
    }
    bool eof() const
    {
        return pos_ >= len_;
    }
};