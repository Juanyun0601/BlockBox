/**
 * @file   CommandBuilderDialog.cpp
 * @brief  可视化指令拼装器实现
 * @author BlockBox Team
 * @date   2026-11-29
 */

#include "CommandBuilderDialog.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDoubleValidator>
#include <QFrame>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QStackedWidget>
#include <QTimer>
#include <QToolTip>
#include <QVBoxLayout>

#include "utils/CommandAssistant/BlockRegistry.h"
#include "utils/CommandAssistant/CommandCategories.h"
#include "utils/ThemeManager.h"

namespace {

/** @brief 选择器候选（与补全器同一套，但这里直接显示英文形式，拼装零翻译） */
const QStringList kSelectorValues = {QStringLiteral("@s"), QStringLiteral("@p"),
                                     QStringLiteral("@a"), QStringLiteral("@e"),
                                     QStringLiteral("@r")};

const QStringList kSelectorTips = {QStringLiteral("自己"), QStringLiteral("最近的玩家"),
                                   QStringLiteral("所有玩家"), QStringLiteral("所有实体"),
                                   QStringLiteral("随机玩家")};

/** @brief 坐标参数提示词 */
const QString kPosPlaceholder = QStringLiteral("x y z 或 ~ ~ ~");

} // namespace

CommandBuilderDialog::CommandBuilderDialog(CommandDatabase *db, BlockRegistry *blocks,
                                           const CommandContext &ctx, QWidget *parent)
    : QDialog(parent), m_db(db), m_blocks(blocks), m_ctx(ctx)
{
    setObjectName(QStringLiteral("commandBuilderDialog"));
    setWindowTitle(tr("指令拼装器"));
    setModal(true);
    resize(440, 560);
    setMinimumSize(380, 440);

    buildUI();

    // 主题变化时重新渲染预览（预览里的正文色取自 ThemeManager）
    connect(ThemeManager::instance(), &ThemeManager::textColorChanged, this,
            [this]() { if (m_hasCommand) updatePreview(); });
}

