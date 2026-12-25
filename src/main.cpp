#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QHBoxLayout>
#include <QListWidget>
#include <QStackedWidget>
#include <QLabel>
#include "pages.h"
#include "theme.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyleSheet(appStyleSheet());

    QMainWindow window;
    window.setWindowTitle("KernelForge");
    window.resize(1000, 650);

    QWidget *central = new QWidget;
    QHBoxLayout *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Sidebar on the left
    QListWidget *sidebar = new QListWidget;
    sidebar->setFixedWidth(180);
    sidebar->addItem("Terminal");
    sidebar->addItem("CPU Scheduler");
    sidebar->addItem("Memory Manager");
    sidebar->setCurrentRow(0);

    // Pages on the right (placeholders for now)
    QStackedWidget *pages = new QStackedWidget;
    pages->addWidget(createTerminalPage());
    pages->addWidget(new QLabel("CPU Scheduler Page"));
    pages->addWidget(createMemoryPage());

    // Clicking a sidebar item shows the matching page
    QObject::connect(sidebar, &QListWidget::currentRowChanged, pages, &QStackedWidget::setCurrentIndex);

    layout->addWidget(sidebar);
    layout->addWidget(pages, 1);
    window.setCentralWidget(central);
    window.show();

    return app.exec();
}
