#include "handheld_detect.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace oda
{
namespace
{

bool contains_ci(const char *haystack, const char *needle)
{
    if (!haystack || !needle || !needle[0]) return false;
    const std::size_t nlen = std::strlen(needle);
    for (const char *p = haystack; *p; ++p) {
        std::size_t i = 0;
        for (; i < nlen && p[i]; ++i) {
            if (std::tolower(static_cast<unsigned char>(p[i])) !=
                std::tolower(static_cast<unsigned char>(needle[i]))) {
                break;
            }
        }
        if (i == nlen) return true;
    }
    return false;
}

#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
bool equals_ci(const char *a, const char *b)
{
    if (!a || !b) return false;
    while (*a && *b) {
        if (std::tolower(static_cast<unsigned char>(*a)) !=
            std::tolower(static_cast<unsigned char>(*b))) {
            return false;
        }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

bool env_is_true(const char *name)
{
    const char *v = std::getenv(name);
    if (!v || !v[0]) return false;
    return std::strcmp(v, "1") == 0 || equals_ci(v, "true");
}

bool env_is_set(const char *name)
{
    const char *v = std::getenv(name);
    return v != nullptr && v[0] != '\0';
}

#ifdef __linux__
void read_sysfs_line(const char *path, char *buf, std::size_t buf_size)
{
    buf[0] = '\0';
    std::FILE *f = std::fopen(path, "r");
    if (!f) return;
    if (std::fgets(buf, static_cast<int>(buf_size), f)) {
        std::size_t len = std::strlen(buf);
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
            buf[--len] = '\0';
    }
    std::fclose(f);
}
#endif

#ifdef _WIN32
void read_bios_reg_str(HKEY hkey, const char *value_name, char *buf, DWORD buf_size)
{
    DWORD type = 0;
    DWORD size = buf_size - 1;
    buf[0] = '\0';
    if (RegQueryValueExA(hkey, value_name, nullptr, &type, reinterpret_cast<LPBYTE>(buf), &size) ==
            ERROR_SUCCESS &&
        (type == REG_SZ || type == REG_EXPAND_SZ)) {
        buf[size] = '\0';
    } else {
        buf[0] = '\0';
    }
}
#endif

bool detect_handheld_hardware()
{
    static int cached = -1;
    if (cached >= 0) return cached != 0;

    cached = 0;

#ifdef __linux__
    {
        char vendor[128], product[128], board[128];
        read_sysfs_line("/sys/class/dmi/id/sys_vendor", vendor, sizeof(vendor));
        read_sysfs_line("/sys/class/dmi/id/product_name", product, sizeof(product));
        read_sysfs_line("/sys/class/dmi/id/board_name", board, sizeof(board));
        if (match_handheld_dmi(vendor, product, board)) cached = 1;
    }
#elif defined(_WIN32)
    {
        using PFN_RtlGetDeviceFamilyInfoEnum = void(WINAPI *)(ULONGLONG *, ULONG *, ULONG *);
        HMODULE ntdll = GetModuleHandleA("ntdll.dll");
        if (ntdll) {
            auto fn = reinterpret_cast<PFN_RtlGetDeviceFamilyInfoEnum>(
                GetProcAddress(ntdll, "RtlGetDeviceFamilyInfoEnum"));
            if (fn) {
                ULONG device_form = 0;
                fn(nullptr, nullptr, &device_form);
                if (device_form == 0x2E) { // DEVICEFORM_GAMING_HANDHELD
                    cached = 1;
                    return true;
                }
            }
        }
    }
    {
        HKEY hkey = nullptr;
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", 0, KEY_READ,
                          &hkey) == ERROR_SUCCESS) {
            char vendor[128], product[128], board[128];
            read_bios_reg_str(hkey, "SystemManufacturer", vendor, sizeof(vendor));
            read_bios_reg_str(hkey, "SystemProductName", product, sizeof(product));
            read_bios_reg_str(hkey, "BaseBoardProduct", board, sizeof(board));
            RegCloseKey(hkey);
            if (match_handheld_dmi(vendor, product, board)) cached = 1;
        }
    }
#endif

    return cached != 0;
}
#endif

} // namespace

bool match_handheld_dmi(const char *vendor, const char *product, const char *board)
{
    if (contains_ci(product, "Steam Deck")) return true;
    if (contains_ci(vendor, "Valve") &&
        (contains_ci(product, "Jupiter") || contains_ci(product, "Galileo") ||
         contains_ci(board, "Jupiter") || contains_ci(board, "Galileo"))) {
        return true;
    }
    if (contains_ci(product, "ROG Ally") || contains_ci(product, "ROG Xbox Ally")) return true;
    if (contains_ci(product, "Legion Go")) return true;
    if (contains_ci(product, "Claw ") ||
        ((contains_ci(vendor, "Micro-Star") || contains_ci(vendor, "MSI")) &&
         contains_ci(product, "Claw"))) {
        return true;
    }
    if (contains_ci(vendor, "AYANEO") || contains_ci(product, "AYANEO") ||
        contains_ci(product, "AYA NEO")) {
        return true;
    }
    if (contains_ci(product, "GPD WIN") ||
        (contains_ci(vendor, "GPD") && contains_ci(product, "WIN"))) {
        return true;
    }
    if (contains_ci(product, "ONEXPLAYER") || contains_ci(vendor, "ONE-NETBOOK")) return true;
    if (contains_ci(vendor, "AOKZOE") || contains_ci(product, "AOKZOE")) return true;
    if (contains_ci(product, "ZOTAC GAMING ZONE") ||
        (contains_ci(vendor, "ZOTAC") && contains_ci(product, "ZONE"))) {
        return true;
    }
    if (contains_ci(product, "OrangePi NEO") || contains_ci(product, "Orange Pi NEO")) return true;
    return false;
}

bool is_handheld()
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    return true;
#else
    // Session environment variables cover SteamOS, Bazzite, ChimeraOS, and
    // Steam Big Picture / Gaming Mode on any handheld PC.
    if (env_is_true("SteamDeck") || env_is_true("SteamGamepadUI") ||
        env_is_true("SteamTenfoot") || env_is_set("GAMESCOPE_WAYLAND_DISPLAY")) {
        return true;
    }
    return detect_handheld_hardware();
#endif
}

} // namespace oda