void CommandBuilderDialog::buildUI()
{
    m_stack = new QStackedWidget(this);
    m_stack->setObjectName(QStringLiteral("cbStack"));
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    outer->addWidget(m_stack);

    // ==================== 页 0：选指令 ====================
    auto *pickPage = new QWidget(m_stack);
    auto *pickLayout = new QVBoxLayout(pickPage);
    pickLayout->setContentsMargins(10, 10, 10, 10);
    pickLayout->setSpacing(8);

    m_searchEdit = new QLineEdit(pickPage);
    m_searchEdit->setObjectName(QStringLiteral("cbSearch"));
    m_searchEdit->setPlaceholderText(tr("搜索指令：中文名或英文，如 传送 / tp"));
    m_searchEdit->setClearButtonEnabled(true);
    pickLayout->addWidget(m_searchEdit);

    // 分类筛选条（与快捷指令页同款：彩色单字徽章 + 可横向滚动）
    auto *chipBar = new QScrollArea(pickPage);
    chipBar->setObjectName(QStringLiteral("commandChipBar"));
    chipBar->setWidgetResizable(true);
    chipBar->setFixedHeight(34);
    chipBar->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    chipBar->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    chipBar->setFrameShape(QFrame::NoFrame);
    auto *chipHost = new QWidget(chipBar);
    auto *chipLayout = new QHBoxLayout(chipHost);
    chipLayout->setContentsMargins(0, 2, 0, 2);
    chipLayout->setSpacing(6);

    const QStringList categories = CommandCategories::allCategories();
    for (int i = 0; i < categories.size(); ++i) {
        const QString &category = categories.at(i);
        auto *chip = new QPushButton(chipHost);
        chip->setObjectName(QStringLiteral("commandChip"));
        chip->setCheckable(true);
        chip->setCursor(Qt::PointingHandCursor);
        chip->setText(category);
        if (i > 0) {
            chip->setIcon(CommandCategories::badgeIcon(CommandCategories::categoryChar(category),
                                                       CommandCategories::categoryColor(category), 16));
        }
        chipLayout->addWidget(chip);
        m_chips.append(chip);

        connect(chip, &QPushButton::clicked, this, [this, i, categories]() {
            const QString target = (i == 0 || categories.at(i) == m_activeCategory)
                                       ? QString() : categories.at(i);
            for (int j = 0; j < m_chips.size(); ++j) {
                m_chips.at(j)->setChecked(target.isEmpty() ? j == 0 : categories.at(j) == target);
            }
            m_activeCategory = target;
            rebuildCommandList();
        });
    }
    chipLayout->addStretch(1);
    chipBar->setWidget(chipHost);
    m_chips.first()->setChecked(true);
    pickLayout->addWidget(chipBar);

    m_commandList = new QListWidget(pickPage);
    m_commandList->setObjectName(QStringLiteral("cbCommandList"));
    m_commandList->setMouseTracking(true);
    m_commandList->setUniformItemSizes(false);
    pickLayout->addWidget(m_commandList, 1);

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() { rebuildCommandList(); });
    connect(m_commandList, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        const QString english = item->data(Qt::UserRole).toString();
        const auto matched = m_db ? m_db->findCommandByEnglish(english) : std::nullopt;
        if (matched.has_value()) {
            selectCommand(matched.value());
        }
    });

    m_stack->addWidget(pickPage); // index 0

    // ==================== 页 1：拼装 ====================
    auto *buildPage = new QWidget(m_stack);
    auto *buildLayout = new QVBoxLayout(buildPage);
    buildLayout->setContentsMargins(10, 10, 10, 10);
    buildLayout->setSpacing(6);

    auto *header = new QHBoxLayout();
    header->setSpacing(6);
    m_backBtn = new QPushButton(tr("← 返回"), buildPage);
    m_backBtn->setObjectName(QStringLiteral("cbBackBtn"));
    m_backBtn->setCursor(Qt::PointingHandCursor);
    m_commandTitle = new QLabel(buildPage);
    m_commandTitle->setObjectName(QStringLiteral("cbCommandTitle"));
    header->addWidget(m_backBtn);
    header->addWidget(m_commandTitle, 1);
    buildLayout->addLayout(header);

    m_commandDesc = new QLabel(buildPage);
    m_commandDesc->setObjectName(QStringLiteral("cbCommandDesc"));
    m_commandDesc->setWordWrap(true);
    buildLayout->addWidget(m_commandDesc);

    connect(m_backBtn, &QPushButton::clicked, this, [this]() {
        m_stack->setCurrentIndex(0);
        m_hasCommand = false;
        if (m_searchEdit) {
            m_searchEdit->setFocus();
        }
    });

    // 参数表单（可滚动，/execute 这类多参数指令也能放得下）
    m_formScroll = new QScrollArea(buildPage);
    m_formScroll->setObjectName(QStringLiteral("cbFormScroll"));
    m_formScroll->setWidgetResizable(true);
    m_formScroll->setFrameShape(QFrame::NoFrame);
    m_formScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_formHost = new QWidget(m_formScroll);
    m_formLayout = new QVBoxLayout(m_formHost);
    m_formLayout->setContentsMargins(0, 0, 4, 0);
    m_formLayout->setSpacing(8);
    m_formScroll->setWidget(m_formHost);
    buildLayout->addWidget(m_formScroll, 1);

    m_contextHint = new QLabel(buildPage);
    m_contextHint->setObjectName(QStringLiteral("cbContextHint"));
    m_contextHint->setWordWrap(true);
    m_contextHint->setVisible(false);
    buildLayout->addWidget(m_contextHint);

    m_preview = new QLabel(buildPage);
    m_preview->setObjectName(QStringLiteral("cbPreview"));
    m_preview->setWordWrap(true);
    m_preview->setTextFormat(Qt::RichText);
    m_preview->setTextInteractionFlags(Qt::TextSelectableByMouse);
    buildLayout->addWidget(m_preview);

    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(6);
    m_copyBtn = new QPushButton(tr("复制"), buildPage);
    m_copyBtn->setObjectName(QStringLiteral("cbCopyBtn"));
    m_copyBtn->setCursor(Qt::PointingHandCursor);
    m_fillBtn = new QPushButton(tr("填入"), buildPage);
    m_fillBtn->setObjectName(QStringLiteral("cbFillBtn"));
    m_fillBtn->setCursor(Qt::PointingHandCursor);
    btnRow->addWidget(m_fillBtn, 1);
    btnRow->addWidget(m_copyBtn);
    buildLayout->addLayout(btnRow);

    m_copyBtn->setEnabled(false);
    m_fillBtn->setEnabled(false);

    connect(m_copyBtn, &QPushButton::clicked, this, [this]() {
        if (!m_lastAssembled.isEmpty()) {
            QApplication::clipboard()->setText(m_lastAssembled);
            m_copyBtn->setText(tr("已复制"));
            QTimer::singleShot(1200, this, [this]() {
                if (m_copyBtn) {
                    m_copyBtn->setText(tr("复制"));
                }
            });
        }
    });

    connect(m_fillBtn, &QPushButton::clicked, this, [this]() {
        if (m_lastAssembled.isEmpty() || !m_db) {
            return;
        }
        // 中文摘要句：指令中文名 + 各参数原样取值
        QString chinese = m_currentCmd.chinese.isEmpty()
                              ? m_currentCmd.name : m_currentCmd.chinese.first();
        for (const ParamRow &row : m_rows) {
            const QString raw = row.editor->property("builderValue").toString().trimmed();
            if (!raw.isEmpty()) {
                chinese += QStringLiteral(" ") + raw;
            }
        }
        emit commandAssembled(chinese, m_lastAssembled, m_currentCmd.description);
        accept();
    });

    m_stack->addWidget(buildPage); // index 1
    m_stack->setCurrentIndex(0);

    rebuildCommandList();
}

