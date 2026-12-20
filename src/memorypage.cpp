#include "pages.h"
#include "memory.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QColor>
#include <memory>
#include <vector>

QWidget *createMemoryPage() {
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);

    // Row of inputs.
    QHBoxLayout *topLayout = new QHBoxLayout;
    QLineEdit *refsEdit = new QLineEdit("1 2 3 4 1 2 5 1 2 3 4 5");
    QSpinBox *framesBox = new QSpinBox;
    framesBox->setRange(1, 10);
    framesBox->setValue(3);
    QComboBox *algoBox = new QComboBox;
    algoBox->addItems({"FIFO", "LRU", "Optimal", "Clock"});
    QPushButton *runButton = new QPushButton("Run");
    QPushButton *nextButton = new QPushButton("Next");

    topLayout->addWidget(new QLabel("Pages:"));
    topLayout->addWidget(refsEdit, 1);
    topLayout->addWidget(new QLabel("Frames:"));
    topLayout->addWidget(framesBox);
    topLayout->addWidget(algoBox);
    topLayout->addWidget(runButton);
    topLayout->addWidget(nextButton);

    QLabel *result = new QLabel("Press 'Run' to simulate page replacement.");
    QTableWidget *table = new QTableWidget;
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addLayout(topLayout);
    layout->addWidget(result);
    layout->addWidget(table, 1);

    auto currentrefs = std::make_shared<MemResult>();
    auto shown = std::make_shared<int>(0);

    // Reads the inputs and runs the simulation.
    auto simulate = [=]() {
        std::vector<int> refs;
        const QStringList refStrings = refsEdit->text().split(' ', Qt::SkipEmptyParts);
        for (const QString &refStr : refStrings) {
            refs.push_back(refStr.toInt());
        }
        PageAlgo algo = static_cast<PageAlgo>(algoBox->currentIndex());
        *currentrefs = simulatePages(algo, refs, framesBox->value());
    };

    // Draw the first `visible` steps into the table.
    auto draw = [=](int visible) {
        const MemResult &resultData = *currentrefs;
        int rows = resultData.steps.empty() ? 0 : static_cast<int>(resultData.steps[0].frames.size());
        table->clear();
        table->setRowCount(rows + 1);
        table->setColumnCount(visible);

        QStringList headers;
        for (int c = 0; c < visible; c++) {
            headers << QString::number(resultData.steps[c].ref);
        }
        table->setHorizontalHeaderLabels(headers);

        QStringList rowNames;
        for(int f = 0; f < rows; f++) {
            rowNames << QString("frames %1").arg(f + 1);
        }
        rowNames <<"Result";
        table->setVerticalHeaderLabels(rowNames);

        int faults = 0, hits = 0;
        for (int c = 0; c < visible; c++) {
            const PageStep &step = resultData.steps[c];
            for (int f = 0; f < rows; f++) {
                QString text = (step.frames[f] == -1) ? "" : QString::number(step.frames[f]);
                QTableWidgetItem *item = new QTableWidgetItem(text);
                item->setTextAlignment(Qt::AlignCenter);
                if (f == step.replacedIndex) {
                    item->setBackground(QColor(160, 60, 60));
                }
                table->setItem(f, c, item);
            }
            QTableWidgetItem *resultItem = new QTableWidgetItem(step.fault ? "Fault" : "Hit");
            resultItem->setTextAlignment(Qt::AlignCenter);
            resultItem->setForeground(step.fault ? QColor(255, 120, 120) : QColor(120, 220, 120));
            table->setItem(rows, c, resultItem);
            if (step.fault) {
                faults++;
            } else {
                hits++;
            }
        }
        table->horizontalHeader()->setDefaultSectionSize(56);
        result->setText(QString("Steps: %1 of %2, Faults: %3, Hits: %4").arg(visible).arg(resultData.steps.size()).arg(faults).arg(hits));
    };

    // Run: Show everything at once
    QObject::connect(runButton, &QPushButton::clicked, page, [=]() {
        simulate();
        *shown = static_cast<int>(currentrefs->steps.size());
        draw(*shown);
    });

    // Next: Reveal one more reference; start over after the last one.
    QObject::connect(nextButton, &QPushButton::clicked, page, [=]() {
        if (currentrefs->steps.empty() || *shown >= static_cast<int>(currentrefs->steps.size())) {
            simulate();
            *shown = 0;
        }
        if (currentrefs->steps.empty()) {
            draw(0);
            return;
        }
        (*shown)++;
        draw(*shown);
    });

    return page;

}