#include "QrGenerator.h"

#include <QPainter>

#include <qrencode.h>

namespace {

// 二维码周围通常要留一圈白边，扫码器更容易识别。
constexpr int QuietZoneModules = 4;

// 创建一张白底图片，后面用 QPainter 在上面画黑色小方块。
QImage createWhiteImage(int imageSize)
{
    QImage image(imageSize, imageSize, QImage::Format_ARGB32);
    image.fill(Qt::white);
    return image;
}

// 把我们自己的枚举转换成 libqrencode 需要的枚举。
QRecLevel toQrEncodeLevel(QrGenerator::ErrorCorrectionLevel level)
{
    switch (level) {
    case QrGenerator::ErrorCorrectionLevel::Low:
        return QR_ECLEVEL_L;
    case QrGenerator::ErrorCorrectionLevel::Medium:
        return QR_ECLEVEL_M;
    case QrGenerator::ErrorCorrectionLevel::Quartile:
        return QR_ECLEVEL_Q;
    case QrGenerator::ErrorCorrectionLevel::High:
        return QR_ECLEVEL_H;
    }

    return QR_ECLEVEL_M;
}

} // namespace

QImage QrGenerator::generate(const QString &text,
                             int imageSize,
                             ErrorCorrectionLevel level)
{
    // 如果传进来的图片尺寸小于 128，就强制改成 128。
    // 这样可以避免二维码太小，导致显示模糊或者扫码困难。
    imageSize = qMax(imageSize, 128);

    // QString 是 Qt 的字符串类型。
    // libqrencode 是 C 语言库，它不能直接使用 QString。
    // 所以这里要先把 QString 转成 UTF-8 编码的 QByteArray。
    const QByteArray bytes = text.toUtf8();

    // 调用 libqrencode 生成二维码数据。
    //
    // 参数 1：bytes.constData()
    // 把 QByteArray 转成 const char*，给 C 语言库使用。
    //
    // 参数 2：0
    // 表示让 libqrencode 自动选择二维码版本。
    // 版本越大，二维码格子越多，能装的内容也越多。
    //
    // 参数 3：toQrEncodeLevel(level)
    // 把我们自己定义的纠错等级转换成 libqrencode 的纠错等级。
    //
    // 参数 4：QR_MODE_8
    // 表示按 8-bit 字节模式编码，适合普通文本、网址、中文等内容。
    //
    // 参数 5：1
    // 表示区分大小写。
    QRcode *qr = QRcode_encodeString(bytes.constData(),
                                     0,
                                     toQrEncodeLevel(level),
                                     QR_MODE_8,
                                     1);

    // 如果生成失败，qr 会是空指针。
    // 这里返回一个空 QImage，外面的界面代码会判断并弹出错误提示。
    if (!qr) {
        return QImage();
    }

    // 创建一张白色背景的图片。
    // imageSize 是图片宽高，比如 512 就是 512x512。
    QImage image = createWhiteImage(imageSize);

    // QPainter 是 Qt 的绘图工具。
    // 后面会用它在 image 上画黑色小方块。
    QPainter painter(&image);

    // 关闭抗锯齿。
    // 二维码需要边缘清晰的方块，不需要平滑效果。
    painter.setRenderHint(QPainter::Antialiasing, false);

    // 不画边框线。
    // 因为二维码模块只需要填充黑色方块。
    painter.setPen(Qt::NoPen);

    // 设置画刷为黑色。
    // 后面 fillRect 画出来的方块就是黑色。
    painter.setBrush(Qt::black);

    // qr->width 表示二维码矩阵的宽度。
    // 二维码是正方形，所以宽度也等于高度。
    // 比如 29 表示它是 29x29 个小格子。
    const int qrModules = qr->width;

    // 二维码周围需要留白边，叫 quiet zone。
    // QuietZoneModules 是我们定义的白边宽度，单位是“小格子数量”。
    //
    // totalModules = 二维码本体格子数 + 左右/上下白边。
    const int totalModules = qrModules + QuietZoneModules * 2;

    // 计算每一个二维码小格子在图片里占多少像素。
    // 例如图片 512px，totalModules 是 37，
    // 那么一个小格子大约是 512 / 37 像素。
    const double moduleSize = static_cast<double>(imageSize) / totalModules;

    // 遍历二维码矩阵的每一行。
    for (int y = 0; y < qrModules; ++y) {
        // 遍历当前行的每一列。
        for (int x = 0; x < qrModules; ++x) {
            // libqrencode 把二维码数据存在 qr->data 里。
            //
            // y * qrModules + x
            // 是把二维坐标转换成一维数组下标。
            //
            // & 0x01
            // 是取最低位。
            //
            // 最低位为 1，表示这个格子是黑色。
            // 最低位为 0，表示这个格子是白色。
            const bool isBlack = (qr->data[y * qrModules + x] & 0x01) != 0;

            // 如果当前格子不是黑色，就不用画。
            // 因为图片本来就是白底。
            if (!isBlack) {
                continue;
            }

            // 计算这个黑色小方块在图片上的实际位置和大小。
            //
            // x + QuietZoneModules
            // 表示在左边加上白边。
            //
            // y + QuietZoneModules
            // 表示在上边加上白边。
            //
            // moduleSize
            // 表示每个小方块的宽度和高度。
            const QRectF rect((x + QuietZoneModules) * moduleSize,
                              (y + QuietZoneModules) * moduleSize,
                              moduleSize,
                              moduleSize);

            // 在图片上画出这个黑色方块。
            painter.fillRect(rect, Qt::black);
        }
    }

    // QRcode_encodeString 返回的是 C 语言库分配的内存。
    // 用完以后必须手动释放，否则会内存泄漏。
    QRcode_free(qr);

    // 返回最终画好的二维码图片。
    return image;
}
