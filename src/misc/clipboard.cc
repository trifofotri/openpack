#include <misc/clipboard.h>
#include <config/config.h>
#include <input/common.h>
#include <openpack.h>

#ifdef __linux__
#include <unistd.h>
#endif

#include <spdlog/spdlog.h>
#include <SDL_clipboard.h>

#include <cstdio>

#ifdef __linux__
static void _pipeTo(const char *cmd, const char *str) {
    FILE *p = popen(cmd, "w");
    if (!p) return;
    fputs(str, p);
    pclose(p);
}
#endif

void OPClipboard::SetClipboard(const char *str) {
    spdlog::info("OPClipboard: OPClipboard::SetClipboard called with \"{}\".", str);
    
#ifdef __linux__
    switch (OPConfig::ClipboardMethod) {
        case 0: /* SDL */
            SDL_SetClipboardText(str);
            break;
        case 1: /* wl-clipboard */
            _pipeTo("wl-copy", str);
            break;
        case 2: /* xclip */
            _pipeTo("xclip -selection clipboard", str);
            break;
    }
#elif _WIN32
    SDL_SetClipboardText(str);
#endif
}

void OPClipboard::PasteClipboard() {
    InputCommon::HoldKey("LCtrl");
    InputCommon::HoldKey("V");
    InputCommon::ReleaseKey("LCtrl");
    InputCommon::ReleaseKey("V");
}