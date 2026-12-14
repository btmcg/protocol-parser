MODULE_NAME := bench-parse
MODULE_LIBRARIES := itch allocator protocol util

$(use-fmt)

$(call add-executable-module,$(get-path))
