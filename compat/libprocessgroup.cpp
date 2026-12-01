#include <processgroup/processgroup.h>

#if defined(__ANDROID_VENDOR__)
bool SetTaskProfilesLegacy(pid_t tid, const std::vector<std::string>& profiles,
                           bool use_fd_cache) __asm__("SetTaskProfiles");
bool SetTaskProfilesLegacy(pid_t tid, const std::vector<std::string>& profiles,
                           bool use_fd_cache) {
    return SetTaskProfiles(tid, profiles, use_fd_cache);
}
#endif
