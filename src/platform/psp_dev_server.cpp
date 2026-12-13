#include "psp_dev_server.h"

#if defined(__PSP__) && defined(ODA_PSP_DEV_SERVER)

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pspdebug.h>
#include <pspiofilemgr.h>
#include <pspkernel.h>
#include <psploadexec.h>
#include <psploadexec_kernel.h>
#include <pspnet.h>
#include <pspnet_apctl.h>
#include <pspnet_inet.h>
#include <psppower.h>
#include <psputility_netmodules.h>
#include <psputility_netparam.h>
#include <systemctrl.h>
#include <sys/select.h>
#include <sys/socket.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <SDL.h>

namespace oda::psp_dev
{

namespace
{

constexpr int kListenPort = 9999;
constexpr std::size_t kLogCapacity = 65536;
constexpr std::size_t kMaxUploadSize = 32 * 1024 * 1024;
constexpr std::size_t kChunkSize = 16384;

SceUID g_logSema = -1;
char g_logBuf[kLogCapacity];
std::size_t g_logHead = 0; // next write position
std::size_t g_logSize = 0; // valid bytes (<= kLogCapacity)

char g_ebootPath[512] = "ms0:/PSP/GAME/open-desktop-adventures/EBOOT.PBP";
char g_ebootDir[512] = "ms0:/PSP/GAME/open-desktop-adventures";
char g_ipAddr[32] = "0.0.0.0";
SceUInt64 g_startUsec = 0;
volatile bool g_started = false;

void append_log_locked(const char *data, std::size_t len)
{
    if (!data || len == 0) return;
    if (len >= kLogCapacity) {
        data += (len - kLogCapacity);
        len = kLogCapacity;
        std::memcpy(g_logBuf, data, len);
        g_logHead = 0;
        g_logSize = kLogCapacity;
        return;
    }
    const std::size_t first = std::min(len, kLogCapacity - g_logHead);
    std::memcpy(g_logBuf + g_logHead, data, first);
    if (len > first) std::memcpy(g_logBuf, data + first, len - first);
    g_logHead = (g_logHead + len) % kLogCapacity;
    g_logSize = std::min(kLogCapacity, g_logSize + len);
}

std::string snapshot_logs()
{
    std::string out;
    if (g_logSema >= 0) sceKernelWaitSema(g_logSema, 1, nullptr);
    out.resize(g_logSize);
    if (g_logSize > 0) {
        const std::size_t start = (g_logHead + kLogCapacity - g_logSize) % kLogCapacity;
        const std::size_t first = std::min(g_logSize, kLogCapacity - start);
        std::memcpy(&out[0], g_logBuf + start, first);
        if (g_logSize > first) std::memcpy(&out[first], g_logBuf, g_logSize - first);
    }
    if (g_logSema >= 0) sceKernelSignalSema(g_logSema, 1);
    return out;
}

void clear_logs()
{
    if (g_logSema >= 0) sceKernelWaitSema(g_logSema, 1, nullptr);
    g_logHead = 0;
    g_logSize = 0;
    if (g_logSema >= 0) sceKernelSignalSema(g_logSema, 1);
}

bool send_all(int sock, const void *buf, std::size_t len)
{
    const auto *p = static_cast<const char *>(buf);
    std::size_t sent = 0;
    while (sent < len) {
        const int n = static_cast<int>(sceNetInetSend(sock, p + sent, len - sent, 0));
        if (n <= 0) return false;
        sent += static_cast<std::size_t>(n);
    }
    return true;
}

bool send_str(int sock, const std::string &s) { return send_all(sock, s.data(), s.size()); }

bool recv_line(int sock, std::string &line, std::size_t maxLen = 1024)
{
    line.clear();
    char ch = 0;
    while (line.size() < maxLen) {
        const int n = static_cast<int>(sceNetInetRecv(sock, &ch, 1, 0));
        if (n <= 0) return !line.empty();
        if (ch == '\n') return true;
        if (ch != '\r') line.push_back(ch);
    }
    return true;
}

bool receive_file(int sock, const std::string &targetPath, std::size_t expectedSize,
                  std::string &errOut)
{
    if (expectedSize == 0 || expectedSize > kMaxUploadSize) {
        errOut = "invalid size";
        return false;
    }
    const std::string tmpPath = targetPath + ".tmp";
    SceUID fd = sceIoOpen(tmpPath.c_str(), PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (fd < 0) {
        char msg[128];
        std::snprintf(msg, sizeof(msg), "sceIoOpen(%s) failed: 0x%08x", tmpPath.c_str(),
                      static_cast<unsigned>(fd));
        errOut = msg;
        return false;
    }

    if (!send_str(sock, "READY\n")) {
        sceIoClose(fd);
        sceIoRemove(tmpPath.c_str());
        errOut = "client disconnected before upload";
        return false;
    }

    static char chunk[kChunkSize];
    std::size_t remaining = expectedSize;
    std::size_t sinceTick = 0;
    while (remaining > 0) {
        const std::size_t want = remaining < kChunkSize ? remaining : kChunkSize;
        const int got = static_cast<int>(sceNetInetRecv(sock, chunk, want, 0));
        if (got <= 0) {
            sceIoClose(fd);
            sceIoRemove(tmpPath.c_str());
            errOut = "recv truncated";
            return false;
        }
        const int written = sceIoWrite(fd, chunk, got);
        if (written != got) {
            sceIoClose(fd);
            sceIoRemove(tmpPath.c_str());
            errOut = "sceIoWrite short write";
            return false;
        }
        remaining -= static_cast<std::size_t>(got);
        sinceTick += static_cast<std::size_t>(got);
        if (sinceTick >= 256 * 1024) {
            scePowerTick(PSP_POWER_TICK_ALL);
            sinceTick = 0;
        }
    }
    sceIoClose(fd);

    sceIoRemove(targetPath.c_str());
    const int rc = sceIoRename(tmpPath.c_str(), targetPath.c_str());
    if (rc < 0) {
        char msg[128];
        std::snprintf(msg, sizeof(msg), "sceIoRename failed: 0x%08x", static_cast<unsigned>(rc));
        errOut = msg;
        return false;
    }
    return true;
}

bool safe_relpath(const std::string &rel)
{
    if (rel.empty() || rel[0] == '/' || rel[0] == '\\') return false;
    if (rel.find("..") != std::string::npos) return false;
    if (rel.find(':') != std::string::npos) return false;
    return true;
}

void write_ip_file()
{
    std::string path = std::string(g_ebootDir) + "/dev_ip.txt";
    SceUID fd = sceIoOpen(path.c_str(), PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (fd >= 0) {
        char buf[128];
        const int n =
            std::snprintf(buf, sizeof(buf), "%s:%d\n%s\n", g_ipAddr, kListenPort, g_ebootPath);
        if (n > 0) sceIoWrite(fd, buf, n);
        sceIoClose(fd);
    }
}

void teardown_net()
{
    sceNetApctlDisconnect();
    sceKernelDelayThread(100 * 1000);
    sceNetApctlTerm();
    sceNetInetTerm();
    sceNetTerm();
    sceUtilityUnloadNetModule(PSP_NET_MODULE_INET);
    sceUtilityUnloadNetModule(PSP_NET_MODULE_COMMON);
}

void restart_self()
{
    log("[psp_dev] restarting %s\n", g_ebootPath);
    teardown_net();
    sceKernelDelayThread(100 * 1000);
    struct SceKernelLoadExecVSHParam param {
    };
    param.size = sizeof(param);
    param.args = static_cast<SceSize>(std::strlen(g_ebootPath) + 1);
    param.argp = g_ebootPath;
    param.key = "game";
    if (std::strncmp(g_ebootPath, "ef0:", 4) == 0)
        sctrlKernelLoadExecVSHEf2(g_ebootPath, &param);
    else
        sctrlKernelLoadExecVSHMs2(g_ebootPath, &param);
    sceKernelExitGame();
}

bool connect_wifi()
{
    int firstValid = -1;
    for (int i = 1; i <= 10; ++i) {
        if (sceUtilityCheckNetParam(i) == 0) {
            firstValid = i;
            break;
        }
    }
    if (firstValid < 0) {
        log("[psp_dev] no saved Wi-Fi profile found (1..10)\n");
        return false;
    }

    for (int i = firstValid; i <= 10; ++i) {
        if (sceUtilityCheckNetParam(i) != 0) continue;
        log("[psp_dev] connecting Wi-Fi profile %d...\n", i);
        const int err = sceNetApctlConnect(i);
        if (err < 0) {
            log("[psp_dev] sceNetApctlConnect(%d) failed: 0x%08x\n", i, static_cast<unsigned>(err));
            continue;
        }
        int lastState = -1;
        for (int tries = 0; tries < 75; ++tries) { // 15 seconds
            int state = 0;
            if (sceNetApctlGetState(&state) < 0) break;
            if (state != lastState) {
                lastState = state;
                log("[psp_dev] apctl state=%d\n", state);
            }
            if (state == PSP_NET_APCTL_STATE_GOT_IP) {
                SceNetApctlInfo info{};
                if (sceNetApctlGetInfo(PSP_NET_APCTL_INFO_IP, &info) == 0) {
                    std::snprintf(g_ipAddr, sizeof(g_ipAddr), "%s", info.ip);
                }
                log("[psp_dev] Wi-Fi connected: %s:%d\n", g_ipAddr, kListenPort);
                write_ip_file();
                return true;
            }
            if (state == PSP_NET_APCTL_STATE_DISCONNECTED && tries > 5) break;
            sceKernelDelayThread(200 * 1000);
        }
        sceNetApctlDisconnect();
        sceKernelDelayThread(300 * 1000);
    }
    return false;
}

bool handle_client(int client, int listenSock)
{
    std::string line;
    while (recv_line(client, line)) {
        if (line.empty()) continue;
        if (line == "PING") {
            char resp[640];
            std::snprintf(resp, sizeof(resp), "OK PONG ip=%s eboot=%s\n", g_ipAddr, g_ebootPath);
            if (!send_str(client, resp)) break;
        } else if (line == "STAT") {
            const SceSize freeMem = sceKernelTotalFreeMemSize();
            const SceSize maxMem = sceKernelMaxFreeMemSize();
            const unsigned long upMs =
                static_cast<unsigned long>((sceKernelGetSystemTimeWide() - g_startUsec) / 1000ULL);
            char resp[700];
            std::snprintf(resp, sizeof(resp), "OK free=%u max=%u up_ms=%lu ip=%s eboot=%s\n",
                          static_cast<unsigned>(freeMem), static_cast<unsigned>(maxMem), upMs,
                          g_ipAddr, g_ebootPath);
            if (!send_str(client, resp)) break;
        } else if (line == "LOGS") {
            const std::string data = snapshot_logs();
            char hdr[64];
            std::snprintf(hdr, sizeof(hdr), "OK %u\n", static_cast<unsigned>(data.size()));
            if (!send_str(client, hdr)) break;
            if (!data.empty() && !send_all(client, data.data(), data.size())) break;
        } else if (line == "CLEAR") {
            clear_logs();
            if (!send_str(client, "OK\n")) break;
        } else if (line.compare(0, 4, "KEY ") == 0) {
            const std::string k = line.substr(4);
            SDL_Keycode sym = SDLK_UNKNOWN;
            if (k == "left")
                sym = SDLK_LEFT;
            else if (k == "right")
                sym = SDLK_RIGHT;
            else if (k == "up")
                sym = SDLK_UP;
            else if (k == "down")
                sym = SDLK_DOWN;
            else if (k == "enter")
                sym = SDLK_RETURN;
            else if (k == "space")
                sym = SDLK_SPACE;
            else if (k == "esc")
                sym = SDLK_ESCAPE;
            if (sym == SDLK_UNKNOWN) {
                if (!send_str(client, "ERR unknown key\n")) break;
            } else {
                SDL_Event ev{};
                ev.type = SDL_KEYDOWN;
                ev.key.state = SDL_PRESSED;
                ev.key.keysym.sym = sym;
                SDL_PushEvent(&ev);
                sceKernelDelayThread(50 * 1000);
                ev.type = SDL_KEYUP;
                ev.key.state = SDL_RELEASED;
                SDL_PushEvent(&ev);
                if (!send_str(client, "OK\n")) break;
            }
        } else if (line.compare(0, 5, "PUSH ") == 0) {
            const std::size_t sz =
                static_cast<std::size_t>(std::strtoul(line.c_str() + 5, nullptr, 10));
            log("[psp_dev] receiving EBOOT.PBP (%u bytes)...\n", static_cast<unsigned>(sz));
            std::string err;
            if (receive_file(client, g_ebootPath, sz, err)) {
                log("[psp_dev] wrote EBOOT.PBP (%u bytes)\n", static_cast<unsigned>(sz));
                char resp[64];
                std::snprintf(resp, sizeof(resp), "OK WRITTEN %u\n", static_cast<unsigned>(sz));
                if (!send_str(client, resp)) break;
            } else {
                log("[psp_dev] PUSH failed: %s\n", err.c_str());
                if (!send_str(client, "ERR " + err + "\n")) break;
            }
        } else if (line.compare(0, 4, "PUT ") == 0) {
            const std::size_t sp = line.find(' ', 4);
            if (sp == std::string::npos) {
                if (!send_str(client, "ERR usage: PUT <relpath> <size>\n")) break;
                continue;
            }
            const std::string rel = line.substr(4, sp - 4);
            const std::size_t sz =
                static_cast<std::size_t>(std::strtoul(line.c_str() + sp + 1, nullptr, 10));
            if (!safe_relpath(rel)) {
                if (!send_str(client, "ERR unsafe path\n")) break;
                continue;
            }
            const std::string dst = std::string(g_ebootDir) + "/" + rel;
            std::string err;
            if (receive_file(client, dst, sz, err)) {
                log("[psp_dev] wrote %s (%u bytes)\n", dst.c_str(), static_cast<unsigned>(sz));
                char resp[64];
                std::snprintf(resp, sizeof(resp), "OK WRITTEN %u\n", static_cast<unsigned>(sz));
                if (!send_str(client, resp)) break;
            } else {
                log("[psp_dev] PUT failed: %s\n", err.c_str());
                if (!send_str(client, "ERR " + err + "\n")) break;
            }
        } else if (line == "RESTART") {
            send_str(client, "OK RESTARTING\n");
            sceKernelDelayThread(150 * 1000);
            sceNetInetClose(client);
            sceNetInetClose(listenSock);
            restart_self();
            return true;
        } else if (line == "QUIT") {
            send_str(client, "OK BYE\n");
            break;
        } else {
            if (!send_str(client, "ERR unknown command\n")) break;
        }
    }
    return false;
}

int dev_thread(SceSize, void *)
{
    log("[psp_dev] starting dev server (eboot=%s)\n", g_ebootPath);

    int rc = sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON);
    if (rc < 0) log("[psp_dev] load NET_COMMON: 0x%08x\n", static_cast<unsigned>(rc));
    rc = sceUtilityLoadNetModule(PSP_NET_MODULE_INET);
    if (rc < 0) log("[psp_dev] load NET_INET: 0x%08x\n", static_cast<unsigned>(rc));

    rc = sceNetInit(128 * 1024, 42, 4 * 1024, 42, 4 * 1024);
    if (rc < 0) {
        log("[psp_dev] sceNetInit failed: 0x%08x\n", static_cast<unsigned>(rc));
        return 0;
    }
    rc = sceNetInetInit();
    if (rc < 0) {
        log("[psp_dev] sceNetInetInit failed: 0x%08x\n", static_cast<unsigned>(rc));
        return 0;
    }
    // Pull sceNetInetGetErrno into the same sceNetInet stub block as our other calls
    // so psp-fixup-imports sees contiguous stubs (libc also references it later).
    (void)sceNetInetGetErrno();
    rc = sceNetApctlInit(0x8000, 48);
    if (rc < 0) {
        log("[psp_dev] sceNetApctlInit failed: 0x%08x\n", static_cast<unsigned>(rc));
        return 0;
    }

    for (;;) {
        if (!connect_wifi()) {
            sceKernelDelayThread(3 * 1000 * 1000);
            continue;
        }

        const int listenSock = sceNetInetSocket(AF_INET, SOCK_STREAM, 0);
        if (listenSock < 0) {
            log("[psp_dev] socket failed\n");
            sceKernelDelayThread(2 * 1000 * 1000);
            continue;
        }
        int opt = 1;
        sceNetInetSetsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        struct sockaddr_in addr {
        };
        addr.sin_family = AF_INET;
        addr.sin_port = htons(kListenPort);
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        if (sceNetInetBind(listenSock, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) <
                0 ||
            sceNetInetListen(listenSock, 2) < 0) {
            log("[psp_dev] bind/listen failed\n");
            sceNetInetClose(listenSock);
            sceKernelDelayThread(2 * 1000 * 1000);
            continue;
        }
        log("[psp_dev] listening on %s:%d\n", g_ipAddr, kListenPort);

        for (;;) {
            scePowerTick(PSP_POWER_TICK_ALL);
            int state = 0;
            if (sceNetApctlGetState(&state) < 0 || state != PSP_NET_APCTL_STATE_GOT_IP) {
                log("[psp_dev] Wi-Fi dropped (state=%d), reconnecting...\n", state);
                break;
            }
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(listenSock, &rfds);
            SceNetInetTimeval tv{};
            tv.tv_sec = 2;
            tv.tv_usec = 0;
            const int ready = sceNetInetSelect(listenSock + 1, &rfds, nullptr, nullptr, &tv);
            if (ready <= 0) continue;

            struct sockaddr_in peer {
            };
            socklen_t peerLen = sizeof(peer);
            const int client =
                sceNetInetAccept(listenSock, reinterpret_cast<struct sockaddr *>(&peer), &peerLen);
            if (client < 0) continue;

            if (handle_client(client, listenSock)) return 0;
            sceNetInetClose(client);
        }
        sceNetInetClose(listenSock);
        sceNetApctlDisconnect();
        sceKernelDelayThread(1000 * 1000);
    }
    return 0;
}

} // namespace

void start(const char *eboot_path)
{
    if (g_started) return;
    g_started = true;
    g_startUsec = sceKernelGetSystemTimeWide();
    g_logSema = sceKernelCreateSema("oda_dev_log", 0, 1, 1, nullptr);
    if (eboot_path && eboot_path[0]) {
        std::snprintf(g_ebootPath, sizeof(g_ebootPath), "%s", eboot_path);
        const char *slash = std::strrchr(g_ebootPath, '/');
        if (slash && slash > g_ebootPath) {
            const std::size_t dirLen = static_cast<std::size_t>(slash - g_ebootPath);
            if (dirLen < sizeof(g_ebootDir)) {
                std::memcpy(g_ebootDir, g_ebootPath, dirLen);
                g_ebootDir[dirLen] = '\0';
            }
        }
    }
    const SceUID th = sceKernelCreateThread("oda_psp_dev", dev_thread, 0x30, 0x10000,
                                            PSP_THREAD_ATTR_USER, nullptr);
    if (th >= 0) sceKernelStartThread(th, 0, nullptr);
}

void log_write(const char *data, std::size_t len)
{
    if (!g_started || !data || len == 0) return;
    if (g_logSema >= 0) sceKernelWaitSema(g_logSema, 1, nullptr);
    append_log_locked(data, len);
    if (g_logSema >= 0) sceKernelSignalSema(g_logSema, 1);
}

void log(const char *fmt, ...)
{
    if (!g_started || !fmt) return;
    char buf[512];
    const unsigned long ms =
        static_cast<unsigned long>((sceKernelGetSystemTimeWide() - g_startUsec) / 1000ULL);
    const int prefix = std::snprintf(buf, sizeof(buf), "[%6lu] ", ms);
    va_list args;
    va_start(args, fmt);
    const int body =
        std::vsnprintf(buf + prefix, sizeof(buf) - static_cast<std::size_t>(prefix), fmt, args);
    va_end(args);
    if (body <= 0) return;
    std::size_t total = static_cast<std::size_t>(prefix + body);
    if (total >= sizeof(buf)) total = sizeof(buf) - 1;
    log_write(buf, total);
}

} // namespace oda::psp_dev

#endif
