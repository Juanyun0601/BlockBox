#include "components/SurveyPopup.h"

#include "utils/ForumAccountService.h"
#include "utils/StyleKit.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>

namespace
{

QLabel *makeMutedLabel(const QString &text)
{
    auto *label = new QLabel(text);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    label->setStyleSheet(StyleKit::mutedLabel());
    return label;
}

/** 多行文本框自己截断：QPlainTextEdit 没有 maxLength */
void enforceTextLimit(QPlainTextEdit *edit, int limit)
{
    if (!edit || limit <= 0 || edit->toPlainText().size() <= limit)
        return;
    const int position = edit->textCursor().position();
    QSignalBlocker blocker(edit);
    edit->setPlainText(edit->toPlainText().left(limit));
    QTextCursor cursor = edit->textCursor();
    cursor.setPosition(qMin(position, limit));
    edit->setTextCursor(cursor);
}

} // namespace

SurveyPopup::SurveyPopup(const QJsonObject &survey, const QString &clientId, QWidget *host)
    : QWidget(host ? host->window() : nullptr)
    , m_host(host ? host->window() : nullptr)
    , m_surveyId(survey.value(QStringLiteral("id")).toInt())
    , m_updatedAt(static_cast<qint64>(survey.value(QStringLiteral("updated_at")).toDouble()))
    , m_clientId(clientId)
{
    setObjectName(QStringLiteral("surveyPopupRoot"));
    setAttribute(Qt::WA_TranslucentBackground, true);
    setStyleSheet(QStringLiteral("QWidget#surveyPopupRoot { background: transparent; border: none; }"));

    buildUi(survey);

    if (m_host)
        m_host->installEventFilter(this);
    if (qApp)
        qApp->installEventFilter(this);
}

SurveyPopup::~SurveyPopup()
{
    if (m_host)
        m_host->removeEventFilter(this);
    if (qApp)
        qApp->removeEventFilter(this);
}

