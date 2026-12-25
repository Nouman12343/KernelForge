#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QPushButton>
#include <QFrame>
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

    // Left panel: App name on top, page list in the middle, Help and About at the bottom
    QFrame *leftPanel = new QFrame;
    leftPanel->setObjectName("leftPanel");
    leftPanel->setFixedWidth(220);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(0);

    QLabel *appName = new QLabel("KernelForge");
    appName->setObjectName("appName");
    QLabel *appVersion = new QLabel("v1.0.0");
    appVersion->setObjectName("appVersion");
    QVBoxLayout *headerLayout = new QVBoxLayout;
    headerLayout->setContentsMargins(20, 18, 20, 14);
    headerLayout->setSpacing(2);
    headerLayout->addWidget(appName);
    headerLayout->addWidget(appVersion);

    QPushButton * helpButton = new QPushButton("Help");
    QPushButton * aboutButton = new QPushButton("About");
    helpButton->setObjectName("sideButton");
    aboutButton->setObjectName("sideButton");
    QVBoxLayout *footerLayout = new QVBoxLayout;
    footerLayout->setContentsMargins(8, 8, 8, 12);
    footerLayout->addWidget(helpButton);
    footerLayout->addWidget(aboutButton);

    leftLayout->addLayout(headerLayout);
    leftLayout->addWidget(sidebar, 1);
    leftLayout->addLayout(footerLayout);

    layout->addWidget(leftPanel);
    layout->addWidget(pages, 1);
    window.setCentralWidget(central);
    window.show();

    return app.exec();
}
