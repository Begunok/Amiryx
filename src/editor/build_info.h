#pragma once
#include "engine_version.h"

// Only compile-time constants: never include project names, paths, or GPU identifiers.
inline const char* StudioBuildInfo() {
#if defined(_WIN32)
    return LUNORYX_WINDOW_TITLE "\nPlatform: Windows\nRenderer: OpenGL";
#elif defined(__APPLE__)
    return LUNORYX_WINDOW_TITLE "\nPlatform: macOS\nRenderer: OpenGL";
#elif defined(__linux__)
    return LUNORYX_WINDOW_TITLE "\nPlatform: Linux\nRenderer: OpenGL";
#else
    return LUNORYX_WINDOW_TITLE "\nPlatform: Other\nRenderer: OpenGL";
#endif
}