void CommandBuilderDialog::rebuildCommandList()
{
    if (!m_db || !m_commandList) {
        return;
    }

    m_commandList->clear();

    const QString search = m_searchEdit ? m_searchEdit->text().trimmed().toLower() : QString();
    const bool browsing = search.isEmpty();

    // 指令按分类归组：先按分类顺序收集，再统一写入列表
    const QStringList categories = CommandCategories::allCategories();
    QList<QList<CommandInfo>> grouped;
    grouped.reserve(categories.size());
    for (int ci = 0; ci < categories.size(); ++ci) {
        Q_UNUSED(ci);
        QList<CommandInfo> group;
        for (const CommandInfo &cmd : m_db->allCommands()) {
            if (cmd.chinese.isEmpty() || cmd.hidden) {
                continue;
            }
            if (!m_activeCategory.isEmpty()
                && CommandCategories::commandCategory(cmd.name) != m_activeCategory) {
                continue;
            }
            // 搜索匹配：中文名或英文名包含关键字
            if (!browsing) {
                bool hit = cmd.name.toLower().contains(search);
                if (!hit) {
                    for (const QString &alias : cmd.chinese) {
                        if (alias.toLower().contains(search)) {
                            hit = true;
                            break;
                        }
                    }
                }
                if (!hit) {
                    continue;
                }
            }
            group.append(cmd);
        }
        grouped.append(group);
    }

    QSet<QString> seen;
    for (int g = 0; g < grouped.size(); ++g) {
        const QList<CommandInfo> &group = grouped.at(g);
        if (group.isEmpty()) {
            continue;
        }
        // 浏览模式插入分类分组头（不可选中），搜索 / 筛选时给扁平列表
        if (browsing) {
            const QString category = categories.at(g);
            auto *headerItem = new QListWidgetItem(
                CommandCategories::categoryChar(category) + QStringLiteral(" ")
                    + category, m_commandList);
            headerItem->setFlags(Qt::NoItemFlags);
            headerItem->setForeground(CommandCategories::categoryColor(category));
            headerItem->setData(Qt::UserRole + 2, QStringLiteral("header"));
            m_commandList->addItem(headerItem);
        }
        for (const CommandInfo &cmd : group) {
            const QString key = cmd.name.toLower();
            if (seen.contains(key)) {
                continue;
            }
            seen.insert(key);
            const QString category = CommandCategories::commandCategory(cmd.name);
            auto *item = new QListWidgetItem(
                cmd.chinese.first() + QStringLiteral("（") + cmd.name + QStringLiteral("）"),
                m_commandList);
            item->setIcon(CommandCategories::badgeIcon(CommandCategories::categoryChar(category),
                                                       CommandCategories::categoryColor(category), 18));
            item->setData(Qt::UserRole, cmd.name);
            QStringList tip;
            if (!cmd.description.isEmpty()) {
                tip << cmd.description;
            }
            if (!cmd.syntax.isEmpty()) {
                tip << cmd.syntax;
            }
            item->setToolTip(tip.join(QStringLiteral("\n")));
            m_commandList->addItem(item);
        }
    }

    if (m_commandList->count() == 0) {
        auto *empty = new QListWidgetItem(tr("没有匹配的指令，换个关键词试试"), m_commandList);
        empty->setFlags(Qt::NoItemFlags);
        empty->setForeground(QColor(150, 150, 150));
        m_commandList->addItem(empty);
    }
}

