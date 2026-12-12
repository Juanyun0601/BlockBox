/**
 * @file   FclLayout.h
 * @brief  FCL（Fold Craft Launcher）触控布局的读取与转换
 * @author BlockBox Team
 * @date   2026-12-06
 *
 * 安卓上不少玩家用的键位布局来自 FCL：一份 JSON 里存着按键 / 摇杆的位置、
 * 尺寸、颜色和键值。这里把 FCL 当前的控制器格式（controllerVersion + viewGroups）
 * 转成方块盒子自己的触屏布局（MobileControlSettings::TouchControl）：
 *
 * - 位置：FCL 存的是「左上角在 (屏幕 - 控件) 里的千分比」，这里换回中心点的屏幕比例；
 * - 尺寸：FCL 存的是相对屏幕宽/高的千分比，这里折算成按钮大小的百分比；
 * - 键值：FCL 用 Linux/安卓键码（evdev）与鼠标码（1000 = 左键…），这里换成
 *   方块盒子键盘里用的键名（Space / Shift / A…），鼠标左/右键换成攻击/使用；
 * - 分组（viewGroups）：方块盒子没有「切换布局层」的概念，只取最常用的那一组。
 *
 * 不支持的写法（打开菜单、切换鼠标模式、弹出输入框、纯文字标签）不会让导入失败，
 * 只会被跳过或降级成普通按钮，并记在 ImportResult::warnings 里供界面提示。
 */
#ifndef FCLLAYOUT_H
#define FCLLAYOUT_H

#include <QList>
#include <QString>
#include <QStringList>
#include <QVector>

#include "MobileControlSettings.h"

namespace FclLayout {

/** 一次导入的结果：成功时 controls 里是可直接使用的触屏布局 */
struct ImportResult
{
    bool ok = false;          ///< 是否成功解析出至少一个控件
    QString error;            ///< 失败原因（ok 为 false 时有效）
    QString name;             ///< 布局名（FCL 里的 name 字段）
    QString groupName;        ///< 实际采用的布局组名
    QString author;           ///< 作者（可能为空）
    int controllerVersion = 0; ///< FCL 布局格式版本
    QVector<MobileControlSettings::TouchControl> controls;
    QStringList warnings;     ///< 给用户看的提示（忽略了几个组 / 跳过了什么）
};

/**
 * 解析一份 FCL 布局 JSON。
 * 既接受控制器格式（viewGroups），也接受只含 viewGroups 的片段；
 * 早期 FCL 的 mControlDataList 格式会返回明确的错误提示。
 */
ImportResult importLayout(const QByteArray &json);

/** 从本地文件读取并解析（文件读不出来时 error 里写明原因） */
ImportResult importFile(const QString &path);

/**
 * 本机 FCL 的布局目录（安卓上通常是 /storage/emulated/0/FCL/control）。
 * 目录不存在时返回空字符串，调用方据此决定文件对话框从哪里打开。
 */
QString localLayoutDir();

/** FCL 键值（evdev / 鼠标码）→ 方块盒子键名；不支持时返回空字符串 */
QString keyNameForCode(int code);

/** FCL 鼠标键码（1000 左 / 1001 中 / 1002 右 / 1003 上滚 / 1004 下滚） */
bool isMouseCode(int code);

// ── FCL 官方在线布局仓库（FCL-Team/FCL-Controllers） ──

/** 仓库里的一个布局条目（index.json 的一项） */
struct RepoEntry
{
    QString id;
    QString name;
    QString introduction;
    QString lang;   ///< all / zh_CN / en …
    QList<int> devices;    ///< 0 手机 / 1 平板 / 2 其他
    QList<int> categories; ///< 见 RepoCategory::id
};

/** 仓库分类（category.json 的一项） */
struct RepoCategory
{
    int id = 0;
    QString nameZh;
    QString nameEn;
    QString displayName() const { return nameZh.isEmpty() ? nameEn : nameZh; }
};

/** 解析 index.json */
QVector<RepoEntry> parseRepoIndex(const QByteArray &json);

/** 解析 category.json */
QVector<RepoCategory> parseRepoCategories(const QByteArray &json);

/** 仓库根地址：chinaMirror 为 true 时用国内镜像（cnb.cool），否则 GitHub 原始文件 */
QString repoBaseUrl(bool chinaMirror);

/** 布局详情（repo_json/<id>/version.json）里最新版本的下载地址 */
QString repoVersionUrl(bool chinaMirror, const QString &id);

/** 指定版本的布局文件地址 */
QString repoLayoutUrl(bool chinaMirror, const QString &id, int versionCode);

/** 设备标签（手机 / 平板 / 其他） */
QString deviceLabel(int device);

} // namespace FclLayout

#endif // FCLLAYOUT_H