void SurveyPopup::buildUi(const QJsonObject &survey)
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(14, 14, 14, 14);
    rootLayout->setSpacing(0);

    auto *card = new QFrame;
    card->setObjectName(QStringLiteral("surveyPopupCard"));
    card->setAttribute(Qt::WA_StyledBackground, true);
    card->setStyleSheet(StyleKit::resolve(
        QStringLiteral("QFrame#surveyPopupCard { background-color: @BG_CARD@; border: 1px solid @BORDER_STRONG@;"
                       " border-radius: 14px; }")));
    auto *shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(28);
    shadow->setOffset(0, 8);
    shadow->setColor(QColor(0, 0, 0, 90));
    card->setGraphicsEffect(shadow);
    rootLayout->addWidget(card);

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 13, 16, 14);
    layout->setSpacing(8);

    // 顶部：标签 + 题数 + 关闭
    auto *head = new QHBoxLayout;
    head->setContentsMargins(0, 0, 0, 0);
    head->setSpacing(8);

    auto *tag = new QLabel(QStringLiteral("📋 问卷调研"));
    tag->setStyleSheet(StyleKit::chip(QStringLiteral("@PRIMARY_BG@"), QStringLiteral("@TEXT_ACCENT@")));
    head->addWidget(tag, 0, Qt::AlignVCenter);

    const QJsonArray questions = survey.value(QStringLiteral("questions")).toArray();
    head->addWidget(makeMutedLabel(QStringLiteral("共 %1 题").arg(questions.size())), 0, Qt::AlignVCenter);
    head->addStretch(1);

    m_closeButton = new QPushButton(QStringLiteral("×"));
    m_closeButton->setFixedSize(28, 28);
    m_closeButton->setCursor(Qt::PointingHandCursor);
    m_closeButton->setToolTip(QStringLiteral("稍后再说（24 小时内不再提醒）"));
    m_closeButton->setStyleSheet(StyleKit::resolve(
        QStringLiteral("QPushButton { border: none; background: transparent; color: @TEXT_TERTIARY@;"
                       " font-size: 20px; font-weight: 600; padding: 0; border-radius: 8px; }"
                       "QPushButton:hover { color: @TEXT_PRIMARY@; background-color: @BG_HOVER@; }")));
    head->addWidget(m_closeButton, 0, Qt::AlignVCenter);
    layout->addLayout(head);

    auto *title = new QLabel(survey.value(QStringLiteral("title")).toString());
    title->setWordWrap(true);
    title->setTextFormat(Qt::PlainText);
    title->setStyleSheet(StyleKit::resolve(
        QStringLiteral("QLabel { color: @TEXT_PRIMARY@; font-size: 17px; font-weight: 700;"
                       " background: transparent; border: none; }")));
    layout->addWidget(title);

    const QString description = survey.value(QStringLiteral("description")).toString().trimmed();
    if (!description.isEmpty())
    {
        auto *desc = new QLabel(description);
        desc->setWordWrap(true);
        desc->setTextFormat(Qt::PlainText);
        desc->setStyleSheet(StyleKit::resolve(
            QStringLiteral("QLabel { color: @TEXT_SECONDARY@; font-size: 13px; background: transparent;"
                           " border: none; }")));
        layout->addWidget(desc);
    }

    // 题目区：题目多的时候只滚动中间这一块，标题和提交按钮始终看得到
    m_scroll = new QScrollArea;
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setStyleSheet(QStringLiteral("QScrollArea { background: transparent; border: none; }"));
    m_scroll->viewport()->setAutoFillBackground(false);
    m_scroll->viewport()->setStyleSheet(QStringLiteral("background: transparent;"));

    auto *content = new QWidget;
    content->setObjectName(QStringLiteral("surveyQuestionsHost"));
    content->setStyleSheet(QStringLiteral("QWidget#surveyQuestionsHost { background: transparent; }"));
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 2, 4, 2);
    contentLayout->setSpacing(10);

    const QString blockStyle = StyleKit::resolve(
        QStringLiteral("QFrame#surveyQuestionBlock { background-color: @BG_MUTED@;"
                       " border: 1px solid @BORDER_LIGHT@; border-radius: 10px; }"));
    const QString questionLabelStyle = StyleKit::resolve(
        QStringLiteral("QLabel { color: @TEXT_PRIMARY@; font-size: 13px; font-weight: 600;"
                       " background: transparent; border: none; }"));
    const QString numberLabelStyle = StyleKit::resolve(
        QStringLiteral("QLabel { color: @TEXT_TERTIARY@; font-size: 11px;"
                       " background: transparent; border: none; }"));
    const QString descLabelStyle = StyleKit::resolve(
        QStringLiteral("QLabel { color: @TEXT_SECONDARY@; font-size: 12px;"
                       " background: transparent; border: none; }"));
    const QString starStyle = StyleKit::resolve(
        QStringLiteral("QPushButton { border: none; background: transparent; color: @TEXT_DISABLED@;"
                       " font-size: 22px; padding: 0; }"
                       "QPushButton:hover { color: @WARNING_TEXT@; }"
                       "QPushButton:checked { color: @WARNING_TEXT@; }"));

    for (int index = 0; index < questions.size(); ++index)
    {
        const QJsonObject question = questions[index].toObject();
        const QString type = question.value(QStringLiteral("type")).toString();
        const QString questionTitle = question.value(QStringLiteral("title")).toString();
        const QString questionDesc = question.value(QStringLiteral("description")).toString().trimmed();
        const bool required = question.value(QStringLiteral("required")).toBool();
        const QJsonArray options = question.value(QStringLiteral("options")).toArray();
        const int maxLength = question.value(QStringLiteral("max_length")).toInt();

        auto *block = new QFrame;
        block->setObjectName(QStringLiteral("surveyQuestionBlock"));
        block->setAttribute(Qt::WA_StyledBackground, true);
        block->setStyleSheet(blockStyle);
        auto *blockLayout = new QVBoxLayout(block);
        blockLayout->setContentsMargins(12, 10, 12, 11);
        blockLayout->setSpacing(6);

        auto *number = new QLabel(QStringLiteral("第 %1 题").arg(index + 1));
        number->setTextFormat(Qt::PlainText);
        number->setStyleSheet(numberLabelStyle);
        blockLayout->addWidget(number);

        QString promptText = questionTitle.toHtmlEscaped();
        if (required)
        {
            promptText += QStringLiteral(" <span style=\"color:%1\">*</span>")
                              .arg(StyleKit::resolve(QStringLiteral("@DANGER_TEXT@")));
        }
        auto *prompt = new QLabel(promptText);
        prompt->setTextFormat(Qt::RichText);
        prompt->setWordWrap(true);
        prompt->setStyleSheet(questionLabelStyle);
        blockLayout->addWidget(prompt);

        if (!questionDesc.isEmpty())
        {
            auto *desc = new QLabel(questionDesc);
            desc->setWordWrap(true);
            desc->setTextFormat(Qt::PlainText);
            desc->setStyleSheet(descLabelStyle);
            blockLayout->addWidget(desc);
        }

        QuestionInput input;
        input.id = question.value(QStringLiteral("id")).toString();
        input.type = type;
        input.title = questionTitle;
        input.required = required;
        input.anchor = block;

        if (type == QLatin1String("single"))
        {
            auto *group = new QButtonGroup(block);
            group->setExclusive(true);
            for (int optionIndex = 0; optionIndex < options.size(); ++optionIndex)
            {
                auto *radio = new QRadioButton(options[optionIndex].toString(), block);
                radio->setToolTip(options[optionIndex].toString());
                group->addButton(radio, optionIndex);
                blockLayout->addWidget(radio);
            }
            input.singleGroup = group;
        }
        else if (type == QLatin1String("multiple"))
        {
            for (int optionIndex = 0; optionIndex < options.size(); ++optionIndex)
            {
                auto *check = new QCheckBox(options[optionIndex].toString(), block);
                check->setToolTip(options[optionIndex].toString());
                input.checks.append(check);
                blockLayout->addWidget(check);
            }
        }
        else if (type == QLatin1String("rating"))
        {
            auto *row = new QHBoxLayout;
            row->setContentsMargins(0, 0, 0, 0);
            row->setSpacing(2);

            auto *group = new QButtonGroup(block);
            group->setExclusive(true);
            for (int star = 1; star <= 5; ++star)
            {
                auto *button = new QPushButton(QStringLiteral("★"), block);
                button->setCheckable(true);
                button->setCursor(Qt::PointingHandCursor);
                button->setFixedSize(34, 32);
                button->setStyleSheet(starStyle);
                button->setToolTip(QStringLiteral("%1 星").arg(star));
                group->addButton(button, star);
                row->addWidget(button);
            }
            auto *valueLabel = makeMutedLabel(QStringLiteral("点击星星评分"));
            row->addSpacing(6);
            row->addWidget(valueLabel, 0, Qt::AlignVCenter);
            row->addStretch(1);
            QObject::connect(group, &QButtonGroup::idClicked, this, [valueLabel](int id) {
                valueLabel->setText(QStringLiteral("%1 星").arg(id));
            });
            input.ratingGroup = group;
            blockLayout->addLayout(row);
        }
        else if (type == QLatin1String("textarea"))
        {
            auto *edit = new QPlainTextEdit(block);
            edit->setPlaceholderText(QStringLiteral("写在这里"));
            edit->setFixedHeight(88);
            edit->setStyleSheet(StyleKit::resolve(
                QStringLiteral("QPlainTextEdit { font-size: 13px; padding: 8px 10px;"
                               " border: 1px solid @BORDER_STRONG@; border-radius: 6px;"
                               " background-color: @BG_CARD@; color: @TEXT_PRIMARY@; }"
                               "QPlainTextEdit:focus { border: 1px solid @PRIMARY@; }")));
            const int limit = maxLength > 0 ? maxLength : 2000;
            QObject::connect(edit, &QPlainTextEdit::textChanged, this,
                             [edit, limit]() { enforceTextLimit(edit, limit); });
            input.textEdit = edit;
            blockLayout->addWidget(edit);
            blockLayout->addWidget(makeMutedLabel(QStringLiteral("最多 %1 个字").arg(limit)));
        }
        else
        {
            // 未知题型按单行文本兜底，老接口以后加新题型也不会把弹窗弄坏
            auto *edit = new QLineEdit(block);
            edit->setPlaceholderText(QStringLiteral("写在这里"));
            const int limit = maxLength > 0 ? maxLength : 500;
            edit->setMaxLength(limit);
            edit->setStyleSheet(StyleKit::lineEdit());
            input.lineEdit = edit;
            blockLayout->addWidget(edit);
            blockLayout->addWidget(makeMutedLabel(QStringLiteral("最多 %1 个字").arg(limit)));
        }

        m_inputs.append(input);
        contentLayout->addWidget(block);
    }

    contentLayout->addStretch(1);
    m_scroll->setWidget(content);
    layout->addWidget(m_scroll, 1);

    m_error = new QLabel;
    m_error->setWordWrap(true);
    m_error->setTextFormat(Qt::PlainText);
    m_error->setVisible(false);
    m_error->setStyleSheet(StyleKit::dangerLabel());
    layout->addWidget(m_error);

    auto *actions = new QHBoxLayout;
    actions->setContentsMargins(0, 2, 0, 0);
    actions->setSpacing(8);
    m_laterButton = new QPushButton(QStringLiteral("稍后再说"));
    m_laterButton->setCursor(Qt::PointingHandCursor);
    m_laterButton->setStyleSheet(StyleKit::ghostButton());
    actions->addWidget(m_laterButton, 0, Qt::AlignVCenter);
    actions->addStretch(1);

    m_submitButton = new QPushButton(QStringLiteral("提交问卷"));
    m_submitButton->setCursor(Qt::PointingHandCursor);
    m_submitButton->setStyleSheet(StyleKit::primaryButton());
    m_submitButton->setMinimumWidth(112);
    actions->addWidget(m_submitButton, 0, Qt::AlignVCenter);
    layout->addLayout(actions);

    connect(m_closeButton, &QPushButton::clicked, this, &SurveyPopup::dismiss);
    connect(m_laterButton, &QPushButton::clicked, this, &SurveyPopup::dismiss);
    connect(m_submitButton, &QPushButton::clicked, this, &SurveyPopup::submit);
}

