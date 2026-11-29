/**
 * @file   CommandBuilderDialog.h
 * @brief  可视化指令拼装器（选指令 → 按参数类型点选/填写 → 实时预览英文指令）
 * @author BlockBox Team
 * @date   2026-11-29
 *
 * 面向不想背指令格式的用户：像填表一样逐个参数点选（下拉枚举、选择器、
 * 物品/实体/效果中文联想、坐标框），底部实时拼出可直接执行的英文指令。
 * 全部参数取值与编辑器形态由指令数据库的 params 元数据驱动，
 * 指令不可用（版本 / OP / 服务端限制）时给出提示但保留拼装能力。
 */

#ifndef COMMANDBUILDERDIALOG_H
#define COMMANDBUILDERDIALOG_H

#include <QDialog>
#include <QList>
#include <QString>

#include "utils/CommandAssistant/CommandDatabase.h"
#include "utils/CommandAssistant/CommandTranslator.h"

class BlockRegistry;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QScrollArea;
class QStackedWidget;
class QVBoxLayout;
class QWidget;

/**
 * @brief 可视化指令拼装对话框
 *
 * 两页式：0 = 选指令页（分类筛选 + 搜索 + 指令列表），1 = 拼装页
 * （按参数类型的编辑器表单 + 着色实时预览）。拼好后通过 commandAssembled
 * 交给调用方回填输入/输出框。
 */
class CommandBuilderDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @param db     指令数据库指针（调用方保证生命周期，至少覆盖对话框存续期）
     * @param blocks 方块注册表指针（可为 nullptr，此时 block 参数退化为自由输入）
     * @param ctx    当前游戏上下文（版本 / OP / 服务端），用于可用性提示
     */
    explicit CommandBuilderDialog(CommandDatabase *db, BlockRegistry *blocks,
                                  const CommandContext &ctx, QWidget *parent = nullptr);

signals:
    /**
     * @brief 拼装完成并点击「填入」
     * @param chineseSentence 中文摘要句（回填输入框，便于继续微调）
     * @param englishCommand  拼好的英文指令（回填输出框，可直接复制 / 注入）
     * @param description     指令描述（tooltip 用）
     */
    void commandAssembled(const QString &chineseSentence, const QString &englishCommand,
                          const QString &description);

private:
    void buildUI();
    /** @brief 按当前分类筛选 + 搜索词重建指令列表（浏览模式带分类分组头） */
    void rebuildCommandList();
    /** @brief 进入拼装页并按指令参数生成编辑器表单 */
    void selectCommand(const CommandInfo &cmd);
    /** @brief 单个参数编辑器：下拉 / 联想输入 / 数值框，按类型分派 */
    QWidget *createParamEditor(const ParamInfo &param, bool *defaultsFilled);
    /** @brief 重新拼装并刷新底部预览（编辑器任何改动都触发） */
    void updatePreview();
    /** @brief 把编辑器里的中文说法解析成英文 ID（物品 / 实体 / 效果 / 附魔 / 方块） */
    QString resolveValue(const ParamInfo &param, const QString &raw) const;

    CommandDatabase *m_db = nullptr;
    BlockRegistry *m_blocks = nullptr;
    CommandContext m_ctx;
    CommandInfo m_currentCmd;
    bool m_hasCommand = false;

    // ---- 选指令页 ----
    QLineEdit *m_searchEdit = nullptr;
    QListWidget *m_commandList = nullptr;
    QList<QPushButton *> m_chips;
    QString m_activeCategory;

    // ---- 拼装页 ----
    QStackedWidget *m_stack = nullptr;
    QLabel *m_commandTitle = nullptr;
    QLabel *m_commandDesc = nullptr;
    QScrollArea *m_formScroll = nullptr;
    QWidget *m_formHost = nullptr;
    QVBoxLayout *m_formLayout = nullptr;
    QPushButton *m_backBtn = nullptr;

    /** @brief 一行参数：元数据 + 对应编辑器 */
    struct ParamRow
    {
        ParamInfo param;
        QWidget *editor = nullptr;
    };
    QList<ParamRow> m_rows;

    QLabel *m_preview = nullptr;       ///< 实时预览（富文本着色）
    QLabel *m_contextHint = nullptr;   ///< 上下文不可用提示行
    QPushButton *m_fillBtn = nullptr;  ///< 填入主窗口
    QPushButton *m_copyBtn = nullptr;  ///< 复制到剪贴板
    QString m_lastAssembled;           ///< 最近一次拼装的英文指令（复制按钮用）
};

#endif // COMMANDBUILDERDIALOG_H
