#include "mfxfiledialog.h"

#include <array>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void completion_boundaries()
{
    for (const auto *path : {"1234567", "12345678", ""}) {
        std::array<char, 10> output{};
        output.front() = 'L';
        output.back() = 'R';
        MfxFileDialogResult result(output.data() + 1, 8);
        const char *files[]{path, nullptr};
        check(result.status() == MfxFileDialogResult::pending, "result starts pending");
        result.complete(files, nullptr);
        if (std::strlen(path) == 7) {
            check(result.status() == MFXPLAT_FILE_DIALOG_SELECTED &&
                      !std::strcmp(output.data() + 1, path),
                  "exact-fit path must include its terminator");
        } else {
            check(result.status() == MFXPLAT_FILE_DIALOG_ERROR && !output[1],
                  "oversized/empty selections must fail without a partial path");
        }
        check(output.front() == 'L' && output.back() == 'R', "callback output bounds");
    }
    char output[16] = "old";
    const char *cancelled[]{nullptr};
    MfxFileDialogResult cancel(output, sizeof output);
    cancel.complete(cancelled, nullptr);
    check(cancel.status() == MFXPLAT_FILE_DIALOG_CANCELLED && !output[0],
          "an empty file list is cancellation");
    MfxFileDialogResult error(output, sizeof output);
    error.complete(nullptr, "synthetic native picker failure");
    check(error.status() == MFXPLAT_FILE_DIALOG_ERROR && !output[0],
          "a null file list is an error, not cancellation");
    const char *selected[]{"chosen.WLD", nullptr};
    MfxFileDialogResult invalid(nullptr, 0);
    invalid.complete(selected, nullptr);
    check(invalid.status() == MFXPLAT_FILE_DIALOG_ERROR, "invalid output storage must fail safely");
}

void cross_thread_completion()
{
    for (int attempt = 0; attempt < 64; ++attempt) {
        char output[64]{};
        MfxFileDialogResult result(output, sizeof output);
        std::thread callback([&] {
            const std::string temporary = "/state/caf\xc3\xa9-" + std::to_string(attempt) + ".WLD";
            const char *files[]{temporary.c_str(), nullptr};
            result.complete(files, nullptr);
        });
        int status;
        while ((status = result.status()) == MfxFileDialogResult::pending)
            std::this_thread::yield();
        std::array<char, sizeof output> observed{};
        std::memcpy(observed.data(), output, sizeof output);
        callback.join();
        check(status == MFXPLAT_FILE_DIALOG_SELECTED &&
                  std::string(observed.data()) ==
                      "/state/caf\xc3\xa9-" + std::to_string(attempt) + ".WLD",
              "acquiring completion must expose the full UTF-8 path before joining the callback");
    }
}

void initial_locations()
{
    check(MfxFileDialogLocation(true, "/state/worlds", "*.WLD") == "/state/worlds/" &&
              MfxFileDialogLocation(false, "/state/worlds/", "SAVE.WLD") ==
                  "/state/worlds/SAVE.WLD" &&
              MfxFileDialogLocation(false, "C:\\state\\", "SAVE.WLD") == "C:\\state\\SAVE.WLD" &&
              MfxFileDialogLocation(false, nullptr, "SAVE.WLD") == "./SAVE.WLD",
          "native initial locations must distinguish directories from default filenames");
    const std::string directory = "/" + std::string(1200, 'd');
    const std::string filename = std::string(1200, 'f') + ".WLD";
    check(MfxFileDialogLocation(false, directory.c_str(), filename.c_str()) ==
              directory + "/" + filename,
          "long initial locations must not silently truncate");
}
} // namespace

int main()
{
    try {
        completion_boundaries();
        cross_thread_completion();
        initial_locations();
        std::cout << "Native file-dialog completion and path boundaries passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