void SurveyPopup::showAtCorner()
{
    if (!m_host)
        return;
    reposition();
    show();
    raise();
}

void SurveyPopup::reposition()
{
    if (!m_host)
        return;
    const int hostWidth = m_host->width();
    const int hostHeight = m_host->height();
    if (hostWidth <= 0 || hostHeight <= 0)
        return;

    int width = qMin(480, hostWidth - 32);
    if (width > hostWidth - 8)
        width = qMax(180, hostWidth - 8);
    width = qMax(180, width);

    int height = qMin(qMax(360, 250 + m_inputs.size() * 78), 600);
    const int maxHeight = qMax(180, hostHeight - 32);
    height = qMin(height, maxHeight);
    height = qMax(180, height);

    // 桌面在窗口内容区的右下角；窗口很窄时自动贴住可用宽度，不露到外面
    const int x = qMax(8, hostWidth - width - 16);
    const int y = qMax(8, hostHeight - height - 16);
    setGeometry(x, y, width, height);
}

void SurveyPopup::setBusy(bool busy)
{
    m_busy = busy;
    if (m_scroll)
        m_scroll->setEnabled(!busy);
    if (m_submitButton)
    {
        m_submitButton->setEnabled(!busy);
        m_submitButton->setText(busy ? QStringLiteral("正在提交…") : QStringLiteral("提交问卷"));
    }
    if (m_laterButton)
        m_laterButton->setEnabled(!busy);
    if (m_closeButton)
        m_closeButton->setEnabled(!busy);
}

