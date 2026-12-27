/**
 * @file   AndroidGraphicsLayer.cpp
 * @brief  安卓端图形层（窗口层 + GL 翻译层 + LWJGL 原生库）的解析、自检与启动参数
 * @author BlockBox Team
 * @date   2026-12-12
 */
#include "utils/android/AndroidGraphicsLayer.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

#include "utils/RuntimeDependencyManager.h"
#include "utils/SettingsManager.h"

#if defined(Q_OS_ANDROID)
#include <QCoreApplication>
#include <QJniObject>
#include <android/native_window.h>
#include <dlfcn.h>
#endif

namespace {

/** 窗口层：LWJGL 的 GLFW 绑定只认这个名字 */
const char *const kGlfwCandidates[] = {"libglfw.so"};

/** GL 翻译层候选名（新版优先） */
const char *const kMobileGluesCandidates[] = {
    "libMobileGlues.so", "libmobileglues.so",
};

const char *const kGl4esCandidates[] = {
    "libng_gl4es.so", "libgl4es.so", "libgl4es_114.so",
};

/** LWJGL 自身需要的安卓原生库（缺了游戏起不来） */
const char *const kLwjglRequired[] = {
    "liblwjgl.so", "liblwjgl_opengl.so",
};

/** 锦上添花的那几个（缺了只是没声音 / 少个解码器） */
const char *const kLwjglOptional[] = {
    "liblwjgl_stb.so", "liblwjgl_tinyfd.so",
};

/** 音频（缺了没声音，不影响进游戏） */
const char *const kOpenalLib[] = {
    "libopenal.so",
};

/** 翻译层自己要用的依赖（有就提前加载） */
const char *const kGlDependencies[] = {
    "libshaderconv.so", "libc++_shared.so",
};

/** 一次扫描得到的一个候选来源 */
struct Candidate
{
    AndroidGraphicsLayer::Source source = AndroidGraphicsLayer::Source::Bundled;
    QString dir;
    QString version;
};

QString findFirstInDir(const QString &dir, const char *const *names, int count)
{
    if (dir.isEmpty())
        return QString();
    const QDir root(dir);
    for (int i = 0; i < count; ++i) {
        const QString path = root.absoluteFilePath(QString::fromLatin1(names[i]));
        if (QFileInfo::exists(path))
            return path;
    }
    return QString();
}

template <int N>
QString findInDir(const QString &dir, const char *const (&names)[N])
{
    return findFirstInDir(dir, names, N);
}

/** 多个候选目录里找第一个命中的库 */
QString findInDirs(const QStringList &dirs, const char *const *names, int count)
{
    for (const QString &dir : dirs) {
        const QString path = findFirstInDir(dir, names, count);
        if (!path.isEmpty())
            return path;
    }
    return QString();
}

template <int N>
QString findInDirs(const QStringList &dirs, const char *const (&names)[N])
{
    return findInDirs(dirs, names, N);
}

/**
 * @brief 按优先级列出可能的图形层目录
 *
 * 顺序：下载安装的图形层包（用户主动装的更新）→ 安装包内置的一份。
 * 图形层包有时会多套一层 lib/，两种布局都看一遍。
 */
QList<Candidate> candidateSources()
{
    QList<Candidate> list;

    // 先看安装包内置的一份（APK lib 目录）：它最可靠 —— 游戏类加载器能直接
    // System.loadLibrary 到；应用数据目录里的 .so 会被匿名命名空间拒绝。
    const QString bundledFirst = AndroidGraphicsLayer::bundledLibDir();
    if (!bundledFirst.isEmpty()) {
        Candidate candidate;
        candidate.source = AndroidGraphicsLayer::Source::Bundled;
        candidate.dir = bundledFirst;
        list.append(candidate);
    }

    RuntimeDependencyManager *deps = RuntimeDependencyManager::instance();
    if (deps) {
        for (const RuntimeDependency &dependency : deps->dependencies()) {
            if (dependency.kind.trimmed().compare(QStringLiteral("graphics"), Qt::CaseInsensitive) != 0)
                continue;
            if (!dependency.installed)
                continue;
            const QString dir = RuntimeDependencyManager::installDirFor(dependency);
            if (!QDir(dir).exists())
                continue;
            Candidate candidate;
            candidate.source = AndroidGraphicsLayer::Source::Dependency;
            candidate.dir = dir;
            candidate.version = dependency.installedVersion.isEmpty() ? dependency.version
                                                                     : dependency.installedVersion;
            list.append(candidate);
        }
    }

    // 用户手工解压到 graphics/ 下一级子目录的包也认：免得放对了位置却说没装
    const QDir root(AndroidGraphicsLayer::installedRoot());
    if (root.exists()) {
        const QFileInfoList subDirs =
            root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const QFileInfo &sub : subDirs) {
            bool seen = false;
            for (const Candidate &existing : list) {
                if (QFileInfo(existing.dir) == sub) {
                    seen = true;
                    break;
                }
            }
            if (seen)
                continue;
            Candidate candidate;
            candidate.source = AndroidGraphicsLayer::Source::Dependency;
            candidate.dir = sub.absoluteFilePath();
            list.append(candidate);
        }
    }

