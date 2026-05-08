#ifndef QRTOOL_H
#define QRTOOL_H

#include <QMainWindow>

#include <QImage>

QT_BEGIN_NAMESPACE
namespace Ui {
class QRTool;
}
QT_END_NAMESPACE

class QRTool : public QMainWindow
{
    Q_OBJECT

public:
    explicit QRTool(QWidget *parent = nullptr);
    ~QRTool() override;

private:
    // 根据输入框内容重新生成预览图。
    void generateQrCode();

    // 把当前预览图保存成 PNG 文件。
    void saveQrCode();

    // 当前窗口里保存一份图片，点击“保存”时直接写入文件。
    QImage currentQrImage;

    Ui::QRTool *ui;
};
#endif // QRTOOL_H
