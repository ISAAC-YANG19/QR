#include "QRTool.h"
#include "QrGenerator.h"
#include "./ui_QRTool.h"

#include <QFileDialog>
#include <QMessageBox>
#include <QPixmap>
#include <QSignalBlocker>

QRTool::QRTool(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::QRTool)
{
    ui->setupUi(this);

    // 先设置窗口标题，让用户知道这个程序是做什么的。
    setWindowTitle(tr("生成二维码"));
    resize(1100, 760);

    // 给纠错等级下拉框补上内部数据。
    // UI 文件只保存了显示文字，真正生成二维码时要读取这里的 0/1/2/3。
    ui->errorCorrectionCombo->setItemData(0, 0);
    ui->errorCorrectionCombo->setItemData(1, 1);
    ui->errorCorrectionCombo->setItemData(2, 2);
    ui->errorCorrectionCombo->setItemData(3, 3);
    ui->errorCorrectionCombo->setCurrentIndex(3);

    // 默认先禁用保存按钮，生成二维码以后再打开。
    ui->saveButton->setEnabled(false);

    // 让大小滑杆和数字输入框保持同步。
    connect(ui->sizeSlider, &QSlider::valueChanged, this, [this](int value) {
        const QSignalBlocker blocker(ui->sizeSpinBox);
        ui->sizeSpinBox->setValue(value);
    });
    connect(ui->sizeSpinBox, &QSpinBox::valueChanged, this, [this](int value) {
        const QSignalBlocker blocker(ui->sizeSlider);
        ui->sizeSlider->setValue(value);
    });

    // 点击“生成”按钮时调用 generateQrCode。
    connect(ui->generateButton, &QPushButton::clicked,
            this, &QRTool::generateQrCode);

    // 点击“保存 PNG”按钮时调用 saveQrCode。
    connect(ui->saveButton, &QPushButton::clicked,
            this, &QRTool::saveQrCode);

    // 程序启动后自动生成一次预览，避免窗口一片空白。
    //generateQrCode();

    // 这一段是窗口整体样式，主要模仿你给的参考图：
    // 深色背景、圆角面板、蓝色激活按钮、右侧深色预览框。
    setStyleSheet(R"(
        QMainWindow,
        QWidget#centralwidget {
            background: #202020;
            color: #d7dde4;
            font-family: "Microsoft YaHei";
            font-size: 15px;
        }

        QLabel#titleLabel {
            color: #f0f2f4;
            font-size: 32px;
            font-weight: 700;
        }

        QLabel#subtitleLabel {
            color: #b8c0c9;
            font-size: 16px;
        }

        QFrame#shellFrame {
            background: #2d3742;
            border-radius: 18px;
        }

        QPushButton {
            border: none;
            border-radius: 7px;
            padding: 9px 14px;
            color: #d8dde3;
            background: transparent;
            font-size: 15px;
        }

        QPushButton#linkTypeButton,
        QPushButton#pngButton {
            background: #3d5b7e;
            color: #ffffff;
            font-weight: 600;
        }

        QPushButton:disabled {
            color: #89919b;
        }

        QFrame#inputPanel,
        QFrame#logoPanel,
        QFrame#stylePanel,
        QFrame#techPanel,
        QFrame#previewPanel {
            background: #2d3742;
            border: 1px solid #40505f;
            border-radius: 14px;
        }

        QFrame#urlBoxFrame {
            background: #202020;
            border-radius: 10px;
        }

        QLabel#inputPanelTitle,
        QLabel#logoLabel,
        QLabel#styleLabel,
        QLabel#techLabel {
            color: #d8dde3;
            font-size: 19px;
            font-weight: 600;
        }

        QLabel#inputLabel,
        QLabel#optionalLabel,
        QLabel#sizeLabel,
        QLabel#formatLabel {
            color: #b8c0c9;
            font-size: 15px;
            font-weight: 600;
        }

        QLabel#inputChevronLabel,
        QLabel#logoChevronLabel,
        QLabel#styleChevronLabel {
            color: #d8dde3;
            font-size: 26px;
            font-weight: 700;
        }

        QPlainTextEdit {
            background: #2e3a46;
            border: 1px solid #2e3a46;
            border-radius: 7px;
            color: #f0f2f4;
            padding: 10px;
            selection-background-color: #3d5b7e;
        }

        QPlainTextEdit::placeholder {
            color: #8c949e;
        }

        QLabel#qrPreviewLabel {
            background: #202020;
            border-radius: 10px;
            color: #707780;
            font-size: 20px;
            font-weight: 600;
        }

        QSlider::groove:horizontal {
            height: 6px;
            border-radius: 3px;
            background: #e5e8eb;
        }

        QSlider::sub-page:horizontal {
            background: #f03b2f;
            border-radius: 3px;
        }

        QSlider::handle:horizontal {
            width: 18px;
            height: 18px;
            margin: -6px 0;
            border-radius: 9px;
            background: #f03b2f;
        }

        QSpinBox,
        QComboBox {
            background: #2b3540;
            border: 1px solid #23303a;
            border-radius: 7px;
            color: #d8dde3;
            padding: 7px 10px;
        }

        QPushButton#generateButton {
            background: #55606b;
            color: #e7ebef;
            font-size: 16px;
            font-weight: 600;
        }

        QPushButton#saveButton {
            background: #707984;
            color: #20242a;
            font-size: 16px;
            font-weight: 600;
        }

        QPushButton#saveButton:disabled {
            background: #4d5660;
            color: #727b84;
        }

        QPushButton#svgButton {
            background: #2a333d;
            border: 1px solid #202832;
            color: #87919c;
        }
    )");
}

