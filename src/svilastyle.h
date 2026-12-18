#pragma once

#include <QCommonStyle>
#include <QElapsedTimer>
#include <QList>
#include <QPointer>

class QProgressBar;
class QTimer;

class SvilaStyle : public QCommonStyle
{
    Q_OBJECT

public:
    enum class Scheme { Auto, Light, Dark };

    explicit SvilaStyle(Scheme scheme = Scheme::Auto);

    QPalette standardPalette() const override;

    using QCommonStyle::polish;
    using QCommonStyle::unpolish;
    void polish(QWidget *widget) override;
    void unpolish(QWidget *widget) override;
    void polish(QPalette &palette) override;
    void polish(QApplication *app) override;
    void unpolish(QApplication *app) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter,
                       const QWidget *widget = nullptr) const override;
    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter,
                     const QWidget *widget = nullptr) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter,
                            const QWidget *widget = nullptr) const override;
    QRect subElementRect(SubElement element, const QStyleOption *option, const QWidget *widget = nullptr) const override;
    QRect subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl subControl,
                         const QWidget *widget = nullptr) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size,
                           const QWidget *widget = nullptr) const override;
    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr,
                    const QWidget *widget = nullptr) const override;
    int styleHint(StyleHint hint, const QStyleOption *option = nullptr, const QWidget *widget = nullptr,
                  QStyleHintReturn *returnData = nullptr) const override;
    QIcon standardIcon(StandardPixmap standardIcon, const QStyleOption *option = nullptr,
                       const QWidget *widget = nullptr) const override;

private:
    bool compositing() const;
    void advanceBusy();
    void trackBusy(const QWidget *widget) const;
    void setMnemonics(bool visible);
    void updateMnemonics();

    Scheme m_scheme;
    QColor m_accent;
    bool m_systemPalette = false;
    bool m_mnemonics = false;
    QElapsedTimer m_clock;
    QTimer *m_busyTimer;
    mutable QList<QPointer<QProgressBar>> m_busyBars;
};
