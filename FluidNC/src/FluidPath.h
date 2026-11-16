#pragma once

#include <filesystem>
#include <string_view>
#include <memory>
#include <functional>
#include "Driver/localfs.h"

namespace stdfs = std::filesystem;

struct Volume {
    const char* name;
    std::string prefix;
};
extern Volume SDVolume;
extern Volume LocalFS;

// Helper class to manage SD card mount/unmount lifecycle
class SDMountState {
public:
    SDMountState();
    ~SDMountState();
};

// Runs fn while the SD card is not mounted, holding off any mount until fn
// returns.  The Trinamic SPI drivers share the card's bus with no lock of
// their own (esp32/tmc_spi.cpp), so a driver read outside a motion command
// must not overlap card traffic.  False, and fn not run, when the card is in
// use or its lock is busy.
bool sd_run_while_unmounted(const std::function<void()>& fn);

class FluidPath : public stdfs::path {
private:
    FluidPath(const std::string_view name, const Volume& fs, std::error_code*);

    std::shared_ptr<SDMountState> _sd_mount_state;
    bool                          _isSD = false;

public:
    FluidPath(const std::string_view name, const Volume& fs, std::error_code& ec) noexcept : FluidPath(name, fs, &ec) {}
    FluidPath(const std::string_view name, const Volume& fs) : FluidPath(name, fs, nullptr) {}

    ~FluidPath() = default;

    FluidPath() = default;

    FluidPath(const FluidPath& o) = default;             // copy
    FluidPath(FluidPath&& o) = default;                  // move
    FluidPath& operator=(const FluidPath& o) = default;  // copy assignment
    FluidPath& operator=(FluidPath&& o) = default;       // move assignment

    // true if there is something after the mount name.
    // /localfs/foo -> true,  /localfs -> false
    bool hasTail() { return ++(++begin()) != end(); }

    static const std::string canonPath(const std::string_view filename, const Volume& defaultFs);
};

#include <Print.h>
inline Print& operator<<(Print& lhs, FluidPath path) {
    lhs.print(path.string().c_str());
    return lhs;
}
