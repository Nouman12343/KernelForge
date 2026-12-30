#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QListWidget>
#include <QStackedWidget>
#include <QLabel>
#include <QProxyStyle>
#include "pages.h"
#include "theme.h"
#include "icons.h"

class CompactSidebarStyle : public QProxyStyle {
public:
    int pixelMetric(QStyle::PixelMetric metric, const QStyleOption *option = nullptr,
                    const QWidget *widget = nullptr) const override {
        if (metric == QStyle::PM_FocusFrameHMargin)
            return 1;

        return QProxyStyle::pixelMetric(metric, option, widget);
    }
};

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
    QProxyStyle *sidebarStyle = new CompactSidebarStyle;
    sidebarStyle->setParent(sidebar);
    sidebar->setStyle(sidebarStyle);
    sidebar->setIconSize(QSize(16, 16));
    sidebar->addItem(new QListWidgetItem(makeButtonIcon("terminal"), "Terminal"));
    sidebar->addItem(new QListWidgetItem(makeButtonIcon("cpu"), "CPU Scheduler"));
    sidebar->addItem(new QListWidgetItem(makeButtonIcon("database"), "Memory Manager"));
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

    // Thin divider lines and the small section label
    QFrame *headerLine = new QFrame;
    headerLine->setObjectName("divider");
    headerLine->setFixedHeight(1);
    QFrame *footerLine = new QFrame;
    footerLine->setObjectName("divider");
    footerLine->setFixedHeight(1);

    QLabel *sectionLabel = new QLabel("SIMULATORS");
    sectionLabel->setObjectName("sectionLabel");
    sectionLabel->setContentsMargins(20, 16, 20, 4);

    QPushButton * helpButton = new QPushButton("Help");
    QPushButton * aboutButton = new QPushButton("About");
    helpButton->setObjectName("sideButton");
    aboutButton->setObjectName("sideButton");
    helpButton->setIcon(makeButtonIcon("help"));
    aboutButton->setIcon(makeButtonIcon("info"));
    helpButton->setIconSize(QSize(18, 18));
    aboutButton->setIconSize(QSize(18, 18));
    QVBoxLayout *footerLayout = new QVBoxLayout;
    footerLayout->setContentsMargins(8, 8, 8, 12);
    footerLayout->addWidget(helpButton);
    footerLayout->addWidget(aboutButton);

    // Help: Short guide to the app
    QObject::connect(helpButton, &QPushButton::clicked, &window, [&window]() {
        QMessageBox::information(&window, "Help",
        "<b>Terminal</b><br>"
        "Type a command and press Enter. Up and Down browse earlier commands. "
        "cd changes the folder. Ctrl+C stops a running command. "
        "Clear and Copy all are in the menu next to the + button.<br><br>"
        "<b>Memory Manager</b><br>"
        "Enter page numbers separated by spaces, choose the number of frames and an algorithm "
        "(FIFO, LRU, Optimal or Clock). Run shows every step at once, Next shows one step per click, "
        "and Belady Check plots FIFO faults for 1 to 10 frames.<br><br>"
        "<b>CPU Scheduler</b><br>"
        "In progress.");
    });

    leftLayout->addLayout(headerLayout);
    leftLayout->addWidget(headerLine);
    leftLayout->addWidget(sectionLabel);
    leftLayout->addWidget(sidebar, 1);
    leftLayout->addWidget(footerLine);
    leftLayout->addLayout(footerLayout);

    // About: App name, version and team
    QObject::connect(aboutButton, &QPushButton::clicked, &window, [&window]() {
        QMessageBox::about(&window, "About KernelForge",
        "<b>KernelForge</b> v1.0.0<br>"
        "A desktop app that demonstrates operating system concepts: "
        "process execution, CPU scheduling and memory page replacement.<br><br>"
        "Built with C++17 and Qt 6 (Widgets).<br>");
    });

    layout->addWidget(leftPanel);
    layout->addWidget(pages, 1);
    window.setCentralWidget(central);
    window.show();

    return app.exec();
}
