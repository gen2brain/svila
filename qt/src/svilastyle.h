#pragma once

#include <QCommonStyle>
#include <QElapsedTimer>
#include <QHash>
#include <QPalette>
#include <QList>
#include <QPointer>
#include <QRectF>

class QFileSystemWatcher;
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
    void loadConfig();
    void watchConfig();
    void configChanged();
    void reclaimPalette();
    void repolishStyleSheet();
    bool isApplicationStyle() const;
    bool themeOwnsPalette() const;
    void advanceBusy();
    void trackBusy(const QWidget *widget) const;
    void setMnemonics(bool visible);
    qreal animate(const QWidget *widget, quint64 key, bool on, int duration = 150) const;
    QRectF slide(const QWidget *widget, quint64 key, int token, const QRectF &target, int duration = 200) const;
    void advanceAnimations();

    struct Animation {
        QRectF from;
        QRectF to;
        int token = 0;
        qint64 start = 0;
        int duration = 0;
        bool live = false;
    };
    Animation *animationFor(const QWidget *widget, quint64 key, bool *created) const;
    QRectF current(const Animation &animation) const;
    void updateMnemonics();

    Scheme m_forced;
    Scheme m_scheme;
    QString m_configPath;
    QFileSystemWatcher *m_watcher;
    QTimer *m_configTimer;
    QTimer *m_sheetTimer;
    QColor m_accent;
    bool m_systemPalette = false;
    bool m_polishingClasses = false;
    QPalette m_themePalette;
    bool m_mnemonics = false;
    bool m_animationsEnabled = true;
    QTimer *m_animationTimer;
    mutable QHash<const QObject *, QHash<quint64, Animation>> m_animations;
    QElapsedTimer m_clock;
    QTimer *m_busyTimer;
    mutable QList<QPointer<QProgressBar>> m_busyBars;
};