    return list;
}

/** 目录本身 + 它下面的 lib/ 一起看（包内布局不统一） */
QStringList withLibSubdir(const QString &dir)
{
    QStringList dirs;
    if (dir.isEmpty())
        return dirs;
    dirs << dir;
    const QString libSub = dir + QStringLiteral("/lib");
    if (QDir(libSub).exists())
        dirs << libSub;
    return dirs;
}

/** 解析 "1.21.9" / "26.3" / "1.20.1-forge-49.0.1" 里的主次版本号 */
void parseMinecraftVersion(const QString &version, int *major, int *minor)
{
    *major = -1;
    *minor = 0;
    static const QRegularExpression re(QStringLiteral("(\\d+)\\.(\\d+)"));
    const QRegularExpressionMatch match = re.match(version);
    if (!match.hasMatch())
        return;
    *major = match.captured(1).toInt();
    *minor = match.captured(2).toInt();
}

#if defined(Q_OS_ANDROID)

/** 单个 dlopen：失败时把动态链接器的原话带回去（是缺符号还是架构不对一看便知） */
bool preloadOne(const QString &path, QString *error, QStringList *loaded)
{
    if (path.isEmpty())
        return true;
    if (!QFileInfo::exists(path)) {
        if (error)
            *error = QStringLiteral("找不到 %1").arg(path);
        return false;
    }
    void *handle = ::dlopen(path.toUtf8().constData(), RTLD_NOW | RTLD_GLOBAL);
    if (handle == nullptr) {
        const char *detail = ::dlerror();
        if (error) {
            *error = QStringLiteral("加载 %1 失败：%2")
                         .arg(QFileInfo(path).fileName(),
                              QString::fromUtf8(detail ? detail : "unknown"));
        }
        return false;
    }
    if (loaded)
        loaded->append(path);
    return true;
}

#endif // Q_OS_ANDROID

} // namespace

