#pragma once

#include <cstddef>

namespace oda::psp_dev
{

#if defined(__PSP__) && defined(ODA_PSP_DEV_SERVER)
void start(const char *eboot_path);
void log(const char *fmt, ...);
void log_write(const char *data, std::size_t len);
#else
inline void start(const char *) {}
inline void log(const char *, ...) {}
inline void log_write(const char *, std::size_t) {}
#endif

} // namespace oda::psp_dev
