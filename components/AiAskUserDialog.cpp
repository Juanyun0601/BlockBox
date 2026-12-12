#include "AiAskUserDialog.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>

AiAskUserDialog::AiAskUserDialog(const QString &question, const QStringList &options,
                                 const QString &defaultValue, bool allowOther, QWidget *parent)
    : AppDialogBase(parent)
    , m_inputEdit(nullptr)
    , m_card(nullptr)
{
    setObjectName(QStringLiteral("aiAskUserDialog"));
    setWindowTitle(tr("AI 提问"));

    initUI(question, options, defaultValue, allowOther);
}

void AiAskUserDialog::initUI(const QString &question, const QStringList &options,
                             const QString &defaultValue, bool allowOther)
{
    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // 卡片名以 Card 结尾：AppDialogBase 靠它找到居中内容区（点外部遮罩关闭、
    // 屏幕放不下时自动套滚动区都依赖这个约定）
    m_card = new QWidget(this);
    m_card->setObjectName(QStringLiteral("aiAskUserCard"));
    m_card->setMinimumWidth(420);
    m_card->setMaximumWidth(560);

    QVBoxLayout *cardLayout = new QVBoxLayout(m_card);
    cardLayout->setContentsMargins(24, 22, 24, 20);
    cardLayout->setSpacing(12);

    // 标题行：提问图标 + 标题
    QHBoxLayout *titleRow = new QHBoxLayout();
    titleRow->setContentsMargins(0, 0, 0, 0);
    titleRow->setSpacing(10);

    QLabel *iconLabel = new QLabel(QStringLiteral("AI"), m_card);
    iconLabel->setObjectName(QStringLiteral("aiAskUserIcon"));
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setFixedSize(30, 30);
    titleRow->addWidget(iconLabel, 0, Qt::AlignVCenter);

    // 标题沿用「AI 提问」这条已有翻译，不新增待翻译文案
    QLabel *titleLabel = new QLabel(tr("AI 提问"), m_card);
    titleLabel->setObjectName(QStringLiteral("aiAskUserTitle"));
    titleLabel->setWordWrap(true);
    titleRow->addWidget(titleLabel, 1);
    cardLayout->addLayout(titleRow);

    // 问题正文
    QLabel *questionLabel = new QLabel(question.trimmed(), m_card);
    questionLabel->setObjectName(QStringLiteral("aiQuestionText"));
    questionLabel->setWordWrap(true);
    questionLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    questionLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    cardLayout->addWidget(questionLabel);

    // 输入框：没有选项（自由输入）或允许「其他答案」时出现
    const bool needInput = options.isEmpty() || allowOther;
    if (needInput)
    {
        m_inputEdit = new QLineEdit(m_card);
        m_inputEdit->setObjectName(QStringLiteral("aiQuestionInput"));
        m_inputEdit->setText(defaultValue);
        m_inputEdit->setPlaceholderText(tr("在此输入您的回答..."));
        m_inputEdit->setMinimumHeight(34);
        cardLayout->addWidget(m_inputEdit);
    }

    // 选项按钮：点一下即回答
    if (!options.isEmpty())
    {
        QWidget *optionsBox = new QWidget(m_card);
        optionsBox->setObjectName(QStringLiteral("aiQuestionOptionsBox"));
        QVBoxLayout *optionsLayout = new QVBoxLayout(optionsBox);
        optionsLayout->setContentsMargins(0, 0, 0, 0);
        optionsLayout->setSpacing(8);

        int optionCount = 0;
        for (const QString &option : options)
        {
            const QString text = option.trimmed();
            if (text.isEmpty())
                continue;
            ++optionCount;
            QPushButton *btn = new QPushButton(text, optionsBox);
            btn->setObjectName(QStringLiteral("aiQuestionOptionBtn"));
            btn->setCursor(Qt::PointingHandCursor);
            btn->setMinimumHeight(34);
            btn->setAutoDefault(false);
            optionsLayout->addWidget(btn);
            connect(btn, &QPushButton::clicked, this, [this, text]() { submit(text); });
        }

        // 选项太多时卡片会顶出屏幕，这里把选项区自身封顶、内部滚动
        if (optionCount > 6)
        {
            QScrollArea *scroll = new QScrollArea(m_card);
            scroll->setObjectName(QStringLiteral("aiQuestionOptionsScroll"));
            scroll->setWidgetResizable(true);
            scroll->setFrameShape(QFrame::NoFrame);
            scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
            scroll->setMaximumHeight(34 * 6 + 8 * 5 + 8);
            scroll->setWidget(optionsBox);
            cardLayout->addWidget(scroll);
        }
        else
        {
            cardLayout->addWidget(optionsBox);
        }

        // 既给了选项又允许自由输入：补一个「用输入的文本回答」
        if (m_inputEdit)
        {
            QPushButton *useInputBtn = new QPushButton(tr("使用上方输入的文本"), m_card);
            useInputBtn->setObjectName(QStringLiteral("aiQuestionUseInputBtn"));
            useInputBtn->setCursor(Qt::PointingHandCursor);
            useInputBtn->setMinimumHeight(34);
            useInputBtn->setAutoDefault(false);
            cardLayout->addWidget(useInputBtn);
            connect(useInputBtn, &QPushButton::clicked, this,
                    [this]() { submit(m_inputEdit->text().trimmed()); });
        }
    }

    // 底部按钮行：取消常驻；只有输入场景才需要「确定」（有选项时点选项即回答）
    QHBoxLayout *buttonRow = new QHBoxLayout();
    buttonRow->setContentsMargins(0, 4, 0, 0);
    buttonRow->setSpacing(10);
    buttonRow->addStretch();

    QPushButton *cancelBtn = new QPushButton(tr("取消"), m_card);
    cancelBtn->setObjectName(QStringLiteral("aiQuestionCancelBtn"));
    cancelBtn->setCursor(Qt::PointingHandCursor);
    cancelBtn->setMinimumHeight(34);
    cancelBtn->setAutoDefault(false);
    buttonRow->addWidget(cancelBtn);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);

    if (needInput && options.isEmpty())
    {
        QPushButton *confirmBtn = new QPushButton(tr("确定"), m_card);
        confirmBtn->setObjectName(QStringLiteral("aiQuestionConfirmBtn"));
        confirmBtn->setCursor(Qt::PointingHandCursor);
        confirmBtn->setMinimumHeight(34);
        confirmBtn->setAutoDefault(false);
        confirmBtn->setDefault(true);
        buttonRow->addWidget(confirmBtn);
        connect(confirmBtn, &QPushButton::clicked, this,
                [this]() { submit(m_inputEdit->text().trimmed()); });
    }

    cardLayout->addLayout(buttonRow);
    rootLayout->addWidget(m_card, 0, Qt::AlignCenter);

    if (m_inputEdit)
    {
        // 回车即提交；输入框先拿到焦点，直接就能打字
        connect(m_inputEdit, &QLineEdit::returnPressed, this,
                [this]() { submit(m_inputEdit->text().trimmed()); });
        QTimer::singleShot(0, m_inputEdit, [this]() {
            if (m_inputEdit && m_inputEdit->isVisible())
            {
                m_inputEdit->setFocus(Qt::OtherFocusReason);
                m_inputEdit->selectAll();
            }
        });
    }
}

void AiAskUserDialog::submit(const QString &answer)
{
    m_answer = answer;
    accept();
}
