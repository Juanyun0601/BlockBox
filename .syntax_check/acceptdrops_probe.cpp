#include <QApplication>
#include <QScrollArea>
#include <QWidget>
#include <QDebug>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QScrollArea area;
    area.setWidgetResizable(true);
    QWidget *content = new QWidget;
    area.setWidget(content);
    qDebug() << "area" << area.acceptDrops() << "viewport" << area.viewport()->acceptDrops() << "content" << content->acceptDrops();
    return 0;
}