void SurveyPopup::showError(const QString &message)
{
    if (!m_error)
        return;
    m_error->setText(message);
    m_error->setVisible(!message.isEmpty());
}

void SurveyPopup::submit()
{
    if (m_busy || m_finished)
        return;

    QJsonArray answers;
    for (int index = 0; index < m_inputs.size(); ++index)
    {
        const QuestionInput &input = m_inputs[index];
        QJsonValue value;
        bool answered = false;

        if (input.type == QLatin1String("single"))
        {
            const int picked = input.singleGroup ? input.singleGroup->checkedId() : -1;
            if (picked >= 0)
            {
                value = picked;
                answered = true;
            }
        }
        else if (input.type == QLatin1String("multiple"))
        {
            QJsonArray picked;
            for (int i = 0; i < input.checks.size(); ++i)
            {
                if (input.checks[i]->isChecked())
                    picked.append(i);
            }
            if (!picked.isEmpty())
            {
                value = picked;
                answered = true;
            }
        }
        else if (input.type == QLatin1String("rating"))
        {
            const int picked = input.ratingGroup ? input.ratingGroup->checkedId() : -1;
            if (picked >= 1)
            {
                value = picked;
                answered = true;
            }
        }
        else if (input.type == QLatin1String("textarea"))
        {
            const QString text = input.textEdit ? input.textEdit->toPlainText().trimmed() : QString();
            if (!text.isEmpty())
            {
                value = text;
                answered = true;
            }
        }
        else
        {
            const QString text = input.lineEdit ? input.lineEdit->text().trimmed() : QString();
            if (!text.isEmpty())
            {
                value = text;
                answered = true;
            }
        }

        if (!answered)
        {
            if (input.required)
            {
                showError(QStringLiteral("第 %1 题「%2」还没有完成").arg(index + 1).arg(input.title));
                if (m_scroll && input.anchor)
                    m_scroll->ensureWidgetVisible(input.anchor, 0, 16);
                return;
            }
            continue;
        }

        QJsonObject answer;
        answer.insert(QStringLiteral("id"), input.id);
        answer.insert(QStringLiteral("value"), value);
        answers.append(answer);
    }

    showError(QString());
    QJsonObject body;
    body.insert(QStringLiteral("client_id"), m_clientId);
    body.insert(QStringLiteral("answers"), answers);
    setBusy(true);

    QPointer<SurveyPopup> self(this);
    ForumAccountService::instance()->sendJson(
        QByteArrayLiteral("POST"),
        QStringLiteral("/api/app/surveys/%1/responses").arg(m_surveyId), body,
        [self](const QJsonObject &) {
            if (!self)
                return;
            if (self->m_submitButton)
                self->m_submitButton->setText(QStringLiteral("已提交，感谢你的反馈"));
            self->showError(QString());
            QTimer::singleShot(850, self, [self]() {
                if (self)
                    self->finishAsSubmitted();
            });
        },
        [self](const QString &message, int status) {
            if (!self)
                return;
            if (status == 409)
            {
                // 服务端说这份问卷已经交过：不再让用户重复填，按已提交收尾
                self->showError(message.isEmpty()
                                    ? QStringLiteral("你已经提交过这份问卷了，感谢你的反馈")
                                    : message);
                if (self->m_submitButton)
                    self->m_submitButton->setText(QStringLiteral("已提交过"));
                QTimer::singleShot(900, self, [self]() {
                    if (self)
                        self->finishAsSubmitted();
                });
                return;
            }
            self->setBusy(false);
            self->showError(message.isEmpty() ? QStringLiteral("提交失败，稍后再试") : message);
        });
}

void SurveyPopup::finishAsSubmitted()
{
    if (m_finished)
        return;
    m_finished = true;
    emit submitted(m_surveyId, m_updatedAt);
}

void SurveyPopup::dismiss()
{
    if (m_finished || m_busy)
        return;
    m_finished = true;
    hide();
    emit dismissed(m_surveyId, m_updatedAt);
}

bool SurveyPopup::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_host && event->type() == QEvent::Resize)
    {
        reposition();
        return QWidget::eventFilter(watched, event);
    }

    // 安卓返回键 / Esc：问卷弹窗开着、宿主窗口在最前面且没有别的模态框时先收问卷
    if (event->type() == QEvent::KeyPress && isVisible())
    {
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        const bool isEscape = keyEvent->key() == Qt::Key_Escape || keyEvent->key() == Qt::Key_Back;
        if (isEscape && !QApplication::activeModalWidget() && window()
            && window()->isActiveWindow())
        {
            dismiss();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
