#include "SaveData.h"
#include <cstdio>

static const wchar_t* SAVE_FILE = L"snake_arena_save.dat";

void SaveData::load()
{
    FILE* f = nullptr;
    _wfopen_s(&f, SAVE_FILE, L"rb");
    if (!f)
    {
        return;
    }
    fread(this, sizeof(SaveData), 1, f);
    fclose(f);
}

void SaveData::save() const
{
    FILE* f = nullptr;
    _wfopen_s(&f, SAVE_FILE, L"wb");
    if (!f)
    {
        return;
    }
    fwrite(this, sizeof(SaveData), 1, f);
    fclose(f);
}