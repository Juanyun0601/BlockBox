/**
 * @file   ProjectionPreviewCache.h
 * @brief  投影预览 / 材料清单共用的临时取回工具
 * @author BlockBox Team
 * @date   2026-12-20
 *
 * 「资源 > 投影」各来源的详情页都在下载卡里提供「投影预览」和「材料列表」：
 * 不先让用户保存文件，点按钮时把投影取回到系统临时目录，再交给预览 / 材料弹窗。
 * 同一份投影取回一次就行，下次点按钮直接用缓存。
 */
#pragma once

#include <QString>
#include <functional>

namespace ProjectionPreviewCache {

using ProgressFn = std::function<void(qint64 received, qint64 total)>;
using DoneFn = std::function<void()>;
using FailFn = std::function<void(const QString &message, int httpStatus)>;
using CancelFn = std::function<void()>;
using ReadyFn = std::function<void(const QString &cachePath)>;

/**
 * @brief 来源自己的下载入口
 *
 * 参数顺序与 ShimuProjectionApi / RedenSchematicApi / BuildSchematicsApi
 * 的下载函数一致：目标路径、进度、完成、失败、取消。
 */
using StartFn = std::function<QString(const QString &targetPath, ProgressFn progress, DoneFn done,
                                      FailFn fail, CancelFn cancelled)>;

/** 一份投影在本机的缓存路径（扩展名保留，预览按后缀判断格式） */
QString cachePath(const QString &sourceKey, const QString &fileName);

/** 已经缓存好、能用的投影路径；还没缓存或文件为空时返回空 */
QString readyPath(const QString &sourceKey, const QString &fileName);

/**
 * @brief 取回一份投影到临时缓存
 *
 * 已有缓存时直接回调 ready；否则调用 start 下载，下载成功后回调 ready。
 * 失败时回调 fail，并带上来源给的说明与状态码。
 * 这里的 ready / fail 只会回调其中一个，且最多一次。
 */
void fetch(const QString &sourceKey, const QString &fileName, const StartFn &start,
           const ProgressFn &progress, const ReadyFn &ready, const FailFn &fail);

} // namespace ProjectionPreviewCache
