#include "HarmonyRuntimePaths.h"

#include <dirent.h>
#include <dlfcn.h>
#include <sys/stat.h>

#include <cstring>
#include <vector>

namespace bb {
namespace harmony {
namespace {

bool IsDir(const std::string& path)
{
    struct stat st {};
    return ::stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

}  // namespace

std::string AppLibDirectory()
{
    // 用本文件里一个必定存在的符号反推加载路径：dladdr 会给出这个 so 的完整路径
    Dl_info info {};
    if (::dladdr(reinterpret_cast<void*>(&AppLibDirectory), &info) == 0 || info.dli_fname == nullptr) {
        return std::string();
    }
    const std::string fullPath(info.dli_fname);
    const std::string::size_type slash = fullPath.find_last_of('/');
    if (slash == std::string::npos) {
        return std::string();
    }
    const std::string dir = fullPath.substr(0, slash);
    return IsDir(dir) ? dir : std::string();
}

std::string FindLibrary(const std::string& dir, const std::string& prefix)
{
    if (dir.empty() || prefix.empty()) {
        return std::string();
    }
    DIR* handle = ::opendir(dir.c_str());
    if (handle == nullptr) {
        return std::string();
    }
    std::string found;
    while (dirent* entry = ::readdir(handle)) {
        const std::string name(entry->d_name);
        if (name.compare(0, prefix.size(), prefix) == 0 && name.size() > 3
            && name.compare(name.size() - 3, 3, ".so") == 0) {
            found = dir + "/" + name;
            break;
        }
    }
    ::closedir(handle);
    return found;
}

std::string JoinSearchPath(const std::string& a, const std::string& b)
{
    std::vector<std::string> parts;
    const auto add = [&parts](const std::string& value) {
        if (value.empty()) {
            return;
        }
        for (const std::string& existing : parts) {
            if (existing == value) {
                return;
            }
        }
        parts.push_back(value);
    };
    add(a);
    add(b);

    std::string out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) {
            out += ':';
        }
        out += parts[i];
    }
    return out;
}

}  // namespace harmony
}  // namespace bb
