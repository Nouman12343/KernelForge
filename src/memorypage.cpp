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
#include <QPainter>
#include <algorithm>
#include <memory>
#include <vector>

// Simple line chart: FIFO page faults against the number of frames
class BeladyChart : public QWidget {
public: 
    std::vector<int> data; // data[i] = faults with (i + 1) frames

    explicit BeladyChart(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(220);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor(30, 30, 30));

        if (data.empty()) {
            p.setPen(QColor(150, 150, 150));
            p.drawText(rect(), Qt::AlignCenter, "Press Belady Check");
            return;
        }

        const int left = 50, right = 20, top = 35, bottom = 35;
        const int w = width() - left - right;
        const int h = height() - top - bottom;
        const int n = static_cast<int>(data.size());
        const int maxV = std::max(1, *std::max_element(data.begin(), data.end()));
        
        auto px = [&](int i) {
            return left + (n > 1 ? i * w / (n - 1) : w / 2);
        };

        auto py = [&](int v) {
            return top + h - v * h / maxV;
        };

        // Title and axes
        p.setPen(Qt::white);
        p.drawText(left, 20, "FIFO page faults vs number of frames (red = faults increased)");
        p.setPen(QColor(120, 120, 120));
        p.drawLine(left, top, left, top + h);
        p.drawLine(left, top + h, left + w, top + h);
        p.drawText(5, top + 5, QString::number(maxV));
        p.drawText(5, top + h, "0");

        // Lines between points (Red where faults went up)
        for (int i = 1; i < n; i++) {
            bool rise = data[i] > data[i - 1];
            p.setPen(QPen(rise ? QColor(230, 90, 90) : QColor(90, 160, 230), 2));
            p.drawLine(px(i - 1), py(data[i - 1]), px(i), py(data[i]));
        }

        // Points, values and frame numbers
        for (int i = 0; i < n; i++) {
            p.setPen(Qt::NoPen);
            p.setBrush(Qt::white);
            p.drawEllipse(QPoint(px(i), py(data[i])), 4, 4);
            p.setPen(Qt::white);
            p.drawText(px(i) - 6, py(data[i]) - 8, QString::number(data[i]));
            p.drawText(px(i) - 4, top + h + 18, QString::number(i + 1));      
        }
        p.setPen(QColor(150, 150, 150));
        p.drawText(left + w / 2 - 25, top + h + 32, "Frames");
    }

};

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
    QPushButton *beladyButton = new QPushButton("Belady Check");

    topLayout->addWidget(new QLabel("Pages:"));
    topLayout->addWidget(refsEdit, 1);
    topLayout->addWidget(new QLabel("Frames:"));
    topLayout->addWidget(framesBox);
    topLayout->addWidget(algoBox);
    topLayout->addWidget(runButton);
    topLayout->addWidget(nextButton);
    topLayout->addWidget(beladyButton);

    QLabel *result = new QLabel("Press 'Run' to simulate page replacement.");
    QTableWidget *table = new QTableWidget;
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addLayout(topLayout);
    layout->addWidget(result);
    layout->addWidget(table, 1);
    BeladyChart *chart = new BeladyChart;
    layout->addWidget(chart);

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

    // Belady Check: FIFO faults for 1..10 frames, drawn as a chart
    QObject::connect(beladyButton, &QPushButton::clicked, page, [=]() {
        std::vector<int> refs;
        const QStringList refStrings = refsEdit->text().split(' ', Qt::SkipEmptyParts);
        for (const QString &refStr : refStrings) {
            refs.push_back(refStr.toInt());
        }
        chart->data = beladyCurve(refs, 10);
        chart->update();
    });

    return page;

}