QRTool::~QRTool()
{
    delete ui;
}

void QRTool::generateQrCode()
{
    // 读取用户输入。
    const QString text = ui->inputEdit->toPlainText().trimmed();
    if (text.isEmpty()) {
        QMessageBox::information(this,
                                 tr("提示"),
                                 tr("请先输入要生成二维码的内容。"));
        return;
    }

    // 读取图片尺寸。
    const int imageSize = ui->sizeSpinBox->value();

    // 读取纠错等级。界面中的 0/1/2/3 对应 QrGenerator 的枚举。
    const int levelValue = ui->errorCorrectionCombo->currentData().toInt();
    const auto level = static_cast<QrGenerator::ErrorCorrectionLevel>(levelValue);

    // 调用独立的生成类，让界面代码不直接关心二维码底层算法。
    currentQrImage = QrGenerator::generate(text, imageSize, level);
    if (currentQrImage.isNull()) {
        QMessageBox::warning(this,
                             tr("生成失败"),
                             tr("二维码生成失败，请检查输入内容或二维码库配置。"));
        return;
    }

    // QLabel 需要 QPixmap，所以这里把 QImage 转成 QPixmap。
    // scaled 会把二维码缩放到右侧预览框里，同时保持正方形比例。
    ui->qrPreviewLabel->setPixmap(
        QPixmap::fromImage(currentQrImage).scaled(ui->qrPreviewLabel->size(),
                                                  Qt::KeepAspectRatio,
                                                  Qt::FastTransformation));
    ui->saveButton->setEnabled(true);
}

void QRTool::saveQrCode()
{
    // 如果还没有生成图片，就先生成一次。
    if (currentQrImage.isNull()) {
        generateQrCode();
    }

    if (currentQrImage.isNull()) {
        return;
    }

    // 弹出文件保存框，让用户选择 PNG 文件路径。
    const QString fileName = QFileDialog::getSaveFileName(this,
                                                          tr("保存二维码"),
                                                          tr("qrcode.png"),
                                                          tr("PNG 图片 (*.png)"));
    if (fileName.isEmpty()) {
        return;
    }

    // QImage::save 会根据扩展名保存图片，这里我们明确保存成 PNG。
    if (!currentQrImage.save(fileName, "PNG")) {
        QMessageBox::warning(this,
                             tr("保存失败"),
                             tr("图片保存失败，请检查路径权限。"));
        return;
    }

    QMessageBox::information(this,
                             tr("保存成功"),
                             tr("二维码图片已经保存。"));
}