namespace AndroidGraphicsLayer {

bool isSupported()
{
#if defined(Q_OS_ANDROID)
    return true;
#else
    return false;
#endif
}

QString bundledLibDir()
{
#if defined(Q_OS_ANDROID)
    QJniObject context = QNativeInterface::QAndroidApplication::context();
    if (!context.isValid())
        return QString();
    QJniObject appInfo = context.callObjectMethod(
        "getApplicationInfo", "()Landroid/content/pm/ApplicationInfo;");
    if (!appInfo.isValid())
        return QString();
    QJniObject nativeDir = appInfo.getObjectField("nativeLibraryDir", "Ljava/lang/String;");
    if (!nativeDir.isValid())
        return QString();
    return nativeDir.toString();
#else
    return QString();
#endif
}

QString installedRoot()
{
    QString base;
#if defined(Q_OS_ANDROID)
    base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
#endif
    if (base.isEmpty())
        base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (base.isEmpty())
        base = QDir::homePath();
    return base + QStringLiteral("/BlockBox/graphics");
}

bool needsModernOpenGl(const QString &minecraftVersion)
{
    int major = -1;
    int minor = 0;
    parseMinecraftVersion(minecraftVersion, &major, &minor);
    if (major < 0)
        return false;
    // 1.17 起 Mojang 把渲染管线改成 OpenGL 3.2 核心模式，GL4ES（只到 GL 2.1）画不出来
    if (major >= 2)
        return true;    // 26.x 这类新版本号
    return major == 1 && minor >= 17;
}

namespace {

/** 「自动」时挑渲染层：新版必须 MobileGlues，老版本优先 GL4ES（更稳、更快） */
MobileGraphicsSettings::Renderer pickRenderer(MobileGraphicsSettings::Renderer requested,
                                              bool modernGl,
                                              const QStringList &dirs)
{
    if (requested != MobileGraphicsSettings::Renderer::Auto)
        return requested;

    const bool hasMobileGlues = !findInDirs(dirs, kMobileGluesCandidates).isEmpty();
    const bool hasGl4es = !findInDirs(dirs, kGl4esCandidates).isEmpty();

    if (modernGl) {
        if (hasMobileGlues)
            return MobileGraphicsSettings::Renderer::MobileGlues;
        // 没有 MobileGlues 时只能退回 GL4ES：至少能进游戏（新版可能画面异常，界面会提示）
        return MobileGraphicsSettings::Renderer::Gl4es;
    }
    if (hasGl4es)
        return MobileGraphicsSettings::Renderer::Gl4es;
    if (hasMobileGlues)
        return MobileGraphicsSettings::Renderer::MobileGlues;
    return MobileGraphicsSettings::Renderer::Gl4es;
}

} // namespace

Layer resolve(const QString &minecraftVersion)
{
    Layer layer;
    layer.supported = isSupported();
    if (!layer.supported)
        return layer;

    const bool modernGl = needsModernOpenGl(minecraftVersion);
    const MobileGraphicsSettings::Renderer requested = MobileGraphicsSettings::renderer();

    const QList<Candidate> candidates = candidateSources();
    for (const Candidate &candidate : candidates) {
        const QStringList dirs = withLibSubdir(candidate.dir);
        const QString glfwLib = findInDirs(dirs, kGlfwCandidates);
        if (glfwLib.isEmpty())
            continue;   // 没有窗口层就不是一套能用的图形层

        // GL 翻译层：用户指定了就优先用指定的那套，缺了再退回另一套
        const MobileGraphicsSettings::Renderer picked = pickRenderer(requested, modernGl, dirs);
        QString glLib;
        if (picked == MobileGraphicsSettings::Renderer::MobileGlues) {
            glLib = findInDirs(dirs, kMobileGluesCandidates);
            if (glLib.isEmpty())
                glLib = findInDirs(dirs, kGl4esCandidates);
        } else {
            glLib = findInDirs(dirs, kGl4esCandidates);
            if (glLib.isEmpty())
                glLib = findInDirs(dirs, kMobileGluesCandidates);
        }
        if (glLib.isEmpty())
            continue;   // 有窗口层没有翻译层：换下一个来源

        layer.source = candidate.source;
        layer.dir = candidate.dir;
        layer.version = candidate.version;
        layer.glfwLib = glfwLib;
        layer.glLib = glLib;
        // 实际用的是哪套，看最终落到哪个文件
        const QString glName = QFileInfo(glLib).fileName().toLower();
        layer.renderer = glName.contains(QStringLiteral("mobileglues"))
                             ? MobileGraphicsSettings::Renderer::MobileGlues
                             : MobileGraphicsSettings::Renderer::Gl4es;
        layer.rendererName = MobileGraphicsSettings::rendererName(layer.renderer);
        layer.openalLib = findInDirs(dirs, kOpenalLib);

        for (const char *needed : kLwjglRequired) {
            if (findInDirs(dirs, &needed, 1).isEmpty())
                layer.missing << QString::fromLatin1(needed);
        }
        for (const char *optional : kLwjglOptional) {
            if (findInDirs(dirs, &optional, 1).isEmpty())
                continue;
            layer.loadedLibs << findInDirs(dirs, &optional, 1);
        }

        layer.ready = true;
        break;
    }

    if (!layer.supported) {
        layer.detail = QStringLiteral("当前平台不需要图形层");
    } else if (layer.dir.isEmpty()) {
        layer.detail = QStringLiteral("还没有安装图形层");
    } else {
        layer.detail = QStringLiteral("%1图形层已就绪（%2）")
                           .arg(layer.source == Source::Bundled ? QStringLiteral("内置 ")
                                                                : QStringLiteral("已安装 "),
                                layer.rendererName);
        if (!layer.missing.isEmpty()) {
            layer.detail += QStringLiteral("，但缺少 %1，游戏可能无法启动")
                                .arg(layer.missing.join(QStringLiteral("、")));
        }
        if (layer.renderer == MobileGraphicsSettings::Renderer::Gl4es && modernGl) {
            layer.detail += QStringLiteral("；这个版本需要 OpenGL 3.2，建议换成 MobileGlues");
        }
    }
    return layer;
}

bool prepare(Layer &layer, QString *error)
{
    if (error)
        error->clear();
    if (!layer.supported) {
        if (error)
            *error = QStringLiteral("当前平台不需要图形层");
        return false;
    }
    if (layer.dir.isEmpty())
        layer = resolve();
    if (!layer.isUsable()) {
        if (error)
            *error = layer.detail.isEmpty() ? QStringLiteral("图形层不可用") : layer.detail;
        return false;
    }
#if defined(Q_OS_ANDROID)
    // 先把翻译层的依赖装进进程，再装翻译层本身：RTLD_GLOBAL 下
    // 后面的库按 soname 就能找到前面已经加载好的那些
    const QStringList dirs = withLibSubdir(layer.dir);
    QStringList loaded;
    for (const char *dependency : kGlDependencies) {
        const QString path = findInDirs(dirs, &dependency, 1);
        if (!path.isEmpty() && !preloadOne(path, error, &loaded))
            return false;
    }
    if (!preloadOne(layer.glLib, error, &loaded))
        return false;
    if (!preloadOne(layer.glfwLib, error, &loaded))
        return false;
    layer.loadedLibs = loaded;
    return true;
#else
    return true;
#endif
}

namespace {
// Android 10 上「游戏类（URLClassLoader）按绝对路径 dlopen 应用数据目录里的 .so」
// 会被 linker 的匿名命名空间拒绝；所以优先只给库的短名（去掉 lib 前缀和 .so 后缀），
// 让 LWJGL 走 System.loadLibrary 去 APK 的 lib/<abi>/ 里找；启动器自己的库
// （图形层包）不在 APK 里，只能给绝对路径，靠启动前预加载进同一进程数据库来命中。
QString sonameOf(const QString &path)
{
#if defined(Q_OS_ANDROID)
    QString name = QFileInfo(path).fileName();
    if (name.startsWith(QLatin1String("lib")))
        name.remove(0, 3);
    if (name.endsWith(QLatin1String(".so")))
        name.chop(3);
    const QString packaged = QCoreApplication::applicationDirPath()
                             + QLatin1Char('/') + QStringLiteral("lib") + name + QStringLiteral(".so");
    if (QFileInfo::exists(packaged)) {
        return name;
    }
#else
    Q_UNUSED(path);
#endif
    return path;
}
} // namespace
QStringList vmOptions(const Layer &layer)
{
    QStringList options;
    if (layer.glfwLib.isEmpty())
        return options;
    options << QStringLiteral("-Dorg.lwjgl.glfw.libname=%1").arg(sonameOf(layer.glfwLib));
    if (!layer.glLib.isEmpty())
        options << QStringLiteral("-Dorg.lwjgl.opengl.libname=%1").arg(sonameOf(layer.glLib));
    if (!layer.openalLib.isEmpty())
        options << QStringLiteral("-Dorg.lwjgl.openal.libname=%1").arg(sonameOf(layer.openalLib));
    // SDL3 也走短名 → System.loadLibrary：图形层不在 APK lib 目录时按绝对路径 dlopen
    // 会被匿名命名空间拒绝（之前一直踩的坑）
    options << QStringLiteral("-Dorg.lwjgl.sdl.libname=SDL3");
    return options;
}

QStringList environment(const Layer &layer)
{
    QStringList env;
    if (layer.glLib.isEmpty())
        return env;

    const QString glName = QFileInfo(layer.glLib).fileName().toLower();
    if (glName.contains(QStringLiteral("mobileglues"))) {
        // MobileGlues 自己对着 GL 3.2 走，不需要 gl4es 那套裁剪开关
        return env;
    }

    const int texture = int(MobileGraphicsSettings::textureScale());
    const int mipmap = int(MobileGraphicsSettings::mipmapLevel());

    // gl4es 的行为全看环境变量（Pojav / ZL2 / FCL 都是这么设的）
    env << QStringLiteral("LIBGL_ES=%1").arg(MobileGraphicsSettings::preferGles3() ? 3 : 2);
    env << QStringLiteral("LIBGL_GL=21");
    env << QStringLiteral("LIBGL_NOBANNER=1");
    env << QStringLiteral("LIBGL_NORMALIZE=%1")
               .arg(MobileGraphicsSettings::normalizeNormals() ? 1 : 0);
    // 纹理压缩：0 不压缩 / 10 轻微 / 30 中等 / 50 明显
    env << QStringLiteral("LIBGL_SHRINK=%1")
               .arg(texture == 0 ? 0 : (texture == 1 ? 10 : (texture == 2 ? 30 : 50)));
    // Mipmap：1 / 2 / 3 / 5 / 9
    env << QStringLiteral("LIBGL_MIPMAP=%1")
               .arg(mipmap == 0 ? 1 : (mipmap == 1 ? 2 : (mipmap == 2 ? 3 : (mipmap == 3 ? 5 : 9))));
    return env;
}

QString statusText(const Layer &layer)
{
    if (!layer.supported)
        return QStringLiteral("当前平台不需要图形层。");
    if (layer.dir.isEmpty())
        return QStringLiteral("没有找到图形层：请到「设置 → 图形层」下载安装。");
    if (layer.detail.isEmpty())
        return layer.ready ? QStringLiteral("图形层已就绪。") : QStringLiteral("图形层不完整。");
    return layer.detail;
}

// ── 画布与输入 ───────────────────────────────────────────────

#if defined(Q_OS_ANDROID)

namespace {

/** prepare() 时从窗口层里取出来的入口；没准备好时全为空 */
struct WindowApi
{
    void (*setWindow)(ANativeWindow *) = nullptr;
    void (*resize)(int, int) = nullptr;
    void (*injectKey)(int, int) = nullptr;
    void (*injectMouseButton)(int, int) = nullptr;
    void (*injectCursorDelta)(double, double) = nullptr;
    void (*injectScroll)(double, double) = nullptr;
    void (*injectChar)(unsigned int, int) = nullptr;
    int (*keycode)(const char *) = nullptr;
};

WindowApi &windowApi()
{
    static WindowApi api;
    return api;
}

/** 从当前进程里已加载的窗口层取符号（prepare() 已经 dlopen 过，RTLD_DEFAULT 找得到） */
template <typename T>
void resolveSymbol(T *slot, const char *name)
{
    *slot = reinterpret_cast<T>(::dlsym(RTLD_DEFAULT, name));
}

bool ensureWindowApi()
{
    WindowApi &api = windowApi();
    if (api.setWindow != nullptr)
        return true;
    resolveSymbol(&api.setWindow, "bb_glfw_android_set_window");
    resolveSymbol(&api.resize, "bb_glfw_android_resize");
    resolveSymbol(&api.injectKey, "bb_glfw_android_inject_key");
    resolveSymbol(&api.injectMouseButton, "bb_glfw_android_inject_mouse_button");
    resolveSymbol(&api.injectCursorDelta, "bb_glfw_android_inject_cursor_delta");
    resolveSymbol(&api.injectScroll, "bb_glfw_android_inject_scroll");
    resolveSymbol(&api.injectChar, "bb_glfw_android_inject_char");
    resolveSymbol(&api.keycode, "bb_glfw_android_keycode");
    return api.setWindow != nullptr;
}

} // namespace

bool attachWindow(void *nativeWindow)
{
    if (nativeWindow == nullptr)
        return false;
    if (!ensureWindowApi())
        return false;
    windowApi().setWindow(reinterpret_cast<ANativeWindow *>(nativeWindow));
    return true;
}

void resizeWindow(int width, int height)
{
    if (width <= 0 || height <= 0)
        return;
    if (ensureWindowApi() && windowApi().resize != nullptr)
        windowApi().resize(width, height);
}

bool injectKey(const QString &keyName, bool pressed)
{
    if (!ensureWindowApi() || windowApi().injectKey == nullptr
        || windowApi().keycode == nullptr)
        return false;
    const int code = windowApi().keycode(keyName.toUtf8().constData());
    if (code < 0)
        return false;
    // GLFW_PRESS = 1 / GLFW_RELEASE = 0
    windowApi().injectKey(code, pressed ? 1 : 0);
    return true;
}

bool injectMouseButton(int button, bool pressed)
{
    if (!ensureWindowApi() || windowApi().injectMouseButton == nullptr)
        return false;
    windowApi().injectMouseButton(button, pressed ? 1 : 0);
    return true;
}

bool injectCursorDelta(double dx, double dy)
{
    if (!ensureWindowApi() || windowApi().injectCursorDelta == nullptr)
        return false;
    windowApi().injectCursorDelta(dx, dy);
    return true;
}

bool injectScroll(double dx, double dy)
{
    if (!ensureWindowApi() || windowApi().injectScroll == nullptr)
        return false;
    windowApi().injectScroll(dx, dy);
    return true;
}

bool injectChar(uint codepoint)
{
    if (!ensureWindowApi() || windowApi().injectChar == nullptr)
        return false;
    windowApi().injectChar(codepoint, 0);
    return true;
}

#else   // 非安卓：这些接口只为让共享代码编得过

bool attachWindow(void *nativeWindow)
{
    Q_UNUSED(nativeWindow);
    return false;
}

void resizeWindow(int width, int height)
{
    Q_UNUSED(width);
    Q_UNUSED(height);
}

bool injectKey(const QString &keyName, bool pressed)
{
    Q_UNUSED(keyName);
    Q_UNUSED(pressed);
    return false;
}

bool injectMouseButton(int button, bool pressed)
{
    Q_UNUSED(button);
    Q_UNUSED(pressed);
    return false;
}

bool injectCursorDelta(double dx, double dy)
{
    Q_UNUSED(dx);
    Q_UNUSED(dy);
    return false;
}

bool injectScroll(double dx, double dy)
{
    Q_UNUSED(dx);
    Q_UNUSED(dy);
    return false;
}

bool injectChar(uint codepoint)
{
    Q_UNUSED(codepoint);
    return false;
}

#endif  // Q_OS_ANDROID

} // namespace AndroidGraphicsLayer



