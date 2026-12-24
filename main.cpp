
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

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow()
    {
        setWindowTitle("Bhyve Image Link");
        resize(480, 230);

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

        destinationLabel = new QLabel;
        destinationLabel->setWordWrap(true);

        auto *selectButton = new QPushButton(
            "Выбрать IMG файл"
        );

        auto *settingsButton = new QPushButton(
            "Настройки"
        );

        auto *exitButton = new QPushButton(
            "Выход"
        );

        layout->addWidget(titleLabel);
        layout->addSpacing(10);
        layout->addWidget(sourceLabel);
        layout->addWidget(destinationLabel);
        layout->addSpacing(10);
        layout->addWidget(selectButton);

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

        sourceLabel->setText(
            "Исходный файл:\n" + source
        );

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
        destinationLabel->setText(
            "Путь ссылки:\n" + destination
        );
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
