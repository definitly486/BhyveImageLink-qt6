
#include <QApplication>
#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QFileInfo>
#include <QFile>
#include <QSettings>
#include <QDialog>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QDir>
#include <QScreen>
#include <QRect>
#include <QProcess>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow()
    {
        setWindowTitle("Bhyve Image Link");
        resize(560, 340);

        settings = new QSettings(
            "BhyveTools",
            "BhyveImageLink"
        );

        destination = settings->value(
            "destination",
            "/bhyve/linux/linux.img"
        ).toString();

        auto *central = new QWidget(this);
        auto *layout = new QVBoxLayout(central);

        titleLabel = new QLabel(
            "<b>Bhyve Image Link</b>"
        );

        sourceLabel = new QLabel(
            "Исходный файл: не выбран"
        );
        sourceLabel->setWordWrap(true);
        sourceLabel->setTextFormat(Qt::PlainText);
        sourceLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

        destinationLabel = new QLabel;
        destinationLabel->setWordWrap(true);
        destinationLabel->setTextFormat(Qt::PlainText);
        destinationLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

        auto *selectButton = new QPushButton(
            "Выбрать IMG файл"
        );

        auto *settingsButton = new QPushButton(
            "Настройки"
        );

        auto *refreshButton = new QPushButton("Обновить состояние ссылки");
        auto *rebootButton = new QPushButton("Перезагрузиться в Linux");
        auto *exitButton = new QPushButton(
            "Выход"
        );

        layout->addWidget(titleLabel);
        layout->addSpacing(10);
        layout->addWidget(sourceLabel);
        layout->addWidget(destinationLabel);
        layout->addSpacing(10);
        layout->addWidget(selectButton);
        layout->addWidget(refreshButton);
        layout->addWidget(rebootButton);

        auto *buttons = new QHBoxLayout;
        buttons->addWidget(settingsButton);
        buttons->addWidget(exitButton);

        layout->addLayout(buttons);

        setCentralWidget(central);

        updateDestinationLabel();

        connect(selectButton, &QPushButton::clicked,
                this, &MainWindow::selectImage);

        connect(settingsButton, &QPushButton::clicked,
                this, &MainWindow::openSettings);

        connect(refreshButton, &QPushButton::clicked, this, &MainWindow::updateDestinationLabel);
        connect(rebootButton, &QPushButton::clicked, this, &MainWindow::rebootToLinux);
        connect(exitButton, &QPushButton::clicked,
                this, &QWidget::close);
    }

private slots:

    void selectImage()
    {
        QString file = QFileDialog::getOpenFileName(
            this,
            "Выберите IMG образ",
            QDir::homePath(),
            "IMG files (*.img);;All files (*)"
        );

        if (file.isEmpty())
            return;

        QFileInfo sourceInfo(file);

        if (!sourceInfo.exists() || !sourceInfo.isFile()) {
            QMessageBox::warning(
                this,
                "Ошибка",
                "Выбранный файл не существует."
            );
            return;
        }

        QString source = sourceInfo.absoluteFilePath();

        if (source == QFileInfo(destination).absoluteFilePath()) {
            QMessageBox::warning(this, "Ошибка", "Источник и путь ссылки совпадают.");
            return;
        }
        QFileInfo destinationInfo(destination);

        // Проверяем существующий объект назначения.
        if (destinationInfo.isSymLink()) {
            // Удаляем старую символическую ссылку.
            if (!QFile::remove(destination)) {
                QMessageBox::critical(
                    this,
                    "Ошибка",
                    "Не удалось удалить старую ссылку:\n" +
                    destination
                );
                return;
            }
        }
        else if (destinationInfo.exists()) {
            QMessageBox::warning(
                this,
                "Предупреждение",
                "По указанному пути находится не символическая ссылка.\n"
                "Файл не будет удалён:\n" + destination
            );
            return;
        }

        // Проверяем каталог назначения.
        QFileInfo dirInfo(
            QFileInfo(destination).absolutePath()
        );

        if (!dirInfo.exists() || !dirInfo.isDir()) {
            QMessageBox::critical(
                this,
                "Ошибка",
                "Каталог назначения не существует:\n" +
                dirInfo.absoluteFilePath()
            );
            return;
        }

        // Создаём символическую ссылку.
        if (!QFile::link(source, destination)) {
            QMessageBox::critical(
                this,
                "Ошибка",
                "Не удалось создать символическую ссылку.\n\n"
                "Возможно, недостаточно прав доступа."
            );
            return;
        }

        updateDestinationLabel();

        QMessageBox::information(
            this,
            "Готово",
            "Символическая ссылка успешно создана.\n\n"
            "Источник:\n" + source +
            "\n\nНазначение:\n" + destination
        );
    }

    void openSettings()
    {
        QDialog dialog(this);
        dialog.setWindowTitle("Настройки");

        auto *layout = new QVBoxLayout(&dialog);

        layout->addWidget(
            new QLabel("Путь символической ссылки:")
        );

        auto *pathEdit = new QLineEdit(destination);

        auto *browseButton = new QPushButton("Обзор...");

        auto *pathLayout = new QHBoxLayout;
        pathLayout->addWidget(pathEdit);
        pathLayout->addWidget(browseButton);

        layout->addLayout(pathLayout);

        auto *buttonBox = new QDialogButtonBox(
            QDialogButtonBox::Save |
            QDialogButtonBox::Cancel
        );

        layout->addWidget(buttonBox);

        connect(browseButton, &QPushButton::clicked,
                &dialog, [&]() {
            QString path = QFileDialog::getSaveFileName(
                &dialog,
                "Путь ссылки",
                pathEdit->text(),
                "IMG files (*.img);;All files (*)"
            );

            if (!path.isEmpty())
                pathEdit->setText(path);
        });

        connect(buttonBox, &QDialogButtonBox::accepted,
                &dialog, &QDialog::accept);

        connect(buttonBox, &QDialogButtonBox::rejected,
                &dialog, &QDialog::reject);

        if (dialog.exec() != QDialog::Accepted)
            return;

        QString newPath = pathEdit->text().trimmed();

        if (newPath.isEmpty()) {
            QMessageBox::warning(
                this,
                "Ошибка",
                "Путь не может быть пустым."
            );
            return;
        }

        destination = QDir::cleanPath(
            QFileInfo(newPath).absoluteFilePath()
        );

        settings->setValue("destination", destination);

        updateDestinationLabel();
    }

