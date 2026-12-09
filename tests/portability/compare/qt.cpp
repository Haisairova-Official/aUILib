#include <QApplication>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QThread>
#include <QVBoxLayout>
#include "scan.h"

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QWidget window;
    window.setWindowTitle("TeaGFX / Qt");
    window.resize(680, 560);
    QVBoxLayout box(&window);
    auto run = new QPushButton("预览");
    auto path = [&](const char *label) {
        auto row = new QHBoxLayout;
        auto field = new QLineEdit;
        auto button = new QPushButton("选择");
        button->setFocusPolicy(Qt::NoFocus);
        row->addWidget(new QLabel(label));
        row->addWidget(field);
        row->addWidget(button);
        box.addLayout(row);
        QObject::connect(field, &QLineEdit::returnPressed, run, &QPushButton::click);
        QObject::connect(button, &QPushButton::clicked, &window, [&, field]() {
            auto dir = QFileDialog::getExistingDirectory(&window, "选择");
            if (!dir.isEmpty()) field->setText(dir);
        });
        return field;
    };
    auto source = path("源目录");
    auto output = path("输出目录");
    auto progress = new QProgressBar;
    auto log = new QPlainTextEdit;
    log->setReadOnly(true);
    box.addWidget(run);
    box.addWidget(progress);
    box.addWidget(log);
    progress->setValue(0);
    QThread *worker = nullptr;
    QObject::connect(run, &QPushButton::clicked, &window, [&]() {
        if (worker) return;
        auto job = std::make_shared<Scan>();
        qstrncpy(job->source, source->text().toUtf8().constData(), sizeof job->source);
        qstrncpy(job->output, output->text().toUtf8().constData(), sizeof job->output);
        run->setEnabled(false);
        progress->setValue(10);
        worker = QThread::create([job]() { scan_paths(job.get()); });
        QObject::connect(worker, &QThread::finished, &window, [&, job]() {
            log->clear();
            for (int i = 0; i < job->count; ++i) log->appendPlainText(job->lines[i]);
            log->appendPlainText(job->error ? "路径错误" : "预览完成，未写入文件");
            progress->setValue(job->error ? 0 : 100);
            run->setEnabled(true);
            worker->deleteLater();
            worker = nullptr;
            report_scan(job.get());
        });
        worker->start();
    });
    source->setFocus();
    window.show();
    int rc = app.exec();
    if (worker) {
        worker->wait();
        delete worker;
    }
    return rc;
}
