/* the library a Mac's Vulkan comes from. the raster opens it, and SDL makes
 * the window's surface by it, so both must name one file */
#ifndef ENGINE_PC_LIBRARY_H
#define ENGINE_PC_LIBRARY_H
#ifdef __APPLE__
#include <dlfcn.h>

namespace pc {

/* MoltenVK, which gives Vulkan over Metal and needs no loader, beside the
 * program or where Homebrew puts it. the first name is the one the device
 * test gives its own library */
inline const char *vulkan_file()
{
    static const char *const files[] = {
        "libvulkan.so.1",
        "@executable_path/libMoltenVK.dylib",
        "libMoltenVK.dylib",
        "/opt/homebrew/lib/libMoltenVK.dylib",
    };

    for (const char *file : files) {
        void *library = dlopen(file, RTLD_NOW | RTLD_LOCAL);

        if (library != nullptr) {
            dlclose(library);
            return file;
        }
    }
    return files[2];
}

} // namespace pc
#endif
#endif
