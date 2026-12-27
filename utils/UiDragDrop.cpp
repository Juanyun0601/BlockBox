#include "UiDragDrop.h"

#include <QColor>
#include <QDataStream>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QIODevice>
#include <QMimeData>
#include <QPainter>
#include <QPixmap>

#include "utils/ThemeManager.h"

namespace {

const char *const kMimeType = "application/x-blockbox-ui-item";

} // namespace

UiDropIndicator::UiDropIndicator(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("uiDropIndicator"));
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    hide();
}

void UiDropIndicator::showLine(const QRect &rect)
{
    if (rect.width() <= 0 || rect.height() <= 0) {
        hideLine();
        return;
    }
    setGeometry(rect);
    show();
    raise();
}

void UiDropIndicator::hideLine()
{
    hide();
}

void UiDropIndicator::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QColor color = ThemeManager::instance()->currentThemeColor();
    if (!color.isValid())
        color = QColor(QStringLiteral("#10B981"));
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 1.5, 1.5);
}

namespace UiDragDrop
{

const char *mimeType()
{
    return kMimeType;
}

QMimeData *makeMimeData(const QString &kind, const QString &id, const QString &parent)
{
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    stream << kind << id << parent;
    auto *data = new QMimeData();
    data->setData(QString::fromLatin1(kMimeType), bytes);
    // 不要额外放 text/uri-list：主窗口的「万能拖」会把它当成拖进来的文件/文本，
    // 弹出文件拖放覆盖层。界面编辑的拖拽只应该被自己的 drop 目标识别。
    return data;
}

bool parseMimeData(const QMimeData *data, Payload *out)
{
    if (!data || !out || !data->hasFormat(QString::fromLatin1(kMimeType)))
        return false;
    QByteArray bytes = data->data(QString::fromLatin1(kMimeType));
    QDataStream stream(&bytes, QIODevice::ReadOnly);
    stream >> out->kind >> out->id >> out->parent;
    return !out->id.isEmpty();
}

void startDrag(QWidget *source, const QString &kind, const QString &id,
               const QString &parent, const QPoint &hotSpot)
{
    if (!source || id.isEmpty())
        return;

    QDrag drag(source);
    drag.setMimeData(makeMimeData(kind, id, parent));

    QPixmap pixmap = source->grab();
    if (!pixmap.isNull()) {
        QPoint effectiveHotSpot = hotSpot;
        if (pixmap.width() > 360) {
            const qreal scale = 360.0 / qreal(pixmap.width());
            pixmap = pixmap.scaledToWidth(360, Qt::SmoothTransformation);
            if (effectiveHotSpot.x() >= 0)
                effectiveHotSpot = QPoint(qRound(effectiveHotSpot.x() * scale),
                                          qRound(effectiveHotSpot.y() * scale));
        }
        if (effectiveHotSpot.x() < 0 || effectiveHotSpot.y() < 0)
            effectiveHotSpot = QPoint(pixmap.width() / 2, pixmap.height() / 2);
        drag.setPixmap(pixmap);
        drag.setHotSpot(effectiveHotSpot);
    }

    drag.exec(Qt::MoveAction);
}

int verticalInsertionIndex(const QList<QWidget *> &items, int y)
{
    for (int i = 0; i < items.size(); ++i) {
        QWidget *widget = items.at(i);
        if (!widget)
            continue;
        if (y < widget->geometry().center().y())
            return i;
    }
    return items.size();
}

FlowDropTarget flowDropTarget(const QList<QWidget *> &items, const QPoint &pos)
{
    FlowDropTarget target;
    target.index = 0;
    target.after = false;
    if (items.isEmpty())
        return target;

    int best = -1;
    qint64 bestDistance = -1;
    for (int i = 0; i < items.size(); ++i) {
        QWidget *widget = items.at(i);
        if (!widget)
            continue;
        const QRect rect = widget->geometry();
        const QPoint center = rect.center();
        const qint64 dx = qint64(pos.x()) - center.x();
        const qint64 dy = qint64(pos.y()) - center.y();
        const qint64 distance = dx * dx + dy * dy;
        if (bestDistance < 0 || distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    if (best < 0)
        return target;

    target.index = best;
    QWidget *widget = items.at(best);
    target.after = widget && pos.x() > widget->geometry().center().x();
    return target;
}

int flowInsertionIndex(const FlowDropTarget &target)
{
    return target.index + (target.after ? 1 : 0);
}

QRect verticalIndicatorRect(const QList<QWidget *> &items, int insertionIndex,
                            const QRect &fallback)
{
    if (items.isEmpty())
        return QRect();

    QWidget *first = items.first();
    QWidget *last = items.last();
    QRect result;
    const int x1 = first ? first->geometry().left() : fallback.left();
    const int x2 = last ? last->geometry().right() : fallback.right();
    int y = 0;
    if (insertionIndex <= 0) {
        y = first ? first->geometry().top() : fallback.top();
    } else if (insertionIndex >= items.size()) {
        y = last ? last->geometry().bottom() : fallback.bottom();
    } else {
        QWidget *before = items.at(insertionIndex - 1);
        QWidget *after = items.at(insertionIndex);
        const QRect a = before ? before->geometry() : QRect();
        const QRect b = after ? after->geometry() : QRect();
        y = (a.bottom() + b.top()) / 2;
    }
    result = QRect(x1, y - 1, qMax(1, x2 - x1 + 1), 3);
    return result;
}

QRect flowIndicatorRect(const QList<QWidget *> &items,
                        const FlowDropTarget &target, const QRect &fallback)
{
    if (items.isEmpty())
        return QRect();

    int index = target.index;
    if (index < 0)
        index = 0;
    if (index >= items.size())
        index = items.size() - 1;
    QWidget *widget = items.at(index);
    if (!widget)
        return QRect();

    const QRect rect = widget->geometry();
    int x = target.after ? rect.right() + 4 : rect.left() - 4;
    if (fallback.isValid())
        x = qBound(fallback.left() + 1, x, fallback.right() - 1);
    const int y1 = rect.top();
    const int y2 = rect.bottom();
    return QRect(x - 1, y1, 3, qMax(1, y2 - y1 + 1));
}

} // namespace UiDragDrop