private:

    void updateDestinationLabel()
    {
        destinationLabel->setText("Путь ссылки:\n" + destination);
        QFileInfo info(destination);
        if (!info.isSymLink()) {
            sourceLabel->setText(info.exists()
                ? "Состояние: обычный файл или каталог, не ссылка."
                : "Состояние: ссылка не создана.");
            return;
        }
        const QString target = info.symLinkTarget();
        sourceLabel->setText("Ссылка указывает на:\n" + target +
            (QFileInfo(target).isFile() ? "\nСостояние: образ доступен."
                                        : "\nСостояние: целевой файл недоступен."));
    }

    void rebootToLinux()
    {
        if (QMessageBox::question(this, "Перезагрузка в Linux",
                "Переключиться в Linux и перезагрузить компьютер?") != QMessageBox::Yes)
            return;
        auto *button = qobject_cast<QPushButton *>(sender());
        if (button) button->setEnabled(false);
        auto *process = new QProcess(this);
        auto *stage = new int(0);
        auto fail = [this, process, button](const QString &reason) {
            if (process->property("handled").toBool()) return;
            process->setProperty("handled", true);
            if (button) button->setEnabled(true);
            QMessageBox::critical(this, "Ошибка", reason);
            process->deleteLater();
        };
        connect(process, &QProcess::errorOccurred, this,
                [fail](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart || error == QProcess::Crashed)
                fail("Не удалось выполнить doas. Проверьте установку и права.");
        });
        connect(process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
                this, [process, stage, button, fail](int code, QProcess::ExitStatus status) {
            if (process->property("handled").toBool()) return;
            if (status != QProcess::NormalExit || code != 0) {
                fail("Команда завершилась с кодом " + QString::number(code) +
                     ".\n" + QString::fromLocal8Bit(process->readAllStandardError()));
                return;
            }
            if (*stage == 0) {
                *stage = 1;
                process->start("doas", {"reboot"});
            } else {
                if (button) button->setEnabled(true);
                process->deleteLater();
            }
        });
        process->start("doas", {"switch_vm", "on"});
    }

    QLabel *titleLabel;
    QLabel *sourceLabel;
    QLabel *destinationLabel;

    QSettings *settings;

    QString destination;
};

#include "main.moc"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QApplication::setApplicationName("BhyveImageLink");
    QApplication::setOrganizationName("BhyveTools");

    MainWindow window;
    window.show();
 // Центрируем окно на экране.
    if (QScreen *screen = window.screen()) {
        QRect frame = window.frameGeometry();
        frame.moveCenter(screen->availableGeometry().center());
        window.move(frame.topLeft());
    }
    return app.exec();
}
