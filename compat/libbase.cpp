#include <android-base/file.h>
#include <android-base/strings.h>

namespace android::base {
#if defined(__ANDROID_VENDOR__)
// Keep the string-reference ABI required by legacy Xiaomi vendor binaries.
bool WriteStringToFdLegacy(const std::string& content, borrowed_fd fd)
    __asm__("_ZN7android4base15WriteStringToFdERKNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEENS0_11borrowed_fdE");
bool WriteStringToFdLegacy(const std::string& content, borrowed_fd fd) {
  return WriteStringToFd(std::string_view(content), fd);
}
#endif

#if defined(__ANDROID_VENDOR__)
// Preserve the pre-template ABI used by legacy NFC vendor blobs.
std::string TrimLegacy(const std::string& s)
    __asm__("_ZN7android4base4TrimERKNSt3__112basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEE");
std::string TrimLegacy(const std::string& s) {
  return Trim(s);
}
#endif
}  // namespace android::base
