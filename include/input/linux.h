#pragma once

#ifdef __linux__

#include <string>

#include <spdlog/spdlog.h>
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbregistry.h>

namespace InputCommon {
    struct XKBLayout {
        std::string name;
        std::string variant;
        std::string brief;
        std::string desc;
    };

    // filled by InputCommon::InitializeXKB() once.
    inline std::vector<XKBLayout *> XKBLayouts;
    inline struct xkb_keymap *USXKBKeymap;

    inline struct xkb_context *XKBContext;
    inline struct rxkb_context *RXKBContext;

    inline struct XKBLayout* CurrentXKBLayout;
    inline struct xkb_keymap* CurrentXKBKeymap;

    static XKBLayout* _rxkbToXKBLayout(rxkb_layout* l) {
        XKBLayout* _L = new XKBLayout;
        const char* _name = rxkb_layout_get_name(l);
        _L->name = _name ? std::string(_name) : "";

        const char* _variant = rxkb_layout_get_variant(l);
        _L->variant = _variant ? std::string(_variant) : "";

        const char* _brief = rxkb_layout_get_brief(l);
        _L->brief = _brief ? std::string(_brief) : "";
        
        const char* _desc = rxkb_layout_get_description(l);
        _L->desc = _desc ? std::string(_desc) : "";

        return _L;
    }

    static struct rxkb_layout *find_rxkb_layout(struct rxkb_context *rctx, struct xkb_keymap *keymap, xkb_layout_index_t index) {
        const char *wanted = xkb_keymap_layout_get_name(keymap, index);
        if (!wanted) return NULL;

        for (struct rxkb_layout *l = rxkb_layout_first(rctx); l; l = rxkb_layout_next(l)) {
            if (strcmp(rxkb_layout_get_description(l), wanted) == 0) {
                return l;
            }
        }
        return NULL;
    }

    inline int InitializeXKB() {
        XKBContext = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
        if (!XKBContext) {
            spdlog::error("Linux input backend: Failed to create xkb context.");
            return -1;
        }

        RXKBContext = rxkb_context_new(RXKB_CONTEXT_NO_FLAGS);
        if (!RXKBContext) {
            spdlog::error("Linux input backend: Failed to create rxkb context.");
            return -2;
        }
        rxkb_context_parse_default_ruleset(RXKBContext);

        struct rxkb_layout* _next = rxkb_layout_first(RXKBContext);
        for (;;) {
            _next = rxkb_layout_next(_next);
            if (_next == NULL) break;

            /*
            spdlog::info("Linux input backend: rxkb layout: name: {}, variant: {}, brief: {}, description: {}",
                rxkb_layout_get_name(_next),
                rxkb_layout_get_variant(_next),
                rxkb_layout_get_brief(_next),
                rxkb_layout_get_description(_next)
            );
            */

            XKBLayout* _L = _rxkbToXKBLayout(_next);
            XKBLayouts.push_back(_L);
        }

        if (XKBLayouts.size() <= 0) {
            spdlog::error("Linux input backend: Failed to fill InputCommon::XKBLayouts with valid keyboard layouts.");
            return -3;
        }

        spdlog::info("Linux input backend: Filled InputCommon::XKBLayouts with {} keyboard layouts.", XKBLayouts.size());
        
        struct xkb_rule_names us_names = { .layout = "us" };
        USXKBKeymap = xkb_keymap_new_from_names(XKBContext, &us_names, XKB_KEYMAP_COMPILE_NO_FLAGS);

        CurrentXKBKeymap = xkb_keymap_new_from_names(XKBContext, &us_names, XKB_KEYMAP_COMPILE_NO_FLAGS);
        rxkb_layout* _L = find_rxkb_layout(RXKBContext, CurrentXKBKeymap, 0);
        if (!_L) return -4;
        CurrentXKBLayout = _rxkbToXKBLayout(_L);

        return 0;
    }

    inline uint32_t XKBConvertKey(uint32_t code) {
        const xkb_keysym_t *syms;
        if (xkb_keymap_key_get_syms_by_level(USXKBKeymap, code + 8, 0, 0, &syms) != 1) return 0;
        xkb_keysym_t wanted = syms[0];

        for (xkb_keycode_t k = xkb_keymap_min_keycode(CurrentXKBKeymap); k <= xkb_keymap_max_keycode(CurrentXKBKeymap); k++) {
            const xkb_keysym_t *other;
            if (xkb_keymap_key_get_syms_by_level(CurrentXKBKeymap, k, 0, 0, &other) == 1 && other[0] == wanted) return k - 8;
        }
        return 0;
    }

    inline void SelectKeyboardLayoutFromXKBLayout(XKBLayout* L) {
        struct xkb_rule_names _names = {
            .layout = L->name.c_str(),
            .variant = L->variant.c_str()
        };
        CurrentXKBKeymap = xkb_keymap_new_from_names(XKBContext, &_names, XKB_KEYMAP_COMPILE_NO_FLAGS);
        CurrentXKBLayout = L;
    }
}

#endif