void CommandBuilderDialog::selectCommand(const CommandInfo &cmd)
{
    m_currentCmd = cmd;
    m_hasCommand = true;

    // 标题：中文名（英文名）
    m_commandTitle->setText(QStringLiteral("<b>") + cmd.chinese.value(0, cmd.name).toHtmlEscaped()
                            + QStringLiteral("（") + cmd.name + QStringLiteral("）</b>"));
    m_commandDesc->setText(cmd.description.isEmpty() ? cmd.syntax : cmd.description);

    // 上下文可用性提示（版本太低 / OP 不足 / 仅服务端 / 需要插件）
    const QString reason = commandUnavailableReason(cmd, m_ctx.version, m_ctx.opLevel, m_ctx.isServer);
    if (reason.isEmpty()) {
        m_contextHint->setVisible(false);
    } else {
        m_contextHint->setText(tr("⚠ 当前环境可能用不了：%1").arg(reason));
        m_contextHint->setVisible(true);
    }

    // 清空旧表单（整表重建，行后统一补 stretch 压底）
    m_rows.clear();
    while (m_formLayout->count() > 0) {
        QLayoutItem *item = m_formLayout->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    for (const ParamInfo &param : cmd.params) {
        // 参数名行：必填标红星，可选项灰字标注
        auto *nameLabel = new QLabel(m_formHost);
        nameLabel->setObjectName(QStringLiteral("cbParamLabel"));
        QString labelHtml;
        if (param.required) {
            labelHtml += QStringLiteral("<span style='color:#e53935'>＊</span>");
        }
        labelHtml += param.name.toHtmlEscaped();
        if (!param.required) {
            labelHtml += QStringLiteral(" <span style='color:gray'>· 可选</span>");
        }
        nameLabel->setText(labelHtml);
        m_formLayout->addWidget(nameLabel);

        bool defaultsFilled = false;
        QWidget *editor = createParamEditor(param, &defaultsFilled);
        m_formLayout->addWidget(editor);
        m_rows.append(ParamRow{param, editor});

        // 编辑器任何取值变化都重拼一遍
        if (auto *combo = qobject_cast<QComboBox *>(editor)) {
            connect(combo, &QComboBox::currentTextChanged, this, &CommandBuilderDialog::updatePreview);
        } else if (auto *edit = qobject_cast<QLineEdit *>(editor)) {
            connect(edit, &QLineEdit::textChanged, this, &CommandBuilderDialog::updatePreview);
        }

        // 仅有默认值的指令在打开时就能预览完整结果
        if (defaultsFilled) {
            updatePreview();
        }
    }

    m_formLayout->addStretch(1);

    updatePreview();
    m_stack->setCurrentIndex(1);
}

QWidget *CommandBuilderDialog::createParamEditor(const ParamInfo &param, bool *defaultsFilled)
{
    const QString defaultValue = param.defaultValue.value_or(QString());
    QWidget *editor = nullptr;

    if (param.type == QStringLiteral("selector")) {
        auto *combo = new QComboBox(m_formHost);
        combo->setObjectName(QStringLiteral("cbParamEditor"));
        combo->setEditable(true);
        combo->setInsertPolicy(QComboBox::NoInsert);
        for (int i = 0; i < kSelectorValues.size(); ++i) {
            combo->addItem(kSelectorValues.at(i));
            combo->setItemData(i, kSelectorTips.at(i), Qt::ToolTipRole);
        }
        editor = combo;
    } else if (param.type == QStringLiteral("item") || param.type == QStringLiteral("entity")
               || param.type == QStringLiteral("effect") || param.type == QStringLiteral("enchantment")) {
        // 物品 / 实体 / 效果 / 附魔：下拉 + 中文联想（数据量大，交给 QComboBox 自带补全）
        auto *combo = new QComboBox(m_formHost);
        combo->setObjectName(QStringLiteral("cbParamEditor"));
        combo->setEditable(true);
        combo->setInsertPolicy(QComboBox::NoInsert);
        combo->setMaxVisibleItems(12);
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->setMinimumContentsLength(12);
        if (param.type == QStringLiteral("item")) {
            for (const ItemInfo &info : m_db->allItems()) {
                if (!info.chinese.isEmpty()) {
                    combo->addItem(info.chinese.first());
                }
            }
        } else if (param.type == QStringLiteral("entity")) {
            for (const EntityInfo &info : m_db->allEntities()) {
                if (!info.chinese.isEmpty()) {
                    combo->addItem(info.chinese.first());
                }
            }
        } else if (param.type == QStringLiteral("effect")) {
            for (const EffectInfo &info : m_db->allEffects()) {
                if (!info.chinese.isEmpty()) {
                    combo->addItem(info.chinese.first());
                }
            }
        } else {
            for (const EnchantmentInfo &info : m_db->allEnchantments()) {
                if (!info.chinese.isEmpty()) {
                    combo->addItem(info.chinese.first());
                }
            }
        }
        editor = combo;
    } else if (param.type == QStringLiteral("enum")) {
        auto *combo = new QComboBox(m_formHost);
        combo->setObjectName(QStringLiteral("cbParamEditor"));
        combo->setInsertPolicy(QComboBox::NoInsert);
        for (const QString &value : param.candidates) {
            combo->addItem(value);
        }
        combo->setEditable(false);
        editor = combo;
    } else if (param.type == QStringLiteral("block")) {
        auto *combo = new QComboBox(m_formHost);
        combo->setObjectName(QStringLiteral("cbParamEditor"));
        combo->setEditable(true);
        combo->setInsertPolicy(QComboBox::NoInsert);
        combo->setMaxVisibleItems(12);
        if (m_blocks && !m_blocks->allBlocks().isEmpty()) {
            // 方块量大且可能无中文名：显示「中文（英文 ID）」或纯英文
            for (const BlockInfo &block : m_blocks->allBlocks()) {
                if (block.chinese.isEmpty()) {
                    combo->addItem(block.english);
                } else {
                    combo->addItem(block.chinese.first() + QStringLiteral("（") + block.english + QStringLiteral("）"));
                }
            }
        }
        editor = combo;
    } else if (param.type == QStringLiteral("int")) {
        auto *edit = new QLineEdit(m_formHost);
        edit->setObjectName(QStringLiteral("cbParamEditor"));
        edit->setValidator(new QIntValidator(edit));
        edit->setPlaceholderText(tr("整数"));
        editor = edit;
    } else if (param.type == QStringLiteral("float")) {
        auto *edit = new QLineEdit(m_formHost);
        edit->setObjectName(QStringLiteral("cbParamEditor"));
        auto *validator = new QDoubleValidator(edit);
        validator->setNotation(QDoubleValidator::StandardNotation);
        edit->setValidator(validator);
        edit->setPlaceholderText(tr("小数"));
        editor = edit;
    } else if (param.type == QStringLiteral("pos")) {
        auto *edit = new QLineEdit(m_formHost);
        edit->setObjectName(QStringLiteral("cbParamEditor"));
        edit->setPlaceholderText(kPosPlaceholder);
        editor = edit;
    } else if (param.type == QStringLiteral("nbt")) {
        auto *edit = new QLineEdit(m_formHost);
        edit->setObjectName(QStringLiteral("cbParamEditor"));
        edit->setPlaceholderText(tr("NBT，如 {CustomName:'\"名字\"'}"));
        editor = edit;
    } else {
        // string 及未知类型：自由输入
        auto *edit = new QLineEdit(m_formHost);
        edit->setObjectName(QStringLiteral("cbParamEditor"));
        if (param.name.contains(QStringLiteral("文本")) || param.name.contains(QStringLiteral("消息"))) {
            edit->setPlaceholderText(tr("自由文本"));
        }
        editor = edit;
    }

    // 默认值 / 默认选中项
    if (!defaultValue.isEmpty()) {
        if (auto *combo = qobject_cast<QComboBox *>(editor)) {
            int idx = combo->findText(defaultValue, Qt::MatchExactly);
            if (idx >= 0) {
                combo->setCurrentIndex(idx);
            } else if (combo->isEditable()) {
                combo->setEditText(defaultValue);
            }
            *defaultsFilled = true;
        } else if (auto *edit = qobject_cast<QLineEdit *>(editor)) {
            edit->setText(defaultValue);
            *defaultsFilled = true;
        }
    } else if (param.required && param.type == QStringLiteral("selector")) {
        // 必填选择器给个 @s 起步，符合「给自己」的最高频用法
        if (auto *combo = qobject_cast<QComboBox *>(editor)) {
            combo->setCurrentIndex(0);
            *defaultsFilled = true;
        }
    }

    editor->setProperty("builderType", param.type);
    editor->setProperty("builderValue", QString());
    return editor;
}

QString CommandBuilderDialog::resolveValue(const ParamInfo &param, const QString &raw) const
{
    if (!m_db) {
        return raw;
    }

    if (param.type == QStringLiteral("item")) {
        const auto matched = m_db->findItemByChinese(raw);
        return matched.has_value() ? matched->english : raw;
    }
    if (param.type == QStringLiteral("entity")) {
        const auto matched = m_db->findEntityByChinese(raw);
        return matched.has_value() ? matched->english : raw;
    }
    if (param.type == QStringLiteral("effect")) {
        const auto matched = m_db->findEffectByChinese(raw);
        return matched.has_value() ? matched->english : raw;
    }
    if (param.type == QStringLiteral("enchantment")) {
        const auto matched = m_db->findEnchantmentByChinese(raw);
        return matched.has_value() ? matched->english : raw;
    }
    if (param.type == QStringLiteral("block") && m_blocks) {
        // 方块下拉里是「中文（英文 ID）」形式：先按这种形式解析，再按中文精确匹配
        const int paren = raw.indexOf(QStringLiteral("（"));
        if (paren > 0 && raw.endsWith(QStringLiteral("）"))) {
            return raw.mid(paren + 1, raw.size() - paren - 2);
        }
        const QList<BlockInfo> hits = m_blocks->findBlocksByPrefix(raw);
        for (const BlockInfo &block : hits) {
            if (block.chinese.contains(raw)) {
                return block.english;
            }
        }
        return raw;
    }
    return raw;
}

void CommandBuilderDialog::updatePreview()
{
    if (!m_preview || !m_hasCommand) {
        return;
    }

    const QColor textColor = ThemeManager::instance()->currentTextColor();
    const QColor themeColor = ThemeManager::instance()->currentThemeColor();
    const QColor warnColor(0xd3, 0x2f, 0x2f);

    QString html;
    QString english;
    bool missingRequired = false;

    html += QStringLiteral("<span style='color:%1;font-weight:600'>/%2</span>")
                .arg(themeColor.name(QColor::HexRgb), m_currentCmd.name.toHtmlEscaped());
    english = QStringLiteral("/") + m_currentCmd.name;

    for (const ParamRow &row : m_rows) {
        QWidget *editor = row.editor;
        QString raw;
        if (auto *combo = qobject_cast<QComboBox *>(editor)) {
            raw = combo->currentText();
        } else if (auto *edit = qobject_cast<QLineEdit *>(editor)) {
            raw = edit->text();
        }
        raw = raw.trimmed();
        editor->setProperty("builderValue", raw);

        if (raw.isEmpty() && row.param.defaultValue.has_value()
            && !row.param.defaultValue->isEmpty()) {
            raw = row.param.defaultValue.value();
            // 回写默认值让「填入」的中文摘要句带上它
            editor->setProperty("builderValue", raw);
        }

        if (raw.isEmpty()) {
            if (row.param.required) {
                missingRequired = true;
                html += QStringLiteral(" <span style='color:%1'>&lt;%2&gt;</span>")
                            .arg(warnColor.name(QColor::HexRgb), row.param.name.toHtmlEscaped());
            }
            continue; // 可选参数留空直接跳过
        }

        const QString resolved = resolveValue(row.param, raw);
        english += QStringLiteral(" ") + resolved;

        // 按类型着色：选择器蓝、数值橙、枚举灰蓝、其余正文色
        QColor tokenColor = textColor;
        if (row.param.type == QStringLiteral("selector")) {
            tokenColor = QColor(0x21, 0x96, 0xF3);
        } else if (row.param.type == QStringLiteral("int")
                   || row.param.type == QStringLiteral("float")
                   || row.param.type == QStringLiteral("pos")) {
            tokenColor = QColor(0xFF, 0x98, 0x00);
        } else if (row.param.type == QStringLiteral("enum")) {
            tokenColor = QColor(0x60, 0x7D, 0x8B);
        }
        html += QStringLiteral(" <span style='color:%1'>%2</span>")
                    .arg(tokenColor.name(QColor::HexRgb), resolved.toHtmlEscaped());
    }

    m_preview->setText(html);
    m_lastAssembled = missingRequired ? QString() : english;
    if (m_fillBtn) {
        m_fillBtn->setEnabled(!missingRequired);
        m_fillBtn->setToolTip(missingRequired
                                  ? tr("带 < > 的必填参数还没填，填好才能填入主窗口")
                                  : QString());
    }
    if (m_copyBtn) {
        m_copyBtn->setEnabled(!missingRequired);
    }
}
