#ifndef QRGENERATOR_H
#define QRGENERATOR_H

#include <QImage>
#include <QString>

// QrGenerator 专门负责“二维码图片生成”这一件事。
// 这样 QRTool 只负责窗口和按钮，生成逻辑放在这里，代码会更清楚。
class QrGenerator
{
public:
    // 二维码纠错等级：
    // L 容量最大，纠错最低；H 纠错最高，容量最小。
    enum class ErrorCorrectionLevel {
        Low,
        Medium,
        Quartile,
        High
    };

    // 根据文本生成一张二维码图片。
    // text: 用户输入的文本。
    // imageSize: 最终图片宽高，单位是像素。
    // level: 纠错等级。
    static QImage generate(const QString &text,
                           int imageSize,
                           ErrorCorrectionLevel level);
};

#endif // QRGENERATOR_H
