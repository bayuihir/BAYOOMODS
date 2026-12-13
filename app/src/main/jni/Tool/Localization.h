#pragma once

struct AppSettings
{
    int language = 0; // 0 Indonesian, 1 English, 2 Vietnamese
};

extern AppSettings g_Settings;
const char *TR(const char *key);
