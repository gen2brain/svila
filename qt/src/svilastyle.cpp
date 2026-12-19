#include "svilastyle.h"
#include "svilapalette.h"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QCursor>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHeaderView>
#include <QKeyEvent>
#include <QIconEngine>
#include <QLibraryInfo>
#include <QLineEdit>
#include <QMdiSubWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPainterPath>
#include <QProgressBar>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSettings>
#include <QSlider>
#include <QSplitterHandle>
#include <QStandardPaths>
#include <QStyleHints>
#include <QStyleOption>
#include <QTabBar>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QWindow>
#include <QtMath>

#if SVILA_HAVE_XCB && QT_CONFIG(xcb)
#include <xcb/xcb.h>
#endif

namespace {

constexpr qreal Radius = 6.0;
constexpr qreal MenuRadius = 8.0;
constexpr int FrameWidth = 2;
constexpr int ControlHeight = 30;
constexpr int IndicatorSize = 18;
constexpr int ComboArrowWidth = 26;
constexpr int SpinButtonWidth = 22;
constexpr int ScrollBarExtent = 14;
constexpr int SliderHandle = 20;
constexpr int ProgressThickness = 6;
constexpr int MenuIndicatorWidth = 14;
constexpr int TitleButtonSize = 22;
constexpr int ShadowMargin = 10;
constexpr int TabInset = 4;

QColor mix(const QColor &a, const QColor &b, qreal t)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t, a.alphaF() + (b.alphaF() - a.alphaF()) * t);
}

QColor withAlpha(QColor c, qreal a)
{
    c.setAlphaF(float(c.alphaF() * a));
    return c;
}

bool isDark(const QPalette &pal)
{
    return pal.color(QPalette::Window).lightnessF() < 0.5;
}

QColor accentColor(const QPalette &pal)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    return pal.color(QPalette::Accent);
#else
    return pal.color(QPalette::Highlight);
#endif
}

QColor outlineColor(const QPalette &pal)
{
    return mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), isDark(pal) ? 0.24 : 0.20);
}

QColor fieldOutline(const QPalette &pal, bool hover)
{
    return mix(pal.color(QPalette::Base), pal.color(QPalette::Text), hover ? 0.42 : (isDark(pal) ? 0.28 : 0.24));
}

QColor buttonFill(const QPalette &pal, qreal level)
{
    return mix(pal.color(QPalette::Button), pal.color(QPalette::ButtonText), level);
}

QColor menuBackground(const QPalette &pal)
{
    return isDark(pal) ? mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.07) : pal.color(QPalette::Base);
}

QColor cardColor(const QPalette &pal)
{
    return mix(pal.color(QPalette::Window), pal.color(isDark(pal) ? QPalette::WindowText : QPalette::Base), isDark(pal) ? 0.04 : 0.65);
}

bool verticalTabs(QTabBar::Shape shape)
{
    return shape == QTabBar::RoundedWest || shape == QTabBar::RoundedEast || shape == QTabBar::TriangularWest
        || shape == QTabBar::TriangularEast;
}

QColor tabStripColor(const QPalette &pal)
{
    return isDark(pal) ? mix(pal.color(QPalette::Window), pal.color(QPalette::Shadow), 0.22)
                       : mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.045);
}

QColor tabCardColor(const QPalette &pal)
{
    return isDark(pal) ? mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), 0.16) : pal.color(QPalette::Base);
}

bool tabBarInPane(const QWidget *w)
{
    auto tw = w ? qobject_cast<const QTabWidget *>(w->parentWidget()) : nullptr;
    return tw && !tw->documentMode() && tw->tabBar() == w;
}

QRect tabBand(const QStyleOptionTabWidgetFrame *twf)
{
    if (twf->tabBarSize.isEmpty())
        return QRect();
    const QRect r = twf->rect;
    const int depth = verticalTabs(twf->shape)
        ? twf->tabBarSize.width() + 2 * TabInset
        : qMax(twf->tabBarSize.height(), qMax(twf->leftCornerWidgetSize.height(), twf->rightCornerWidgetSize.height())) + 2 * TabInset;
    switch (twf->shape) {
    case QTabBar::RoundedSouth:
    case QTabBar::TriangularSouth:
        return QRect(r.left(), r.bottom() - depth + 1, r.width(), depth);
    case QTabBar::RoundedWest:
    case QTabBar::TriangularWest:
        return QRect(r.left(), r.top(), depth, r.height());
    case QTabBar::RoundedEast:
    case QTabBar::TriangularEast:
        return QRect(r.right() - depth + 1, r.top(), depth, r.height());
    default:
        return QRect(r.left(), r.top(), r.width(), depth);
    }
}

void fillRounded(QPainter *p, const QRectF &r, qreal radius, const QColor &c)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(Qt::NoPen);
    p->setBrush(c);
    p->drawRoundedRect(r, radius, radius);
    p->restore();
}

void strokeRounded(QPainter *p, const QRectF &r, qreal radius, const QColor &c, qreal width = 1.0)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(c, width));
    p->setBrush(Qt::NoBrush);
    const qreal h = width / 2.0;
    const qreal rr = qMax<qreal>(0.0, radius - h);
    p->drawRoundedRect(r.adjusted(h, h, -h, -h), rr, rr);
    p->restore();
}

void drawChevron(QPainter *p, const QRectF &r, Qt::ArrowType dir, const QColor &c, qreal size = 8.0, qreal width = 1.5)
{
    const QPointF m = r.center();
    const qreal h = size / 2.0;
    const qreal q = size / 4.0;
    QPolygonF poly;
    switch (dir) {
    case Qt::UpArrow:
        poly << m + QPointF(-h, q) << m + QPointF(0, -q) << m + QPointF(h, q);
        break;
    case Qt::DownArrow:
        poly << m + QPointF(-h, -q) << m + QPointF(0, q) << m + QPointF(h, -q);
        break;
    case Qt::LeftArrow:
        poly << m + QPointF(q, -h) << m + QPointF(-q, 0) << m + QPointF(q, h);
        break;
    case Qt::RightArrow:
        poly << m + QPointF(-q, -h) << m + QPointF(q, 0) << m + QPointF(-q, h);
        break;
    default:
        return;
    }
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(c, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->setBrush(Qt::NoBrush);
    p->drawPolyline(poly);
    p->restore();
}

void drawCheckMark(QPainter *p, const QRectF &r, const QColor &c, qreal width = 2.0)
{
    const qreal s = qMin(r.width(), r.height());
    const QPointF o(r.center().x() - s / 2.0, r.center().y() - s / 2.0);
    QPolygonF poly;
    poly << o + QPointF(0.26 * s, 0.52 * s) << o + QPointF(0.43 * s, 0.69 * s) << o + QPointF(0.75 * s, 0.33 * s);
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(c, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->setBrush(Qt::NoBrush);
    p->drawPolyline(poly);
    p->restore();
}

void drawLine(QPainter *p, const QPointF &a, const QPointF &b, const QColor &c, qreal width = 1.0)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, false);
    p->setPen(QPen(c, width));
    p->drawLine(a, b);
    p->restore();
}

QRectF centeredSquare(const QRectF &r, qreal size)
{
    return QRectF(r.center().x() - size / 2.0, r.center().y() - size / 2.0, size, size);
}

enum class Glyph { Close, Maximize, Restore, Minimize, Shade, Unshade, Help, Left, Right, Up, Down, Forward, ExtendRight, ExtendDown, Clear };

void drawGlyph(QPainter *p, const QRectF &r, Glyph glyph, const QColor &c)
{
    const qreal s = qMin(r.width(), r.height());
    const QRectF b = centeredSquare(r, s);
    const qreal pw = qMax<qreal>(1.2, s / 11.0);
    auto at = [&](qreal x, qreal y) { return QPointF(b.left() + x * s, b.top() + y * s); };
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(QPen(c, pw, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p->setBrush(Qt::NoBrush);
    switch (glyph) {
    case Glyph::Close:
        p->drawLine(at(0.22, 0.22), at(0.78, 0.78));
        p->drawLine(at(0.22, 0.78), at(0.78, 0.22));
        break;
    case Glyph::Maximize:
        p->drawRoundedRect(QRectF(at(0.2, 0.2), at(0.8, 0.8)), s * 0.08, s * 0.08);
        break;
    case Glyph::Restore:
        p->drawRoundedRect(QRectF(at(0.18, 0.36), at(0.64, 0.82)), s * 0.06, s * 0.06);
        p->drawPolyline(QPolygonF{at(0.36, 0.36), at(0.36, 0.18), at(0.82, 0.18), at(0.82, 0.64), at(0.64, 0.64)});
        break;
    case Glyph::Minimize:
        p->drawLine(at(0.2, 0.72), at(0.8, 0.72));
        break;
    case Glyph::Shade:
        drawChevron(p, b, Qt::UpArrow, c, s * 0.6, pw);
        break;
    case Glyph::Unshade:
        drawChevron(p, b, Qt::DownArrow, c, s * 0.6, pw);
        break;
    case Glyph::Help: {
        QFont f = p->font();
        f.setBold(true);
        f.setPixelSize(qMax(6, qRound(s * 0.8)));
        p->setFont(f);
        p->drawText(b, Qt::AlignCenter, QStringLiteral("?"));
        break;
    }
    case Glyph::Left:
        drawChevron(p, b, Qt::LeftArrow, c, s * 0.6, pw);
        break;
    case Glyph::Right:
        drawChevron(p, b, Qt::RightArrow, c, s * 0.6, pw);
        break;
    case Glyph::Up:
        drawChevron(p, b, Qt::UpArrow, c, s * 0.6, pw);
        break;
    case Glyph::Down:
        drawChevron(p, b, Qt::DownArrow, c, s * 0.6, pw);
        break;
    case Glyph::Clear: {
        QPainterPath cross;
        cross.moveTo(at(0.36, 0.36));
        cross.lineTo(at(0.64, 0.64));
        cross.moveTo(at(0.36, 0.64));
        cross.lineTo(at(0.64, 0.36));
        QPainterPathStroker stroker;
        stroker.setWidth(pw);
        stroker.setCapStyle(Qt::RoundCap);
        QPainterPath disc;
        disc.addEllipse(centeredSquare(b, s * 0.84));
        p->setPen(Qt::NoPen);
        p->setBrush(withAlpha(c, 0.55));
        p->drawPath(disc.subtracted(stroker.createStroke(cross)));
        break;
    }
    case Glyph::Forward:
        p->drawLine(at(0.18, 0.5), at(0.8, 0.5));
        p->drawPolyline(QPolygonF{at(0.54, 0.24), at(0.8, 0.5), at(0.54, 0.76)});
        break;
    case Glyph::ExtendRight:
        drawChevron(p, b.translated(-s * 0.14, 0), Qt::RightArrow, c, s * 0.5, pw);
        drawChevron(p, b.translated(s * 0.14, 0), Qt::RightArrow, c, s * 0.5, pw);
        break;
    case Glyph::ExtendDown:
        drawChevron(p, b.translated(0, -s * 0.14), Qt::DownArrow, c, s * 0.5, pw);
        drawChevron(p, b.translated(0, s * 0.14), Qt::DownArrow, c, s * 0.5, pw);
        break;
    }
    p->restore();
}

class GlyphIconEngine : public QIconEngine
{
public:
    GlyphIconEngine(Glyph glyph, const QWidget *widget, QPalette::ColorRole role, bool accent)
        : m_glyph(glyph)
        , m_widget(const_cast<QWidget *>(widget))
        , m_role(role)
        , m_accent(accent)
    {
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State) override
    {
        drawGlyph(painter, rect, m_glyph, color(mode));
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal scale) override
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
        const QSize logical = size;
#else
        const QSize logical = (QSizeF(size) / scale).toSize();
#endif
        QPixmap pm(QSize(qCeil(logical.width() * scale), qCeil(logical.height() * scale)));
        pm.setDevicePixelRatio(scale);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        paint(&p, QRect(QPoint(0, 0), logical), mode, state);
        return pm;
    }

    QIconEngine *clone() const override
    {
        return new GlyphIconEngine(*this);
    }

    QString key() const override
    {
        return QStringLiteral("svila-glyph");
    }

private:
    QColor color(QIcon::Mode mode) const
    {
        QPalette pal = m_widget ? m_widget->palette() : QGuiApplication::palette();
        pal.setCurrentColorGroup(mode == QIcon::Disabled ? QPalette::Disabled : QPalette::Active);
        if (mode == QIcon::Selected && m_role != QPalette::HighlightedText)
            return pal.color(QPalette::HighlightedText);
        if (m_accent)
            return accentColor(pal);
        return pal.color(m_role);
    }

    Glyph m_glyph;
    QPointer<QWidget> m_widget;
    QPalette::ColorRole m_role;
    bool m_accent;
};

int shadowMargin(const QWidget *w)
{
    if (!w || !w->isWindow() || !w->property("_svila_translucent").toBool() || w->testAttribute(Qt::WA_StyleSheetTarget))
        return 0;
    return qobject_cast<const QMenu *>(w) || w->inherits("QComboBoxPrivateContainer") ? ShadowMargin : 0;
}

void drawShadow(QPainter *p, const QRectF &panel, qreal radius, int margin, const QPalette &pal)
{
    const qreal alpha = isDark(pal) ? 0.035 : 0.023;
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(Qt::NoPen);
    p->setBrush(withAlpha(pal.color(QPalette::Shadow), alpha));
    const QRectF base = panel.translated(0, 2);
    for (int i = margin; i >= 1; --i)
        p->drawRoundedRect(base.adjusted(-i, -i, i, i), radius + i, radius + i);
    p->restore();
}

void drawPopupPanel(QPainter *p, const QRectF &rect, int margin, const QPalette &pal)
{
    const QColor bg = menuBackground(pal);
    const QColor border = mix(bg, pal.color(QPalette::WindowText), isDark(pal) ? 0.20 : 0.16);
    const QRectF panel = rect.adjusted(margin, margin, -margin, -margin);
    drawShadow(p, panel, MenuRadius, margin, pal);
    fillRounded(p, panel, MenuRadius, bg);
    strokeRounded(p, panel, MenuRadius, border);
}

bool calendarNavigation(const QWidget *w)
{
    return w && w->parentWidget() && w->parentWidget()->objectName() == QLatin1String("qt_calendar_navigationbar");
}

bool comboPopupView(const QWidget *w)
{
    return w && w->parentWidget() && w->parentWidget()->inherits("QComboBoxPrivateContainer");
}

void setHover(QWidget *widget)
{
    if (!widget->testAttribute(Qt::WA_Hover)) {
        widget->setAttribute(Qt::WA_Hover);
        widget->setProperty("_svila_hover", true);
    }
}

void clearHover(QWidget *widget)
{
    if (widget->property("_svila_hover").toBool()) {
        widget->setAttribute(Qt::WA_Hover, false);
        widget->setProperty("_svila_hover", QVariant());
    }
}

QRect waylandControlRect(const QWidget *popup)
{
    if (auto menu = qobject_cast<const QMenu *>(popup)) {
        QAction *action = menu->menuAction();
        const QList<QObject *> objects = action->associatedObjects();
        for (QObject *object : objects) {
            if (auto bar = qobject_cast<QMenuBar *>(object); bar && bar->activeAction() == action)
                return bar->actionGeometry(action).translated(bar->mapTo(bar->window(), QPoint()));
        }
        const QWidget *window = QApplication::activeWindow();
        const QList<QAbstractButton *> buttons = window ? window->findChildren<QAbstractButton *>() : QList<QAbstractButton *>();
        for (const QAbstractButton *button : buttons) {
            bool owner = false;
            if (auto push = qobject_cast<const QPushButton *>(button))
                owner = push->menu() == menu;
            else if (auto tool = qobject_cast<const QToolButton *>(button))
                owner = tool->menu() == menu || (tool->defaultAction() && tool->defaultAction()->menu<QMenu *>() == menu);
            if (owner && button->isDown())
                return QRect(button->mapTo(button->window(), QPoint()), button->size());
        }
        return QRect();
    }
    if (auto combo = qobject_cast<const QComboBox *>(popup->parentWidget())) {
        QStyleOptionComboBox opt;
        opt.initFrom(combo);
        opt.editable = combo->isEditable();
        opt.frame = combo->hasFrame();
        const QRect r = combo->style()->subControlRect(QStyle::CC_ComboBox, &opt, QStyle::SC_ComboBoxListBoxPopup, combo);
        return QRect(combo->mapTo(combo->window(), r.topLeft()), r.size());
    }
    return QRect();
}

void drawKnob(QPainter *p, const QRectF &knob, const QPalette &pal, bool enabled, qreal active, bool pressed, bool focus)
{
    const QColor fg = pal.color(QPalette::WindowText);
    const QColor shadow = pal.color(QPalette::Shadow);
    QColor fill = isDark(pal) ? mix(fg, pal.color(QPalette::BrightText), 0.3) : pal.color(QPalette::Base);
    if (pressed)
        fill = mix(fill, fg, isDark(pal) ? 0.0 : 0.06);
    fillRounded(p, knob.translated(0, 1), knob.width() / 2, withAlpha(shadow, isDark(pal) ? 0.3 : 0.2));
    fillRounded(p, knob, knob.width() / 2, enabled ? fill : mix(pal.color(QPalette::Window), fg, 0.15));
    if (focus)
        strokeRounded(p, knob, knob.width() / 2, accentColor(pal), 2.0);
    else
        strokeRounded(p, knob, knob.width() / 2, mix(withAlpha(shadow, isDark(pal) ? 0.0 : 0.29), accentColor(pal), active));
}

QRect mdiControlRect(const QStyleOptionComplex *opt, QStyle::SubControl sc)
{
    const QRect r = opt->rect;
    const int bs = qMax(10, qMin(TitleButtonSize, r.height()));
    const int top = r.top() + (r.height() - bs) / 2;
    int x = r.left();
    for (const QStyle::SubControl c : {QStyle::SC_MdiMinButton, QStyle::SC_MdiNormalButton, QStyle::SC_MdiCloseButton}) {
        if (!(opt->subControls & c))
            continue;
        if (c == sc)
            return QStyle::visualRect(opt->direction, r, QRect(x, top, bs, bs));
        x += bs + 4;
    }
    return QRect();
}

QRect titleBarRect(const QStyleOptionTitleBar *tb, QStyle::SubControl sc)
{
    const QRect r = tb->rect;
    const int bs = qMax(10, qMin(TitleButtonSize, r.height() - 4));
    const int margin = qMax(2, (r.height() - bs) / 2);
    const int top = r.top() + (r.height() - bs) / 2;
    const Qt::WindowFlags f = tb->titleBarFlags;
    const bool minimized = tb->titleBarState & Qt::WindowMinimized;
    const bool maximized = tb->titleBarState & Qt::WindowMaximized;
    const bool sys = f & Qt::WindowSystemMenuHint;
    const bool canMax = f & Qt::WindowMaximizeButtonHint;
    const bool canMin = f & Qt::WindowMinimizeButtonHint;
    const bool canShade = f & Qt::WindowShadeButtonHint;
    const struct {
        QStyle::SubControl sc;
        bool shown;
    } buttons[] = {
        {QStyle::SC_TitleBarCloseButton, sys},
        {QStyle::SC_TitleBarMaxButton, canMax && !maximized},
        {QStyle::SC_TitleBarNormalButton, (canMax && maximized) || (canMin && minimized)},
        {QStyle::SC_TitleBarMinButton, canMin && !minimized},
        {QStyle::SC_TitleBarShadeButton, canShade && !minimized},
        {QStyle::SC_TitleBarUnshadeButton, canShade && minimized},
        {QStyle::SC_TitleBarContextHelpButton, bool(f & Qt::WindowContextHelpButtonHint)},
    };
    int right = r.right() + 1 - margin;
    for (const auto &b : buttons) {
        if (!b.shown)
            continue;
        if (b.sc == sc)
            return QRect(right - bs, top, bs, bs);
        right -= bs + 4;
    }
    switch (sc) {
    case QStyle::SC_TitleBarSysMenu:
        return sys ? QRect(r.left() + margin, top, bs, bs) : QRect();
    case QStyle::SC_TitleBarLabel: {
        if (!(f & (Qt::WindowTitleHint | Qt::WindowSystemMenuHint)))
            return QRect();
        const int left = r.left() + margin + (sys ? bs + 4 : 0);
        return QRect(left, r.top(), qMax(0, right - left), r.height());
    }
    default:
        return QRect();
    }
}

bool keyboardFocus(const QStyleOption *opt)
{
    return (opt->state & QStyle::State_HasFocus) && (opt->state & QStyle::State_KeyboardFocusChange)
        && (opt->state & QStyle::State_Enabled);
}

bool hasBaseViewport(const QWidget *w)
{
    auto area = qobject_cast<const QAbstractScrollArea *>(w);
    return area && area->viewport() && area->viewport()->autoFillBackground()
        && area->viewport()->backgroundRole() == QPalette::Base;
}

const QAbstractScrollArea *scrollAreaOf(const QWidget *bar)
{
    if (!bar || !bar->parentWidget())
        return nullptr;
    return qobject_cast<const QAbstractScrollArea *>(bar->parentWidget()->parentWidget());
}

QFont titleFont(const QWidget *w)
{
    QFont f = w ? w->font() : QApplication::font();
    f.setBold(true);
    return f;
}

void drawButtonPanel(QPainter *p, const QRect &rect, const QPalette &pal, bool enabled, bool flat, bool def,
                     qreal hover, bool sunken, bool on, qreal focus)
{
    const QRectF r = rect;
    if (def && enabled) {
        QColor fill = accentColor(pal);
        fill = sunken ? fill.darker(115) : mix(fill, fill.lighter(108), hover);
        const QRectF body = r.adjusted(0, 0, 0, -1);
        if (!sunken)
            fillRounded(p, r.adjusted(0, 1, 0, 0), Radius, fill.darker(isDark(pal) ? 150 : 125));
        fillRounded(p, body, Radius, fill);
        if (focus > 0.0)
            strokeRounded(p, body.adjusted(2, 2, -2, -2), Radius - 2, withAlpha(pal.color(QPalette::HighlightedText), 0.75 * focus), 1.5);
        return;
    }
    qreal level;
    if (!enabled)
        level = flat ? (on ? 0.08 : 0.0) : 0.06;
    else if (sunken)
        level = flat ? 0.18 : 0.24;
    else if (flat)
        level = on ? 0.14 + 0.04 * hover : 0.08 * hover;
    else
        level = on ? 0.19 + 0.03 * hover : 0.09 + 0.04 * hover;
    if (flat || !enabled) {
        if (level > 0.0)
            fillRounded(p, r, Radius, buttonFill(pal, level));
    } else {
        const bool dark = isDark(pal);
        const QRectF body = r.adjusted(0, 0, 0, -1);
        if (!sunken)
            fillRounded(p, r.adjusted(0, 1, 0, 0), Radius, withAlpha(Qt::black, dark ? 0.38 : 0.07));
        fillRounded(p, body, Radius, buttonFill(pal, level));
        strokeRounded(p, body.adjusted(0.5, 0.5, -0.5, -0.5), Radius - 0.5,
                      dark ? withAlpha(Qt::black, 0.35) : withAlpha(pal.color(QPalette::ButtonText), 0.08), 1.0);
        if (!sunken) {
            p->save();
            p->setClipRect(QRectF(body.left(), body.top(), body.width(), Radius));
            strokeRounded(p, body.adjusted(1.5, 1.5, -1.5, -1.5), Radius - 1.5, withAlpha(Qt::white, dark ? 0.09 : 0.7), 1.0);
            p->restore();
        }
    }
    if (focus > 0.0)
        strokeRounded(p, r, Radius, withAlpha(accentColor(pal), focus), 2.0);
}

void drawField(QPainter *p, const QRect &rect, const QPalette &pal, bool enabled, qreal hover, qreal focus)
{
    const QRectF r = rect;
    fillRounded(p, r, Radius, pal.color(QPalette::Base));
    if (!enabled) {
        strokeRounded(p, r, Radius, fieldOutline(pal, false), 1.0);
        return;
    }
    if (focus < 1.0)
        strokeRounded(p, r, Radius, mix(fieldOutline(pal, false), fieldOutline(pal, true), hover), 1.0);
    if (focus > 0.0)
        strokeRounded(p, r, Radius, withAlpha(accentColor(pal), focus), 2.0);
}

enum AnimationKind : quint64 { HoverKey = 1, FocusKey, CheckKey, ScrollKey, ScrollSliderKey, TabPillKey, TabHoverKey, SpinUpKey, SpinDownKey };

constexpr quint64 animationKey(AnimationKind kind, quint64 index = 0)
{
    return quint64(kind) | (index << 8);
}

QColor paletteColor(const SvilaPalette::Color &c, bool dark)
{
    return QColor::fromRgba(dark ? c.dark : c.light);
}

QPalette makePalette(bool dark, const QColor &customAccent)
{
    const QColor accent = customAccent.isValid() ? customAccent : paletteColor(SvilaPalette::Accent, dark);
    const QColor window = paletteColor(SvilaPalette::Window, dark);
    const QColor text = paletteColor(SvilaPalette::Text, dark);
    const QColor base = paletteColor(SvilaPalette::Base, dark);
    const QColor alternate = paletteColor(SvilaPalette::Alternate, dark);
    const QColor tipBase = paletteColor(SvilaPalette::Tooltip, dark);
    const QColor tipText = paletteColor(SvilaPalette::TooltipText, dark);
    const QColor light = dark ? mix(window, Qt::white, 0.12) : QColor(Qt::white);

    QPalette pal;
    for (QPalette::ColorGroup g : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        const bool disabled = g == QPalette::Disabled;
        const QColor fg = disabled ? mix(window, text, 0.45) : text;
        const QColor viewFg = disabled ? mix(base, text, 0.45) : text;
        const QColor acc = disabled ? mix(window, accent, 0.45) : accent;
        pal.setColor(g, QPalette::Window, window);
        pal.setColor(g, QPalette::WindowText, fg);
        pal.setColor(g, QPalette::Base, base);
        pal.setColor(g, QPalette::AlternateBase, alternate);
        pal.setColor(g, QPalette::Text, viewFg);
        pal.setColor(g, QPalette::Button, window);
        pal.setColor(g, QPalette::ButtonText, fg);
        pal.setColor(g, QPalette::BrightText, Qt::white);
        pal.setColor(g, QPalette::Light, light);
        pal.setColor(g, QPalette::Midlight, mix(window, light, 0.5));
        pal.setColor(g, QPalette::Mid, dark ? mix(window, Qt::black, 0.2) : mix(window, text, 0.25));
        pal.setColor(g, QPalette::Dark, dark ? mix(window, Qt::black, 0.4) : mix(window, text, 0.45));
        pal.setColor(g, QPalette::Shadow, mix(window, Qt::black, 0.6));
        pal.setColor(g, QPalette::Highlight, acc);
        pal.setColor(g, QPalette::HighlightedText, disabled ? mix(acc, Qt::white, 0.6) : QColor(Qt::white));
        pal.setColor(g, QPalette::ToolTipBase, tipBase);
        pal.setColor(g, QPalette::ToolTipText, tipText);
        pal.setColor(g, QPalette::Link, dark ? mix(accent, Qt::white, 0.3) : mix(accent, Qt::black, 0.11));
        pal.setColor(g, QPalette::LinkVisited, paletteColor(SvilaPalette::LinkVisited, dark));
        pal.setColor(g, QPalette::PlaceholderText, withAlpha(text, disabled ? 0.3 : 0.5));
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        pal.setColor(g, QPalette::Accent, acc);
#endif
    }
    return pal;
}

}

SvilaStyle::SvilaStyle(Scheme scheme)
    : m_forced(scheme)
    , m_scheme(scheme)
    , m_configPath(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/svila/svila.conf"))
    , m_watcher(new QFileSystemWatcher(this))
    , m_configTimer(new QTimer(this))
    , m_sheetTimer(new QTimer(this))
    , m_animationTimer(new QTimer(this))
    , m_busyTimer(new QTimer(this))
{
    loadConfig();
    m_clock.start();
    m_configTimer->setSingleShot(true);
    m_configTimer->setInterval(100);
    connect(m_configTimer, &QTimer::timeout, this, &SvilaStyle::configChanged);
    m_sheetTimer->setSingleShot(true);
    m_sheetTimer->setInterval(0);
    connect(m_sheetTimer, &QTimer::timeout, this, &SvilaStyle::repolishStyleSheet);
    connect(m_watcher, &QFileSystemWatcher::fileChanged, m_configTimer, qOverload<>(&QTimer::start));
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, m_configTimer, qOverload<>(&QTimer::start));
    watchConfig();
    m_animationTimer->setInterval(16);
    connect(m_animationTimer, &QTimer::timeout, this, &SvilaStyle::advanceAnimations);
    m_busyTimer->setInterval(16);
    connect(m_busyTimer, &QTimer::timeout, this, &SvilaStyle::advanceBusy);
}

void SvilaStyle::loadConfig()
{
    const QSettings settings(m_configPath, QSettings::IniFormat);
    m_scheme = m_forced;
    if (m_scheme == Scheme::Auto) {
        const QString value = settings.value(QStringLiteral("ColorScheme")).toString().toLower();
        if (value == QLatin1String("light"))
            m_scheme = Scheme::Light;
        else if (value == QLatin1String("dark"))
            m_scheme = Scheme::Dark;
    }
    m_systemPalette = settings.value(QStringLiteral("Palette")).toString().toLower() == QLatin1String("system");
    m_accent = QColor::fromString(settings.value(QStringLiteral("AccentColor")).toString());
    const QString animations = settings.value(QStringLiteral("Animations")).toString().toLower();
    m_animationsEnabled = !(animations == QLatin1String("false") || animations == QLatin1String("off") || animations == QLatin1String("0"));
}

void SvilaStyle::watchConfig()
{
    const QFileInfo config(m_configPath);
    const QString dir = config.absolutePath();
    const QString parent = QFileInfo(dir).absolutePath();
    QStringList wanted;
    if (QFileInfo::exists(dir)) {
        wanted.append(dir);
        if (config.exists())
            wanted.append(config.absoluteFilePath());
    } else if (QFileInfo::exists(parent)) {
        wanted.append(parent);
    }
    const QStringList watched = m_watcher->files() + m_watcher->directories();
    for (const QString &path : watched) {
        if (!wanted.contains(path))
            m_watcher->removePath(path);
    }
    for (const QString &path : wanted) {
        if (!watched.contains(path))
            m_watcher->addPath(path);
    }
}

void SvilaStyle::configChanged()
{
    watchConfig();
    const Scheme scheme = m_scheme;
    const bool systemPalette = m_systemPalette;
    const QColor accent = m_accent;
    loadConfig();
    if (!m_animationsEnabled) {
        m_animationTimer->stop();
        for (auto it = m_animations.cbegin(); it != m_animations.cend(); ++it)
            disconnect(it.key(), &QObject::destroyed, this, nullptr);
        m_animations.clear();
    }
    if ((scheme == m_scheme && systemPalette == m_systemPalette && accent == m_accent) || !isApplicationStyle())
        return;
    if (!m_systemPalette && themeOwnsPalette())
        QApplication::setPalette(QPalette());
    else
        QApplication::setPalette(QApplication::palette());
}

bool SvilaStyle::isApplicationStyle() const
{
    const QStyle *app = QApplication::style();
    for (const QObject *o = this; o; o = o->parent()) {
        if (o == app)
            return true;
    }
    return false;
}

bool SvilaStyle::themeOwnsPalette() const
{
    return QCoreApplication::testAttribute(Qt::AA_SetPalette) && QApplication::palette() == m_themePalette;
}

void SvilaStyle::repolishStyleSheet()
{
    if (isApplicationStyle() && !qApp->styleSheet().isEmpty())
        qApp->setStyleSheet(qApp->styleSheet());
}

void SvilaStyle::reclaimPalette()
{
    if (!m_systemPalette && isApplicationStyle() && themeOwnsPalette())
        QApplication::setPalette(QPalette());
}

QPalette SvilaStyle::standardPalette() const
{
    bool dark = m_scheme == Scheme::Dark;
    if (m_scheme == Scheme::Auto)
        dark = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    return makePalette(dark, m_accent);
}

void SvilaStyle::polish(QPalette &palette)
{
    if (!palette.resolveMask() && !m_polishingClasses)
        m_themePalette = palette;
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    if (m_systemPalette) {
        for (const QPalette::ColorGroup g : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
            if (!palette.isBrushSet(g, QPalette::Accent))
                palette.setColor(g, QPalette::Accent, palette.color(g, QPalette::Highlight));
        }
    }
#endif
    if (!m_systemPalette)
        palette = standardPalette();
}

bool SvilaStyle::compositing() const
{
    const QString platform = QGuiApplication::platformName();
    if (platform.startsWith(QLatin1String("wayland")) || platform == QLatin1String("windows")
        || platform == QLatin1String("cocoa"))
        return true;
#if SVILA_HAVE_XCB && QT_CONFIG(xcb)
    if (platform == QLatin1String("xcb")) {
        auto x11 = qApp->nativeInterface<QNativeInterface::QX11Application>();
        xcb_connection_t *c = x11 ? x11->connection() : nullptr;
        if (!c)
            return false;
        const char name[] = "_NET_WM_CM_S0";
        xcb_intern_atom_reply_t *atom = xcb_intern_atom_reply(c, xcb_intern_atom(c, 1, sizeof(name) - 1, name), nullptr);
        if (!atom)
            return false;
        const xcb_atom_t a = atom->atom;
        free(atom);
        if (a == XCB_ATOM_NONE)
            return false;
        xcb_get_selection_owner_reply_t *owner = xcb_get_selection_owner_reply(c, xcb_get_selection_owner(c, a), nullptr);
        if (!owner)
            return false;
        const bool active = owner->owner != XCB_NONE;
        free(owner);
        return active;
    }
#endif
    return false;
}

void SvilaStyle::trackBusy(const QWidget *widget) const
{
    auto bar = qobject_cast<const QProgressBar *>(widget);
    if (!bar)
        return;
    QProgressBar *b = const_cast<QProgressBar *>(bar);
    if (!m_busyBars.contains(b))
        m_busyBars.append(b);
    if (!m_busyTimer->isActive())
        m_busyTimer->start();
}

void SvilaStyle::advanceBusy()
{
    bool any = false;
    for (auto it = m_busyBars.begin(); it != m_busyBars.end();) {
        QProgressBar *bar = it->data();
        if (!bar) {
            it = m_busyBars.erase(it);
            continue;
        }
        if (bar->isVisible() && bar->minimum() == 0 && bar->maximum() == 0) {
            bar->update();
            any = true;
        }
        ++it;
    }
    if (!any)
        m_busyTimer->stop();
}

void SvilaStyle::polish(QWidget *widget)
{
    if (qobject_cast<QAbstractButton *>(widget) || qobject_cast<QComboBox *>(widget)
        || qobject_cast<QAbstractSpinBox *>(widget) || qobject_cast<QAbstractSlider *>(widget)
        || qobject_cast<QTabBar *>(widget) || qobject_cast<QHeaderView *>(widget)
        || qobject_cast<QLineEdit *>(widget) || qobject_cast<QMenuBar *>(widget)
        || qobject_cast<QSplitterHandle *>(widget) || qobject_cast<QGroupBox *>(widget))
        setHover(widget);
    if (auto view = qobject_cast<QAbstractItemView *>(widget))
        setHover(view->viewport());
    if (qobject_cast<QMdiSubWindow *>(widget) && widget->autoFillBackground()) {
        widget->setAutoFillBackground(false);
        widget->setProperty("_svila_autofill", true);
    }
    if ((qobject_cast<QMenu *>(widget) || widget->inherits("QTipLabel") || widget->inherits("QComboBoxPrivateContainer"))
        && widget->isWindow()
        && !widget->testAttribute(Qt::WA_WState_Created) && compositing()) {
        if (!widget->testAttribute(Qt::WA_TranslucentBackground)) {
            if (!widget->testAttribute(Qt::WA_NoSystemBackground))
                widget->setProperty("_svila_nosysbg", true);
            widget->setAttribute(Qt::WA_TranslucentBackground);
            widget->setProperty("_svila_set_translucent", true);
        }
        widget->setProperty("_svila_translucent", true);
        Qt::WindowFlags added = Qt::FramelessWindowHint;
        if (shadowMargin(widget))
            added |= Qt::NoDropShadowWindowHint;
        added &= ~widget->windowFlags();
        if (added) {
            widget->overrideWindowFlags(widget->windowFlags() | added);
            widget->setProperty("_svila_flags", added.toInt());
        }
    }
    QCommonStyle::polish(widget);
}

SvilaStyle::Animation *SvilaStyle::animationFor(const QWidget *widget, quint64 key, bool *created) const
{
    auto it = m_animations.find(widget);
    if (it == m_animations.end()) {
        it = m_animations.insert(widget, {});
        auto self = const_cast<SvilaStyle *>(this);
        connect(widget, &QObject::destroyed, self, [self](QObject *object) { self->m_animations.remove(object); });
    }
    auto a = it->find(key);
    *created = a == it->end();
    if (*created)
        a = it->insert(key, Animation());
    return &*a;
}

QRectF SvilaStyle::current(const Animation &a) const
{
    if (!a.live || a.duration <= 0)
        return a.to;
    const qreal t = qBound<qreal>(0.0, qreal(m_clock.elapsed() - a.start) / a.duration, 1.0);
    const qreal e = 1.0 - (1.0 - t) * (1.0 - t) * (1.0 - t);
    return QRectF(a.from.x() + (a.to.x() - a.from.x()) * e, a.from.y() + (a.to.y() - a.from.y()) * e,
                  a.from.width() + (a.to.width() - a.from.width()) * e, a.from.height() + (a.to.height() - a.from.height()) * e);
}

qreal SvilaStyle::animate(const QWidget *widget, quint64 key, bool on, int duration) const
{
    const qreal target = on ? 1.0 : 0.0;
    if (!widget || !m_animationsEnabled || duration <= 0)
        return target;
    bool created = false;
    Animation *a = animationFor(widget, key, &created);
    if (created) {
        a->from = a->to = QRectF(target, 0, 0, 0);
        return target;
    }
    if (a->to.x() != target) {
        const qreal now = current(*a).x();
        a->from = QRectF(now, 0, 0, 0);
        a->to = QRectF(target, 0, 0, 0);
        a->start = m_clock.elapsed();
        a->duration = qMax(1, qRound(duration * qAbs(target - now)));
        a->live = true;
        if (!m_animationTimer->isActive())
            m_animationTimer->start();
    }
    return current(*a).x();
}

QRectF SvilaStyle::slide(const QWidget *widget, quint64 key, int token, const QRectF &target, int duration) const
{
    if (!widget || !m_animationsEnabled || duration <= 0)
        return target;
    bool created = false;
    Animation *a = animationFor(widget, key, &created);
    if (created) {
        a->from = a->to = target;
        a->token = token;
        return target;
    }
    if (a->token != token) {
        a->from = current(*a);
        a->to = target;
        a->token = token;
        a->start = m_clock.elapsed();
        a->duration = duration;
        a->live = true;
        if (!m_animationTimer->isActive())
            m_animationTimer->start();
    } else if (a->live) {
        a->to = target;
    } else {
        a->from = a->to = target;
    }
    return current(*a);
}

void SvilaStyle::advanceAnimations()
{
    const qint64 now = m_clock.elapsed();
    bool any = false;
    for (auto it = m_animations.begin(); it != m_animations.end(); ++it) {
        bool touched = false;
        for (Animation &a : *it) {
            if (!a.live)
                continue;
            touched = true;
            if (now - a.start >= a.duration)
                a.live = false;
            else
                any = true;
        }
        if (touched)
            const_cast<QWidget *>(static_cast<const QWidget *>(it.key()))->update();
    }
    if (!any)
        m_animationTimer->stop();
}

void SvilaStyle::polish(QApplication *app)
{
    QCommonStyle::polish(app);
    app->installEventFilter(this);
    const QPalette base = QApplication::palette();
    const QScopedValueRollback<bool> guard(m_polishingClasses, true);
    for (const char *name : {"QToolButton", "QAbstractButton", "QCheckBox", "QRadioButton", "QHeaderView", "QAbstractItemView",
                             "QMessageBoxLabel", "QTabBar", "QLabel", "QGroupBox", "QMenu", "QMenuBar", "QTextEdit", "QTextControl",
                             "QLineEdit"}) {
        const QPalette own = QApplication::palette(name);
        if (own.resolveMask() != base.resolveMask() || own != base)
            QApplication::setPalette(own, name);
    }
}

void SvilaStyle::unpolish(QApplication *app)
{
    app->removeEventFilter(this);
    m_mnemonics = false;
    QCommonStyle::unpolish(app);
}

void SvilaStyle::setMnemonics(bool visible)
{
    if (m_mnemonics == visible)
        return;
    m_mnemonics = visible;
    const QWidgetList windows = QApplication::topLevelWidgets();
    for (QWidget *window : windows) {
        if (window->isVisible())
            window->update();
    }
}

void SvilaStyle::updateMnemonics()
{
    const bool alt = QGuiApplication::queryKeyboardModifiers() & Qt::AltModifier;
    const bool menuBar = qobject_cast<QMenuBar *>(QApplication::focusWidget());
    const bool menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
    setMnemonics(alt || menuBar || menu);
}

bool SvilaStyle::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::ApplicationPaletteChange:
        if (watched == qApp) {
            if (!m_systemPalette && QCoreApplication::testAttribute(Qt::AA_SetPalette))
                QTimer::singleShot(0, this, &SvilaStyle::reclaimPalette);
            const QStyle *app = QApplication::style();
            if (app != this && app->inherits("QStyleSheetStyle") && !qApp->styleSheet().isEmpty() && isApplicationStyle())
                m_sheetTimer->start();
        }
        break;
    case QEvent::KeyPress:
        if (static_cast<QKeyEvent *>(event)->key() == Qt::Key_Alt)
            setMnemonics(true);
        break;
    case QEvent::KeyRelease:
        if (m_mnemonics && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Alt)
            QTimer::singleShot(0, this, &SvilaStyle::updateMnemonics);
        break;
    case QEvent::FocusIn:
    case QEvent::Hide:
        if (m_mnemonics && watched->isWidgetType())
            QTimer::singleShot(0, this, &SvilaStyle::updateMnemonics);
        break;
    case QEvent::Show:
        if (auto widget = qobject_cast<QWidget *>(watched); widget && widget->windowType() == Qt::Popup) {
            if (const int m = shadowMargin(widget)) {
                QWindow *window = QGuiApplication::platformName().startsWith(QLatin1String("wayland")) ? widget->windowHandle() : nullptr;
                if (window) {
                    window->setProperty("_q_waylandPopupOffset", QVariant());
                    window->setProperty("_q_waylandPopupAnchorRect", QVariant());
                }
                const bool menu = qobject_cast<QMenu *>(widget);
                if (menu && qobject_cast<QMenu *>(QApplication::activePopupWidget()))
                    break;
                const QPoint shift(widget->isRightToLeft() ? m : -m, -m);
                if (!menu)
                    widget->setGeometry(widget->geometry().adjusted(-m, -m, m, -m));
                static const QVersionNumber qt = QLibraryInfo::version();
                QRect control;
                if (window && qt >= QVersionNumber(6, 12))
                    window->setProperty("_q_waylandPopupOffset", shift);
                else if (window && qt >= QVersionNumber(6, 11) && (control = waylandControlRect(widget)).isValid())
                    window->setProperty("_q_waylandPopupAnchorRect", control.translated(shift));
                else if (menu)
                    widget->move(widget->pos() + shift);
            }
        }
        break;
    case QEvent::MouseButtonPress:
    case QEvent::ApplicationDeactivate:
        setMnemonics(false);
        break;
    default:
        break;
    }
    return QCommonStyle::eventFilter(watched, event);
}

void SvilaStyle::unpolish(QWidget *widget)
{
    widget->setProperty("_svila_translucent", QVariant());
    if (widget->property("_svila_set_translucent").toBool()) {
        widget->setAttribute(Qt::WA_TranslucentBackground, false);
        widget->setProperty("_svila_set_translucent", QVariant());
    }
    if (widget->property("_svila_nosysbg").toBool()) {
        widget->setAttribute(Qt::WA_NoSystemBackground, false);
        widget->setProperty("_svila_nosysbg", QVariant());
    }
    clearHover(widget);
    if (auto view = qobject_cast<QAbstractItemView *>(widget))
        clearHover(view->viewport());
    if (const int added = widget->property("_svila_flags").toInt()) {
        const Qt::WindowFlags flags = widget->windowFlags() & ~Qt::WindowFlags::fromInt(added);
        widget->overrideWindowFlags(flags);
        if (QWindow *window = widget->windowHandle())
            window->setFlags(flags);
        widget->setProperty("_svila_flags", QVariant());
    }
    if (widget->property("_svila_autofill").toBool()) {
        widget->setAutoFillBackground(true);
        widget->setProperty("_svila_autofill", QVariant());
    }
    QCommonStyle::unpolish(widget);
}

void SvilaStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *opt, QPainter *p, const QWidget *w) const
{
    const QPalette &pal = opt->palette;
    const bool enabled = opt->state & State_Enabled;
    const bool hover = enabled && (opt->state & State_MouseOver);
    const bool sunken = opt->state & State_Sunken;
    const bool on = opt->state & State_On;
    const QRectF r = opt->rect;

    switch (element) {
    case PE_PanelButtonCommand:
    case PE_PanelButtonBevel: {
        auto btn = qstyleoption_cast<const QStyleOptionButton *>(opt);
        const bool flat = btn && (btn->features & QStyleOptionButton::Flat);
        const bool def = btn && (btn->features & QStyleOptionButton::DefaultButton) && !flat;
        drawButtonPanel(p, opt->rect, pal, enabled, flat, def, animate(w, animationKey(HoverKey), hover), sunken, on,
                        animate(w, animationKey(FocusKey), keyboardFocus(opt)));
        return;
    }
    case PE_PanelButtonTool:
    case PE_IndicatorButtonDropDown: {
        const bool autoRaise = opt->state & State_AutoRaise;
        const bool raised = hover || (autoRaise && enabled && (opt->state & State_Raised));
        drawButtonPanel(p, opt->rect, pal, enabled, autoRaise, false, animate(w, animationKey(HoverKey), raised), sunken, on,
                        keyboardFocus(opt));
        return;
    }
    case PE_FrameFocusRect:
        if (((opt->state & State_Item) || !w || qobject_cast<const QAbstractItemView *>(w)
             || (w->parentWidget() && qobject_cast<const QAbstractItemView *>(w->parentWidget())))
            && !comboPopupView(w))
            strokeRounded(p, r, 2.0, (opt->state & State_Selected) ? withAlpha(pal.color(QPalette::HighlightedText), 0.85)
                                                                     : withAlpha(accentColor(pal), 0.8));
        return;
    case PE_FrameDefaultButton:
    case PE_FrameButtonTool:
    case PE_FrameButtonBevel:
    case PE_FrameStatusBarItem:
    case PE_FrameTabBarBase:
    case PE_FrameMenu:
    case PE_PanelToolBar:
    case PE_PanelMenuBar:
    case PE_IndicatorDockWidgetResizeHandle:
        return;
    case PE_PanelLineEdit:
        if (auto f = qstyleoption_cast<const QStyleOptionFrame *>(opt)) {
            if (f->lineWidth > 0)
                drawField(p, opt->rect, pal, enabled, animate(w, animationKey(HoverKey), hover),
                          animate(w, animationKey(FocusKey), opt->state & State_HasFocus));
            else
                p->fillRect(opt->rect, pal.brush(QPalette::Base));
        }
        return;
    case PE_FrameLineEdit:
        if (opt->state & State_HasFocus && enabled)
            strokeRounded(p, r, Radius, accentColor(pal), 2.0);
        else
            strokeRounded(p, r, Radius, fieldOutline(pal, hover), 1.0);
        return;
    case PE_Frame:
        if (w && w->inherits("QComboBoxPrivateContainer")) {
            if (const int m = shadowMargin(w)) {
                auto combo = qobject_cast<const QComboBox *>(w->parentWidget());
                if (!combo || combo->isEditable())
                    drawPopupPanel(p, r, m, pal);
                return;
            }
            p->fillRect(opt->rect, menuBackground(pal));
            strokeRounded(p, r, 0, outlineColor(pal));
            return;
        }
        if (hasBaseViewport(w))
            fillRounded(p, r, Radius - 1, pal.color(QPalette::Base));
        strokeRounded(p, r, Radius - 1, outlineColor(pal));
        return;
    case PE_FrameGroupBox:
        if (auto f = qstyleoption_cast<const QStyleOptionFrame *>(opt)) {
            if (f->features & QStyleOptionFrame::Flat)
                return;
        }
        fillRounded(p, r, MenuRadius, cardColor(pal));
        strokeRounded(p, r, MenuRadius, mix(cardColor(pal), pal.color(QPalette::WindowText), 0.13));
        return;
    case PE_FrameTabWidget: {
        auto twf = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(opt);
        const QRect band = twf && twf->lineWidth > 0 ? tabBand(twf) : QRect();
        if (band.isValid()) {
            QPainterPath clip;
            clip.addRoundedRect(r, MenuRadius, MenuRadius);
            p->save();
            p->setRenderHint(QPainter::Antialiasing);
            p->setClipPath(clip);
            p->fillRect(band, tabStripColor(pal));
            p->restore();
            const QColor line = outlineColor(pal);
            switch (twf->shape) {
            case QTabBar::RoundedSouth:
            case QTabBar::TriangularSouth:
                drawLine(p, QPointF(r.left(), band.top() - 0.5), QPointF(r.right() + 1, band.top() - 0.5), line);
                break;
            case QTabBar::RoundedWest:
            case QTabBar::TriangularWest:
                drawLine(p, QPointF(band.right() + 1.5, r.top()), QPointF(band.right() + 1.5, r.bottom() + 1), line);
                break;
            case QTabBar::RoundedEast:
            case QTabBar::TriangularEast:
                drawLine(p, QPointF(band.left() - 0.5, r.top()), QPointF(band.left() - 0.5, r.bottom() + 1), line);
                break;
            default:
                drawLine(p, QPointF(r.left(), band.bottom() + 1.5), QPointF(r.right() + 1, band.bottom() + 1.5), line);
                break;
            }
        }
        strokeRounded(p, r, MenuRadius, outlineColor(pal));
        return;
    }
    case PE_FrameWindow: {
        auto f = qstyleoption_cast<const QStyleOptionFrame *>(opt);
        if (!f || f->lineWidth <= 0) {
            p->fillRect(opt->rect, pal.color(QPalette::Window));
            return;
        }
        fillRounded(p, r, Radius, pal.color(QPalette::Window));
        strokeRounded(p, r, Radius, outlineColor(pal));
        return;
    }
    case PE_FrameDockWidget:
        strokeRounded(p, r, 0, outlineColor(pal));
        return;
    case PE_IndicatorTabTearLeft:
    case PE_IndicatorTabTearRight: {
        auto tab = qstyleoption_cast<const QStyleOptionTab *>(opt);
        const bool vertical = tab && (tab->shape == QTabBar::RoundedWest || tab->shape == QTabBar::RoundedEast
                                      || tab->shape == QTabBar::TriangularWest || tab->shape == QTabBar::TriangularEast);
        bool start = element == PE_IndicatorTabTearLeft;
        if (!vertical && opt->direction == Qt::RightToLeft)
            start = !start;
        QLinearGradient g = vertical ? QLinearGradient(0, r.top(), 0, r.bottom() + 1) : QLinearGradient(r.left(), 0, r.right() + 1, 0);
        const QColor bg = tabStripColor(pal);
        g.setColorAt(start ? 0.0 : 1.0, bg);
        g.setColorAt(start ? 1.0 : 0.0, withAlpha(bg, 0.0));
        p->fillRect(opt->rect, g);
        return;
    }
    case PE_PanelMenu: {
        const QColor bg = menuBackground(pal);
        const QColor border = mix(bg, pal.color(QPalette::WindowText), isDark(pal) ? 0.20 : 0.16);
        if (w && w->isWindow() && w->testAttribute(Qt::WA_TranslucentBackground)) {
            drawPopupPanel(p, r, shadowMargin(w), pal);
        } else {
            p->fillRect(opt->rect, bg);
            strokeRounded(p, r, 0, border);
        }
        return;
    }
    case PE_PanelTipLabel: {
        const QColor bg = pal.color(QPalette::ToolTipBase);
        if (w && w->isWindow() && w->testAttribute(Qt::WA_TranslucentBackground))
            fillRounded(p, r, Radius, bg);
        else
            p->fillRect(opt->rect, bg);
        return;
    }
    case PE_IndicatorCheckBox:
    case PE_IndicatorItemViewItemCheck: {
        const QWidget *aw = element == PE_IndicatorCheckBox ? w : nullptr;
        const QRectF box = centeredSquare(r, qMin<qreal>(IndicatorSize, qMin(r.width(), r.height())));
        const bool partial = opt->state & State_NoChange;
        const QColor acc = accentColor(pal);
        const bool focus = keyboardFocus(opt);
        const qreal t = animate(aw, animationKey(CheckKey), on || partial);
        const qreal h = animate(aw, animationKey(HoverKey), hover);
        if (t < 1.0) {
            fillRounded(p, box, 4, sunken ? mix(pal.color(QPalette::Base), pal.color(QPalette::Text), 0.12) : pal.color(QPalette::Base));
            if (focus)
                strokeRounded(p, box, 4, acc, 2.0);
            else
                strokeRounded(p, box, 4, mix(fieldOutline(pal, true), mix(fieldOutline(pal, true), acc, 0.6), h), 1.0);
        }
        if (t > 0.0) {
            p->save();
            p->setOpacity(p->opacity() * t);
            fillRounded(p, box, 4, sunken ? acc.darker(110) : acc);
            const QColor mark = pal.color(QPalette::HighlightedText);
            if (partial) {
                p->setRenderHint(QPainter::Antialiasing);
                p->setPen(QPen(mark, 2.0, Qt::SolidLine, Qt::RoundCap));
                const QPointF c = box.center();
                p->drawLine(QPointF(c.x() - box.width() * 0.25, c.y()), QPointF(c.x() + box.width() * 0.25, c.y()));
            } else {
                drawCheckMark(p, box, mark);
            }
            if (focus)
                strokeRounded(p, box, 4, acc.darker(135), 2.0);
            p->restore();
        }
        return;
    }
    case PE_IndicatorRadioButton: {
        const QRectF box = centeredSquare(r, qMin<qreal>(IndicatorSize, qMin(r.width(), r.height())));
        const qreal rad = box.width() / 2.0;
        const QColor acc = accentColor(pal);
        const bool focus = keyboardFocus(opt);
        const qreal t = animate(w, animationKey(CheckKey), on);
        const qreal h = animate(w, animationKey(HoverKey), hover);
        if (t < 1.0) {
            fillRounded(p, box, rad, sunken ? mix(pal.color(QPalette::Base), pal.color(QPalette::Text), 0.12) : pal.color(QPalette::Base));
            if (focus)
                strokeRounded(p, box, rad, acc, 2.0);
            else
                strokeRounded(p, box, rad, mix(fieldOutline(pal, true), mix(fieldOutline(pal, true), acc, 0.6), h), 1.0);
        }
        if (t > 0.0) {
            p->save();
            p->setOpacity(p->opacity() * t);
            fillRounded(p, box, rad, sunken ? acc.darker(110) : acc);
            const qreal dot = box.width() * (0.2 + 0.2 * t);
            fillRounded(p, centeredSquare(box, dot), dot / 2.0, pal.color(QPalette::HighlightedText));
            if (focus)
                strokeRounded(p, box, rad, acc.darker(135), 2.0);
            p->restore();
        }
        return;
    }
    case PE_IndicatorMenuCheckMark:
        drawCheckMark(p, centeredSquare(r, 16), pal.color(QPalette::Text), 1.8);
        return;
    case PE_IndicatorArrowUp:
    case PE_IndicatorSpinUp:
        drawChevron(p, r, Qt::UpArrow, pal.color(QPalette::ButtonText), qMin<qreal>(8, r.width() - 2));
        return;
    case PE_IndicatorArrowDown:
    case PE_IndicatorSpinDown:
        drawChevron(p, r, Qt::DownArrow, pal.color(QPalette::ButtonText), qMin<qreal>(8, r.width() - 2));
        return;
    case PE_IndicatorArrowLeft:
        drawChevron(p, r, Qt::LeftArrow, pal.color(QPalette::ButtonText), qMin<qreal>(8, r.height() - 2));
        return;
    case PE_IndicatorArrowRight:
        drawChevron(p, r, Qt::RightArrow, pal.color(QPalette::ButtonText), qMin<qreal>(8, r.height() - 2));
        return;
    case PE_IndicatorSpinPlus:
    case PE_IndicatorSpinMinus: {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(QPen(pal.color(QPalette::ButtonText), 1.5, Qt::SolidLine, Qt::RoundCap));
        const QPointF c = r.center();
        p->drawLine(QPointF(c.x() - 4, c.y()), QPointF(c.x() + 4, c.y()));
        if (element == PE_IndicatorSpinPlus)
            p->drawLine(QPointF(c.x(), c.y() - 4), QPointF(c.x(), c.y() + 4));
        p->restore();
        return;
    }
    case PE_IndicatorHeaderArrow:
        if (auto h = qstyleoption_cast<const QStyleOptionHeader *>(opt)) {
            const QColor c = withAlpha(pal.color(QPalette::Text), 0.7);
            if (h->sortIndicator == QStyleOptionHeader::SortUp)
                drawChevron(p, r, Qt::UpArrow, c, 8);
            else if (h->sortIndicator == QStyleOptionHeader::SortDown)
                drawChevron(p, r, Qt::DownArrow, c, 8);
        }
        return;
    case PE_IndicatorBranch:
        if (opt->state & State_Children) {
            Qt::ArrowType dir = (opt->state & State_Open) ? Qt::DownArrow
                                : opt->direction == Qt::RightToLeft ? Qt::LeftArrow : Qt::RightArrow;
            const QColor c = (opt->state & State_Selected) ? pal.color(QPalette::HighlightedText)
                                                           : withAlpha(pal.color(QPalette::Text), 0.7);
            drawChevron(p, centeredSquare(r, 12), dir, c, 8);
        }
        return;
    case PE_PanelItemViewItem:
        if (auto v = qstyleoption_cast<const QStyleOptionViewItem *>(opt)) {
            const QPalette::ColorGroup cg = !enabled ? QPalette::Disabled
                                            : (opt->state & State_Active) ? QPalette::Normal : QPalette::Inactive;
            if (comboPopupView(w)) {
                if (opt->state & State_Selected)
                    fillRounded(p, QRectF(v->rect).adjusted(0, 1, 0, -1), Radius - 1,
                                mix(menuBackground(pal), pal.color(QPalette::Text), 0.09));
                return;
            }
            if (v->backgroundBrush.style() != Qt::NoBrush)
                p->fillRect(v->rect, v->backgroundBrush);
            if (opt->state & State_Selected)
                p->fillRect(v->rect, pal.brush(cg, QPalette::Highlight));
            else if (hover)
                p->fillRect(v->rect, withAlpha(pal.color(QPalette::Text), 0.06));
        }
        return;
    case PE_PanelScrollAreaCorner:
        p->fillRect(opt->rect, pal.brush(hasBaseViewport(w) ? QPalette::Base : QPalette::Window));
        return;
    case PE_IndicatorToolBarHandle: {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(Qt::NoPen);
        p->setBrush(withAlpha(pal.color(QPalette::WindowText), 0.35));
        const QPointF c = r.center();
        const bool horizontal = opt->state & State_Horizontal;
        for (int i = -1; i <= 1; ++i) {
            const QPointF d = horizontal ? QPointF(0, i * 5) : QPointF(i * 5, 0);
            p->drawEllipse(c + d, 1.2, 1.2);
        }
        p->restore();
        return;
    }
    case PE_IndicatorToolBarSeparator: {
        const QColor c = outlineColor(pal);
        const QPointF c0 = r.center();
        if (opt->state & State_Horizontal)
            drawLine(p, QPointF(qRound(c0.x()), r.top() + 4), QPointF(qRound(c0.x()), r.bottom() - 4), c);
        else
            drawLine(p, QPointF(r.left() + 4, qRound(c0.y())), QPointF(r.right() - 4, qRound(c0.y())), c);
        return;
    }
    case PE_IndicatorTabClose: {
        bool visible = (opt->state & State_Selected) || hover || sunken;
        if (!visible && w) {
            if (auto bar = qobject_cast<const QTabBar *>(w->parentWidget()); bar && bar->underMouse()) {
                const int index = bar->tabAt(w->geometry().center());
                visible = index >= 0 && bar->tabAt(bar->mapFromGlobal(QCursor::pos())) == index;
            }
        }
        if (!visible)
            return;
        const QRectF c = centeredSquare(r, 16);
        if (enabled && (sunken || hover))
            fillRounded(p, c, 8, withAlpha(pal.color(QPalette::WindowText), sunken ? 0.22 : 0.12));
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(QPen(withAlpha(pal.color(QPalette::WindowText), 0.8), 1.5, Qt::SolidLine, Qt::RoundCap));
        const QPointF m = c.center();
        p->drawLine(m + QPointF(-3.5, -3.5), m + QPointF(3.5, 3.5));
        p->drawLine(m + QPointF(-3.5, 3.5), m + QPointF(3.5, -3.5));
        p->restore();
        return;
    }
    default:
        break;
    }
    QCommonStyle::drawPrimitive(element, opt, p, w);
}

void SvilaStyle::drawControl(ControlElement element, const QStyleOption *opt, QPainter *p, const QWidget *w) const
{
    const QPalette &pal = opt->palette;
    const bool enabled = opt->state & State_Enabled;
    const bool hover = enabled && (opt->state & State_MouseOver);

    switch (element) {
    case CE_PushButtonBevel:
        if (auto btn = qstyleoption_cast<const QStyleOptionButton *>(opt)) {
            if (btn->features & QStyleOptionButton::CommandLinkButton) {
                drawButtonPanel(p, btn->rect, pal, enabled, true, false, animate(w, animationKey(HoverKey), hover), btn->state & State_Sunken,
                                btn->state & State_On, keyboardFocus(btn));
                return;
            }
            proxy()->drawPrimitive(PE_PanelButtonCommand, btn, p, w);
            if (btn->features & QStyleOptionButton::HasMenu) {
                QStyleOptionButton arrow = *btn;
                const QRect ar(btn->rect.right() - 20, btn->rect.top(), 16, btn->rect.height());
                arrow.rect = visualRect(btn->direction, btn->rect, ar);
                const bool def = (btn->features & QStyleOptionButton::DefaultButton) && !(btn->features & QStyleOptionButton::Flat) && enabled;
                if (def)
                    arrow.palette.setColor(QPalette::ButtonText, pal.color(QPalette::HighlightedText));
                proxy()->drawPrimitive(PE_IndicatorArrowDown, &arrow, p, w);
            }
            return;
        }
        break;
    case CE_PushButtonLabel:
        if (auto btn = qstyleoption_cast<const QStyleOptionButton *>(opt)) {
            if ((btn->features & QStyleOptionButton::DefaultButton) && !(btn->features & QStyleOptionButton::Flat) && enabled) {
                QStyleOptionButton b = *btn;
                b.palette.setColor(QPalette::ButtonText, pal.color(QPalette::HighlightedText));
                QCommonStyle::drawControl(element, &b, p, w);
                return;
            }
        }
        break;
    case CE_ShapedFrame:
        if (auto f = qstyleoption_cast<const QStyleOptionFrame *>(opt)) {
            const QColor c = outlineColor(pal);
            switch (f->frameShape) {
            case QFrame::NoFrame:
                return;
            case QFrame::HLine: {
                const int y = f->rect.center().y();
                drawLine(p, QPointF(f->rect.left(), y + 0.5), QPointF(f->rect.right() + 1, y + 0.5), c);
                return;
            }
            case QFrame::VLine: {
                const int x = f->rect.center().x();
                drawLine(p, QPointF(x + 0.5, f->rect.top()), QPointF(x + 0.5, f->rect.bottom() + 1), c);
                return;
            }
            default:
                proxy()->drawPrimitive(PE_Frame, f, p, w);
                return;
            }
        }
        break;
    case CE_ProgressBarGroove:
        if (opt->rect.isValid())
            fillRounded(p, opt->rect, ProgressThickness / 2.0, withAlpha(pal.color(QPalette::WindowText), 0.13));
        return;
    case CE_ProgressBarContents:
        if (auto pb = qstyleoption_cast<const QStyleOptionProgressBar *>(opt)) {
            const QRectF g = pb->rect;
            if (!g.isValid())
                return;
            const bool horizontal = pb->state & State_Horizontal;
            const qreal len = horizontal ? g.width() : g.height();
            const QColor acc = accentColor(pal);
            if (pb->minimum == 0 && pb->maximum == 0) {
                trackBusy(w);
                const qreal chunk = len * 0.3;
                const qreal t = (m_clock.elapsed() % 1600) / 1600.0;
                qreal u = t < 0.5 ? t * 2.0 : 2.0 - t * 2.0;
                u = u * u * (3.0 - 2.0 * u);
                const qreal off = u * (len - chunk);
                const QRectF c = horizontal ? QRectF(g.left() + off, g.top(), chunk, g.height())
                                            : QRectF(g.left(), g.top() + off, g.width(), chunk);
                fillRounded(p, c, ProgressThickness / 2.0, acc);
                return;
            }
            const qint64 range = qint64(pb->maximum) - pb->minimum;
            if (range <= 0)
                return;
            const qreal frac = qBound<qreal>(0.0, qreal(qint64(pb->progress) - pb->minimum) / range, 1.0);
            const qreal fill = len * frac;
            if (fill <= 0.0)
                return;
            bool reverse = horizontal ? (pb->direction == Qt::RightToLeft) : true;
            if (pb->invertedAppearance)
                reverse = !reverse;
            QRectF c;
            if (horizontal)
                c = reverse ? QRectF(g.right() - fill, g.top(), fill, g.height()) : QRectF(g.left(), g.top(), fill, g.height());
            else
                c = reverse ? QRectF(g.left(), g.bottom() - fill, g.width(), fill) : QRectF(g.left(), g.top(), g.width(), fill);
            fillRounded(p, c, ProgressThickness / 2.0, acc);
        }
        return;
    case CE_ProgressBarLabel:
        if (auto pb = qstyleoption_cast<const QStyleOptionProgressBar *>(opt)) {
            if (!pb->textVisible || !(pb->state & State_Horizontal) || !pb->rect.isValid())
                return;
            proxy()->drawItemText(p, pb->rect, Qt::AlignVCenter | Qt::AlignRight | Qt::TextSingleLine, pal, enabled,
                                  pb->text, QPalette::WindowText);
        }
        return;
    case CE_MenuEmptyArea:
        if (w && w->inherits("QComboBoxListView"))
            p->fillRect(opt->rect, menuBackground(pal));
        return;
    case CE_MenuBarEmptyArea:
    case CE_ToolBar:
        return;
    case CE_MenuScroller:
        p->fillRect(opt->rect, menuBackground(pal));
        drawChevron(p, opt->rect, (opt->state & State_DownArrow) ? Qt::DownArrow : Qt::UpArrow, pal.color(QPalette::Text), 8);
        return;
    case CE_MenuItem:
        if (auto mi = qstyleoption_cast<const QStyleOptionMenuItem *>(opt)) {
            const bool combo = qobject_cast<const QComboBox *>(w);
            QRect r = mi->rect;
            if (combo) {
                if (pal.brush(QPalette::Window) == QApplication::palette("QMenu").brush(QPalette::Window))
                    p->fillRect(mi->rect, menuBackground(pal));
                r.adjust(4, 0, -4, 0);
            }
            const QColor fg = pal.color(QPalette::Text);
            if (mi->menuItemType == QStyleOptionMenuItem::Separator) {
                const int y = r.center().y();
                drawLine(p, QPointF(r.left() + 6, y + 0.5), QPointF(r.right() - 5, y + 0.5),
                         mix(menuBackground(pal), pal.color(QPalette::WindowText), 0.14));
                return;
            }
            const bool selected = enabled && (mi->state & State_Selected);
            if (selected)
                fillRounded(p, r, Radius - 1, mix(menuBackground(pal), pal.color(QPalette::Text), 0.09));
            int x = r.left() + 8;
            if (mi->menuHasCheckableItems && !combo) {
                const QRect cr = visualRect(mi->direction, r, QRect(x, r.top(), 16, r.height()));
                if (mi->checked) {
                    if (mi->checkType == QStyleOptionMenuItem::Exclusive)
                        fillRounded(p, centeredSquare(cr, 7), 3.5, fg);
                    else
                        drawCheckMark(p, centeredSquare(cr, 16), fg, 1.8);
                }
                x += 16 + 6;
            }
            const int iconColumn = combo && mi->icon.isNull() ? 0 : mi->maxIconWidth;
            if (iconColumn > 0) {
                const int iw = iconColumn;
                if (!mi->icon.isNull()) {
                    const int is = proxy()->pixelMetric(PM_SmallIconSize, opt, w);
                    const QIcon::Mode mode = !enabled ? QIcon::Disabled : selected ? QIcon::Active : QIcon::Normal;
                    const QPixmap pm = mi->icon.pixmap(QSize(is, is), p->device() ? p->device()->devicePixelRatio() : qApp->devicePixelRatio(), mode, mi->checked ? QIcon::On : QIcon::Off);
                    const QRect ir = visualRect(mi->direction, r, QRect(x, r.top(), iw, r.height()));
                    proxy()->drawItemPixmap(p, ir, Qt::AlignCenter, pm);
                }
                x += iw + 4;
            }
            QString text = mi->text;
            QString shortcut;
            const int tab = text.indexOf(QLatin1Char('\t'));
            if (tab >= 0) {
                shortcut = text.mid(tab + 1);
                text = text.left(tab);
            }
            const QRect tr = visualRect(mi->direction, r, QRect(x, r.top(), r.right() - (combo ? 8 : 26) - x, r.height()));
            int flags = Qt::AlignVCenter | Qt::TextShowMnemonic | Qt::TextDontClip | Qt::TextSingleLine;
            if (!proxy()->styleHint(SH_UnderlineShortcut, mi, w))
                flags |= Qt::TextHideMnemonic;
            QFont font = mi->font;
            if (mi->menuItemType == QStyleOptionMenuItem::DefaultItem)
                font.setBold(true);
            p->save();
            p->setFont(font);
            p->setPen(fg);
            p->drawText(tr, flags | visualAlignment(mi->direction, Qt::AlignLeft), text);
            if (!shortcut.isEmpty()) {
                p->setPen(withAlpha(fg, 0.55));
                p->drawText(tr, flags | visualAlignment(mi->direction, Qt::AlignRight), shortcut);
            }
            p->restore();
            if (mi->menuItemType == QStyleOptionMenuItem::SubMenu) {
                const QRect ar = visualRect(mi->direction, r, QRect(r.right() - 22, r.top(), 16, r.height()));
                drawChevron(p, ar, mi->direction == Qt::RightToLeft ? Qt::LeftArrow : Qt::RightArrow, fg, 8);
            }
        }
        return;
    case CE_MenuBarItem:
        if (auto mi = qstyleoption_cast<const QStyleOptionMenuItem *>(opt)) {
            const bool down = opt->state & State_Sunken;
            const bool selected = enabled && (opt->state & State_Selected);
            if (down || selected)
                fillRounded(p, QRectF(mi->rect).adjusted(1, 2, -1, -2), Radius - 1,
                            mix(pal.color(QPalette::Window), pal.color(QPalette::WindowText), down ? 0.13 : 0.08));
            if (!mi->icon.isNull()) {
                const int extent = proxy()->pixelMetric(PM_SmallIconSize, mi, w);
                const QPixmap pm = mi->icon.pixmap(QSize(extent, extent), p->device() ? p->device()->devicePixelRatio() : qApp->devicePixelRatio(),
                                                   enabled ? QIcon::Normal : QIcon::Disabled);
                proxy()->drawItemPixmap(p, mi->rect, Qt::AlignCenter, pm);
                return;
            }
            int flags = Qt::AlignCenter | Qt::TextShowMnemonic | Qt::TextDontClip | Qt::TextSingleLine;
            if (!proxy()->styleHint(SH_UnderlineShortcut, mi, w))
                flags |= Qt::TextHideMnemonic;
            proxy()->drawItemText(p, mi->rect, flags, pal, enabled, mi->text, QPalette::WindowText);
        }
        return;
    case CE_TabBarTabShape:
        if (auto tab = qstyleoption_cast<const QStyleOptionTab *>(opt)) {
            const bool selected = tab->state & State_Selected;
            const bool vertical = verticalTabs(tab->shape);
            const bool dark = isDark(pal);
            if (!tabBarInPane(w)) {
                const bool first = tab->position == QStyleOptionTab::Beginning || tab->position == QStyleOptionTab::OnlyOneTab;
                const bool last = tab->position == QStyleOptionTab::End || tab->position == QStyleOptionTab::OnlyOneTab;
                const bool rtl = !vertical && tab->direction == Qt::RightToLeft;
                const bool lead = rtl ? last : first;
                const bool trail = rtl ? first : last;
                const qreal reach = 2 * MenuRadius;
                const QRectF segment = tab->rect;
                const QRectF extended = vertical ? segment.adjusted(0, lead ? 0 : -reach, 0, trail ? 0 : reach)
                                                 : segment.adjusted(lead ? 0 : -reach, 0, trail ? 0 : reach, 0);
                p->save();
                p->setClipRect(segment);
                fillRounded(p, extended, MenuRadius, tabStripColor(pal));
                p->restore();
            }
            const QRectF r = vertical ? QRectF(tab->rect).adjusted(3, 2, -3, -2) : QRectF(tab->rect).adjusted(2, 3, -2, -3);
            const QColor ink = pal.color(QPalette::WindowText);
            const QWidget *aw = tab->tabIndex >= 0 ? w : nullptr;
            const qreal h = animate(aw, animationKey(TabHoverKey, quint64(tab->tabIndex + 1)), hover && !selected);
            if (h > 0.0)
                fillRounded(p, r, Radius, withAlpha(ink, (dark ? 0.045 : 0.06) * h));
            if (selected) {
                const QRectF card = slide(aw, animationKey(TabPillKey), tab->tabIndex + 1, r);
                fillRounded(p, card.translated(0, 1), Radius, withAlpha(pal.color(QPalette::Shadow), dark ? 0.45 : 0.12));
                fillRounded(p, card, Radius, tabCardColor(pal));
                strokeRounded(p, card, Radius, withAlpha(ink, dark ? 0.08 : 0.10));
                if (keyboardFocus(opt))
                    strokeRounded(p, r, Radius, accentColor(pal), 2.0);
            }
        }
        return;
    case CE_TabBarTabLabel:
        if (auto tab = qstyleoption_cast<const QStyleOptionTab *>(opt)) {
            QPalette lp = pal;
            if (!(tab->state & State_Selected))
                lp.setColor(QPalette::WindowText, mix(pal.color(QPalette::WindowText), pal.color(QPalette::Window), 0.22));
            QStyleOptionTab copy(*tab);
            copy.palette = lp;
            if (verticalTabs(tab->shape)) {
                QCommonStyle::drawControl(element, &copy, p, w);
                return;
            }
            copy.text.clear();
            QCommonStyle::drawControl(element, &copy, p, w);
            int flags = visualAlignment(tab->direction, Qt::AlignLeft) | Qt::AlignVCenter | Qt::TextShowMnemonic | Qt::TextSingleLine;
            if (!proxy()->styleHint(SH_UnderlineShortcut, tab, w))
                flags |= Qt::TextHideMnemonic;
            proxy()->drawItemText(p, proxy()->subElementRect(SE_TabBarTabText, tab, w), flags, lp, enabled, tab->text, QPalette::WindowText);
        }
        return;
    case CE_HeaderSection:
        if (auto h = qstyleoption_cast<const QStyleOptionHeader *>(opt)) {
            const QRect r = h->rect;
            QColor bg = pal.color(QPalette::Base);
            if (enabled && (h->state & State_Sunken))
                bg = mix(bg, pal.color(QPalette::Text), 0.10);
            else if (hover)
                bg = mix(bg, pal.color(QPalette::Text), 0.05);
            p->fillRect(r, bg);
            const QColor line = mix(pal.color(QPalette::Base), pal.color(QPalette::Text), 0.14);
            const bool last = h->position == QStyleOptionHeader::End || h->position == QStyleOptionHeader::OnlyOneSection;
            if (h->orientation == Qt::Horizontal) {
                drawLine(p, QPointF(r.left(), r.bottom() + 0.5), QPointF(r.right() + 1, r.bottom() + 0.5), line);
                if (!last) {
                    const qreal x = (h->direction == Qt::RightToLeft ? r.left() : r.right()) + 0.5;
                    drawLine(p, QPointF(x, r.top() + 6), QPointF(x, r.bottom() - 5), line);
                }
            } else {
                const qreal x = (h->direction == Qt::RightToLeft ? r.left() : r.right()) + 0.5;
                drawLine(p, QPointF(x, r.top()), QPointF(x, r.bottom() + 1), line);
                if (!last)
                    drawLine(p, QPointF(r.left() + 4, r.bottom() + 0.5), QPointF(r.right() - 3, r.bottom() + 0.5), line);
            }
        }
        return;
    case CE_HeaderLabel:
        if (auto h = qstyleoption_cast<const QStyleOptionHeader *>(opt)) {
            QStyleOptionHeader copy(*h);
            copy.palette.setColor(QPalette::ButtonText, pal.color(QPalette::Text));
            QCommonStyle::drawControl(element, &copy, p, w);
            return;
        }
        break;
    case CE_HeaderEmptyArea: {
        const QRect r = opt->rect;
        p->fillRect(r, pal.brush(QPalette::Base));
        const QColor line = mix(pal.color(QPalette::Base), pal.color(QPalette::Text), 0.14);
        if (opt->state & State_Horizontal)
            drawLine(p, QPointF(r.left(), r.bottom() + 0.5), QPointF(r.right() + 1, r.bottom() + 0.5), line);
        else {
            const qreal x = (opt->direction == Qt::RightToLeft ? r.left() : r.right()) + 0.5;
            drawLine(p, QPointF(x, r.top()), QPointF(x, r.bottom() + 1), line);
        }
        return;
    }
    case CE_RubberBand: {
        const QColor acc = accentColor(pal);
        p->fillRect(opt->rect, withAlpha(acc, 0.2));
        strokeRounded(p, opt->rect, 0, acc);
        return;
    }
    case CE_ItemViewItem:
        if (comboPopupView(w)) {
            if (auto v = qstyleoption_cast<const QStyleOptionViewItem *>(opt)) {
                QStyleOptionViewItem item = *v;
                item.rect = v->rect.adjusted(4, 0, -4, 0);
                item.palette.setColor(QPalette::HighlightedText, pal.color(QPalette::Text));
                QCommonStyle::drawControl(element, &item, p, w);
                return;
            }
        }
        break;
    case CE_ToolBoxTabShape:
        if (auto tb = qstyleoption_cast<const QStyleOptionToolBox *>(opt)) {
            const bool selected = tb->state & State_Selected;
            const bool down = tb->state & State_Sunken;
            const qreal level = !enabled ? 0.0 : down ? 0.18 : selected ? (hover ? 0.13 : 0.10) : hover ? 0.07 : 0.0;
            const QRectF shape = QRectF(tb->rect).adjusted(0, 1, 0, -1);
            if (level > 0.0)
                fillRounded(p, shape, Radius, buttonFill(pal, level));
            if (keyboardFocus(tb))
                strokeRounded(p, shape, Radius, accentColor(pal), 2.0);
        }
        return;
    case CE_ToolBoxTabLabel:
        if (auto tb = qstyleoption_cast<const QStyleOptionToolBox *>(opt)) {
            const QRect r = tb->rect;
            const int chevron = 16;
            QRect cr(r.left() + 10, r.top(), r.width() - 20 - chevron - 6, r.height());
            if (!tb->icon.isNull()) {
                const int is = proxy()->pixelMetric(PM_SmallIconSize, tb, w);
                const QRect ir(cr.left(), r.top() + (r.height() - is) / 2, is, is);
                tb->icon.paint(p, visualRect(tb->direction, r, ir), Qt::AlignCenter, enabled ? QIcon::Normal : QIcon::Disabled);
                cr.setLeft(cr.left() + is + 6);
            }
            int flags = Qt::AlignVCenter | Qt::TextShowMnemonic | Qt::TextSingleLine | visualAlignment(tb->direction, Qt::AlignLeft);
            if (!proxy()->styleHint(SH_UnderlineShortcut, tb, w))
                flags |= Qt::TextHideMnemonic;
            proxy()->drawItemText(p, visualRect(tb->direction, r, cr), flags, pal, enabled,
                                  tb->fontMetrics.elidedText(tb->text, Qt::ElideRight, cr.width()), QPalette::ButtonText);
            const QRect ar(r.right() - 10 - chevron + 1, r.top(), chevron, r.height());
            const Qt::ArrowType dir = (tb->state & State_Selected) ? Qt::DownArrow
                                      : tb->direction == Qt::RightToLeft ? Qt::LeftArrow : Qt::RightArrow;
            drawChevron(p, visualRect(tb->direction, r, ar), dir, withAlpha(pal.color(QPalette::ButtonText), 0.7), 8);
        }
        return;
    case CE_DockWidgetTitle:
        if (auto dw = qstyleoption_cast<const QStyleOptionDockWidget *>(opt)) {
            if (dw->title.isEmpty())
                return;
            QRect r = proxy()->subElementRect(SE_DockWidgetTitleBarText, dw, w);
            p->save();
            if (dw->verticalTitleBar) {
                r = r.transposed();
                p->translate(r.left(), r.top() + r.width());
                p->rotate(-90);
                p->translate(-r.left(), -r.top());
            }
            const QRect tr = r.adjusted(6, 0, -4, 0);
            const QString text = dw->fontMetrics.elidedText(dw->title, Qt::ElideRight, tr.width());
            proxy()->drawItemText(p, tr, Qt::AlignLeft | Qt::AlignVCenter | Qt::TextHideMnemonic | Qt::TextSingleLine, pal,
                                  enabled, text, QPalette::WindowText);
            p->restore();
        }
        return;
    case CE_SizeGrip: {
        Qt::Corner corner = Qt::BottomRightCorner;
        if (auto sg = qstyleoption_cast<const QStyleOptionSizeGrip *>(opt))
            corner = sg->corner;
        const bool right = corner == Qt::BottomRightCorner || corner == Qt::TopRightCorner;
        const bool bottom = corner == Qt::BottomRightCorner || corner == Qt::BottomLeftCorner;
        const QRectF r = opt->rect;
        const qreal step = 4.0;
        const qreal x0 = right ? r.right() + 1 - 3 - 2 * step : r.left() + 3;
        const qreal y0 = bottom ? r.bottom() + 1 - 3 - 2 * step : r.top() + 3;
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(Qt::NoPen);
        p->setBrush(withAlpha(pal.color(QPalette::WindowText), 0.4));
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                const int cx = right ? col : 2 - col;
                const int cy = bottom ? row : 2 - row;
                if (cx + cy < 2)
                    continue;
                p->drawEllipse(QPointF(x0 + col * step, y0 + row * step), 1.1, 1.1);
            }
        }
        p->restore();
        return;
    }
    case CE_Splitter:
        if (hover) {
            const QRectF r = opt->rect;
            const QColor c = withAlpha(accentColor(pal), 0.6);
            if (opt->state & State_Horizontal)
                fillRounded(p, QRectF(r.center().x() - 1, r.top(), 2, r.height()), 1, c);
            else
                fillRounded(p, QRectF(r.left(), r.center().y() - 1, r.width(), 2), 1, c);
        }
        return;
    default:
        break;
    }
    QCommonStyle::drawControl(element, opt, p, w);
}

void SvilaStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *opt, QPainter *p,
                                    const QWidget *w) const
{
    const QPalette &pal = opt->palette;
    const bool enabled = opt->state & State_Enabled;
    const bool hover = enabled && (opt->state & State_MouseOver);

    switch (control) {
    case CC_ScrollBar:
        if (auto sb = qstyleoption_cast<const QStyleOptionSlider *>(opt)) {
            const bool horizontal = sb->orientation == Qt::Horizontal;
            const QAbstractScrollArea *area = scrollAreaOf(w);
            p->fillRect(sb->rect, pal.brush(area && hasBaseViewport(area) ? QPalette::Base : QPalette::Window));
            const QColor fg = pal.color(area && hasBaseViewport(area) ? QPalette::Text : QPalette::WindowText);
            const bool pressed = (sb->state & State_Sunken) && (sb->activeSubControls & SC_ScrollBarSlider);
            const bool overSlider = hover && (sb->activeSubControls & SC_ScrollBarSlider);
            const qreal wide = animate(w, animationKey(ScrollKey), hover || pressed, 200);
            const qreal over = animate(w, animationKey(ScrollSliderKey), overSlider || pressed);
            const qreal thick = 4.0 + 4.0 * wide;
            const QRectF groove = proxy()->subControlRect(CC_ScrollBar, sb, SC_ScrollBarGroove, w);
            auto strip = [&](const QRectF &r) {
                return horizontal ? QRectF(r.left() + 2, r.center().y() - thick / 2.0, r.width() - 4, thick)
                                  : QRectF(r.center().x() - thick / 2.0, r.top() + 2, thick, r.height() - 4);
            };
            if (wide > 0.0)
                fillRounded(p, strip(groove), thick / 2.0, withAlpha(fg, 0.06 * wide));
            if (sb->maximum > sb->minimum) {
                const QRectF slider = proxy()->subControlRect(CC_ScrollBar, sb, SC_ScrollBarSlider, w);
                const qreal a = !enabled ? 0.15 : pressed ? 0.6 : 0.32 + 0.16 * over;
                fillRounded(p, strip(slider), thick / 2.0, withAlpha(fg, a));
            }
        }
        return;
    case CC_Slider:
        if (auto s = qstyleoption_cast<const QStyleOptionSlider *>(opt)) {
            const bool horizontal = s->orientation == Qt::Horizontal;
            const QRectF groove = proxy()->subControlRect(CC_Slider, s, SC_SliderGroove, w);
            const QRectF handle = proxy()->subControlRect(CC_Slider, s, SC_SliderHandle, w);
            const QColor acc = accentColor(pal);
            const QColor fg = pal.color(QPalette::WindowText);
            if (s->subControls & SC_SliderGroove) {
                const qreal t = 4.0;
                const qreal inset = SliderHandle / 2.0;
                const QRectF track = horizontal
                    ? QRectF(groove.left() + inset - t / 2, handle.center().y() - t / 2, groove.width() - 2 * inset + t, t)
                    : QRectF(handle.center().x() - t / 2, groove.top() + inset - t / 2, t, groove.height() - 2 * inset + t);
                fillRounded(p, track, t / 2, withAlpha(fg, 0.15));
                QRectF filled;
                if (horizontal)
                    filled = s->upsideDown ? QRectF(handle.center().x(), track.top(), track.right() - handle.center().x(), t)
                                           : QRectF(track.left(), track.top(), handle.center().x() - track.left(), t);
                else
                    filled = s->upsideDown ? QRectF(track.left(), handle.center().y(), t, track.bottom() - handle.center().y())
                                           : QRectF(track.left(), track.top(), t, handle.center().y() - track.top());
                fillRounded(p, filled, t / 2, enabled ? acc : withAlpha(fg, 0.3));
            }
            if ((s->subControls & SC_SliderTickmarks) && s->tickPosition != QSlider::NoTicks) {
                int interval = s->tickInterval > 0 ? s->tickInterval : s->pageStep;
                if (interval <= 0)
                    interval = 1;
                const int span = (horizontal ? s->rect.width() : s->rect.height()) - SliderHandle;
                const QColor tc = withAlpha(fg, 0.35);
                for (qint64 v = s->minimum; v <= s->maximum + qint64(interval) - 1; v += interval) {
                    const qreal pos = sliderPositionFromValue(s->minimum, s->maximum, int(qMin<qint64>(v, s->maximum)), span, s->upsideDown) + SliderHandle / 2.0;
                    if (horizontal) {
                        const qreal x = s->rect.left() + pos;
                        if (s->tickPosition & QSlider::TicksAbove)
                            drawLine(p, QPointF(x + 0.5, s->rect.top()), QPointF(x + 0.5, s->rect.top() + 4), tc);
                        if (s->tickPosition & QSlider::TicksBelow)
                            drawLine(p, QPointF(x + 0.5, s->rect.bottom() - 3), QPointF(x + 0.5, s->rect.bottom() + 1), tc);
                    } else {
                        const qreal y = s->rect.top() + pos;
                        if (s->tickPosition & QSlider::TicksLeft)
                            drawLine(p, QPointF(s->rect.left(), y + 0.5), QPointF(s->rect.left() + 4, y + 0.5), tc);
                        if (s->tickPosition & QSlider::TicksRight)
                            drawLine(p, QPointF(s->rect.right() - 3, y + 0.5), QPointF(s->rect.right() + 1, y + 0.5), tc);
                    }
                }
            }
            if (s->subControls & SC_SliderHandle) {
                const bool pressed = (s->state & State_Sunken) && (s->activeSubControls & SC_SliderHandle);
                const bool overHandle = hover && (s->activeSubControls & SC_SliderHandle);
                drawKnob(p, centeredSquare(handle, SliderHandle - 2), pal, enabled, animate(w, animationKey(HoverKey), overHandle || pressed),
                         pressed, keyboardFocus(s));
            }
        }
        return;
    case CC_Dial:
        if (auto d = qstyleoption_cast<const QStyleOptionSlider *>(opt)) {
            const QRectF rect = d->rect;
            const qreal side = qMin(rect.width(), rect.height());
            const bool notches = d->subControls & SC_DialTickmarks;
            const qreal knob = qBound<qreal>(10.0, side / 4.0, SliderHandle - 2);
            const qreal radius = side / 2.0 - knob / 2.0 - (notches ? 6.0 : 1.0);
            if (radius < 4.0)
                return;
            const QPointF c = rect.center();
            const qint64 range = qint64(d->maximum) - d->minimum;
            auto angleOf = [&](qint64 value) {
                if (range <= 0)
                    return 90.0;
                qreal f = qreal(value - d->minimum) / range;
                if (!d->upsideDown)
                    f = 1.0 - f;
                return d->dialWrapping ? 270.0 - f * 360.0 : 240.0 - f * 300.0;
            };
            const qreal a = angleOf(d->sliderPosition);
            const qreal a0 = angleOf(d->minimum);
            const QColor fg = pal.color(QPalette::WindowText);
            const QRectF arc(c.x() - radius, c.y() - radius, 2 * radius, 2 * radius);
            p->save();
            p->setRenderHint(QPainter::Antialiasing);
            p->setBrush(Qt::NoBrush);
            QPen pen(withAlpha(fg, 0.15), 4.0, Qt::SolidLine, Qt::RoundCap);
            p->setPen(pen);
            if (d->dialWrapping)
                p->drawEllipse(arc);
            else
                p->drawArc(arc, 240 * 16, -300 * 16);
            if (qAbs(a - a0) > 0.01) {
                pen.setColor(enabled ? accentColor(pal) : withAlpha(fg, 0.3));
                p->setPen(pen);
                p->drawArc(arc, qRound(a0 * 16), qRound((a - a0) * 16));
            }
            if (notches) {
                const int interval = qMax(1, d->tickInterval);
                const qreal inner = radius + knob / 2.0 + 1.0;
                p->setPen(QPen(withAlpha(fg, 0.35), 1.0, Qt::SolidLine, Qt::RoundCap));
                for (qint64 v = d->minimum; v <= d->maximum; v += interval) {
                    if (d->dialWrapping && v > d->minimum && v == d->maximum)
                        break;
                    const qreal rad = qDegreesToRadians(angleOf(v));
                    const QPointF dir(qCos(rad), -qSin(rad));
                    p->drawLine(c + dir * inner, c + dir * (inner + 3.0));
                }
            }
            p->restore();
            const qreal rad = qDegreesToRadians(a);
            const QPointF kc = c + QPointF(qCos(rad), -qSin(rad)) * radius;
            const bool pressed = d->state & State_Sunken;
            drawKnob(p, centeredSquare(QRectF(kc, QSizeF(0, 0)), knob), pal, enabled, animate(w, animationKey(HoverKey), hover || pressed),
                     pressed, keyboardFocus(d));
        }
        return;
    case CC_ToolButton:
        if (auto tb = qstyleoption_cast<const QStyleOptionToolButton *>(opt)) {
            const bool onAccent = calendarNavigation(w);
            const bool flat = (tb->state & State_AutoRaise) || (w && qobject_cast<const QTabBar *>(w->parentWidget()));
            QStyleOptionToolButton label = *tb;
            if (onAccent)
                label.palette.setColor(QPalette::ButtonText, pal.color(QPalette::HighlightedText));
            const QRect button = proxy()->subControlRect(CC_ToolButton, tb, SC_ToolButton, w);
            const QRect menu = proxy()->subControlRect(CC_ToolButton, tb, SC_ToolButtonMenu, w);
            const bool split = tb->subControls & SC_ToolButtonMenu;
            const bool sunken = tb->state & State_Sunken;
            const bool down = split ? sunken && (tb->activeSubControls & (SC_ToolButton | SC_ToolButtonMenu)) : sunken;
            const bool on = tb->state & State_On;
            const QRect panel = split ? button.united(menu) : button;
            if (tb->subControls & SC_ToolButton) {
                const qreal h = animate(w, animationKey(HoverKey), hover);
                if (onAccent) {
                    const qreal a = !enabled ? 0.0 : down ? 0.3 : on ? 0.24 : 0.16 * h;
                    if (a > 0.0)
                        fillRounded(p, panel, Radius, withAlpha(pal.color(QPalette::HighlightedText), a));
                } else {
                    drawButtonPanel(p, panel, pal, enabled, flat, false, h, down, on, animate(w, animationKey(FocusKey), keyboardFocus(tb)));
                }
                if (split && (!flat || hover || down || on)) {
                    const int x = tb->direction == Qt::RightToLeft ? menu.right() + 1 : menu.left();
                    drawLine(p, QPointF(x + 0.5, panel.top() + 6), QPointF(x + 0.5, panel.bottom() - 5),
                             withAlpha(label.palette.color(QPalette::ButtonText), 0.18));
                }
            }
            const bool hasMenu = tb->features & QStyleOptionToolButton::HasMenu;
            const bool indicator = !split && hasMenu && !(tb->features & QStyleOptionToolButton::PopupDelay);
            QRect content = button;
            if (indicator)
                content = visualRect(tb->direction, button, button.adjusted(0, 0, -(MenuIndicatorWidth - 4), 0));
            label.rect = content;
            proxy()->drawControl(CE_ToolButtonLabel, &label, p, w);
            const QColor fg = label.palette.color(QPalette::ButtonText);
            if (split) {
                drawChevron(p, menu, Qt::DownArrow, fg, 7);
            } else if (indicator) {
                const QRect ar(button.right() - MenuIndicatorWidth, button.top(), MenuIndicatorWidth, button.height());
                drawChevron(p, visualRect(tb->direction, button, ar), Qt::DownArrow, fg, 7);
            } else if (hasMenu) {
                const QRect ar(button.right() - 9, button.bottom() - 9, 6, 6);
                drawChevron(p, visualRect(tb->direction, button, ar), Qt::DownArrow, fg, 5, 1.2);
            }
        }
        return;
    case CC_MdiControls: {
        const QColor window = pal.color(QPalette::Window);
        const QColor fg = pal.color(QPalette::WindowText);
        const struct {
            SubControl sc;
            Glyph glyph;
        } buttons[] = {
            {SC_MdiMinButton, Glyph::Minimize},
            {SC_MdiNormalButton, Glyph::Restore},
            {SC_MdiCloseButton, Glyph::Close},
        };
        for (const auto &b : buttons) {
            const QRect br = proxy()->subControlRect(CC_MdiControls, opt, b.sc, w);
            if (!br.isValid())
                continue;
            const bool under = opt->activeSubControls & b.sc;
            const bool down = under && (opt->state & State_Sunken);
            const bool over = under && (opt->state & State_MouseOver);
            fillRounded(p, br, br.width() / 2.0, mix(window, fg, down ? 0.24 : over ? 0.17 : 0.10));
            drawGlyph(p, centeredSquare(br, 10), b.glyph, enabled ? fg : withAlpha(fg, 0.45));
        }
        return;
    }
    case CC_TitleBar:
        if (auto tb = qstyleoption_cast<const QStyleOptionTitleBar *>(opt)) {
            const bool active = tb->state & State_Active;
            const bool minimized = tb->titleBarState & Qt::WindowMinimized;
            const QColor window = pal.color(QPalette::Window);
            const QColor fg = pal.color(QPalette::WindowText);
            const QColor header = active ? mix(window, fg, isDark(pal) ? 0.10 : 0.07) : window;
            const QColor text = active ? fg : withAlpha(fg, 0.6);
            const QRectF r = tb->rect;
            p->save();
            p->setClipRect(tb->rect);
            const QRectF shape = minimized ? r : r.adjusted(0, 0, 0, 2 * Radius);
            fillRounded(p, shape, Radius, header);
            strokeRounded(p, shape, Radius, outlineColor(pal));
            p->restore();
            if (!minimized)
                drawLine(p, QPointF(r.left(), r.bottom() + 0.5), QPointF(r.right() + 1, r.bottom() + 0.5), outlineColor(pal));
            if ((tb->subControls & SC_TitleBarLabel) && !tb->text.isEmpty()) {
                const QRect lr = proxy()->subControlRect(CC_TitleBar, tb, SC_TitleBarLabel, w);
                QFont f = p->font();
                f.setBold(true);
                p->save();
                p->setFont(f);
                p->setPen(text);
                p->drawText(lr, Qt::AlignCenter | Qt::TextSingleLine, QFontMetrics(f).elidedText(tb->text, Qt::ElideRight, lr.width()));
                p->restore();
            }
            if ((tb->subControls & SC_TitleBarSysMenu) && !tb->icon.isNull()) {
                const QRect ir = proxy()->subControlRect(CC_TitleBar, tb, SC_TitleBarSysMenu, w);
                if (ir.isValid())
                    tb->icon.paint(p, centeredSquare(ir, 16).toRect(), Qt::AlignCenter, enabled ? QIcon::Normal : QIcon::Disabled);
            }
            const struct {
                SubControl sc;
                Glyph glyph;
            } buttons[] = {
                {SC_TitleBarCloseButton, Glyph::Close},
                {SC_TitleBarMaxButton, Glyph::Maximize},
                {SC_TitleBarNormalButton, Glyph::Restore},
                {SC_TitleBarMinButton, Glyph::Minimize},
                {SC_TitleBarShadeButton, Glyph::Shade},
                {SC_TitleBarUnshadeButton, Glyph::Unshade},
                {SC_TitleBarContextHelpButton, Glyph::Help},
            };
            for (const auto &b : buttons) {
                if (!(tb->subControls & b.sc))
                    continue;
                const QRect br = proxy()->subControlRect(CC_TitleBar, tb, b.sc, w);
                if (!br.isValid())
                    continue;
                const bool under = tb->activeSubControls & b.sc;
                const bool down = under && (tb->state & State_Sunken);
                const bool over = under && (tb->state & State_MouseOver);
                fillRounded(p, br, br.width() / 2.0, mix(header, fg, down ? 0.24 : over ? 0.17 : 0.10));
                drawGlyph(p, centeredSquare(br, 10), b.glyph, text);
            }
        }
        return;
    case CC_ComboBox:
        if (auto cb = qstyleoption_cast<const QStyleOptionComboBox *>(opt)) {
            const bool open = cb->state & State_On;
            if (cb->subControls & SC_ComboBoxFrame) {
                if (cb->editable)
                    drawField(p, cb->rect, pal, enabled, animate(w, animationKey(HoverKey), hover),
                              animate(w, animationKey(FocusKey), cb->state & State_HasFocus));
                else
                    drawButtonPanel(p, cb->rect, pal, enabled, !cb->frame, false, animate(w, animationKey(HoverKey), hover), open, false,
                                    animate(w, animationKey(FocusKey), keyboardFocus(cb)));
            }
            if (cb->subControls & SC_ComboBoxArrow) {
                const QRect ar = proxy()->subControlRect(CC_ComboBox, cb, SC_ComboBoxArrow, w);
                drawChevron(p, ar, Qt::DownArrow, pal.color(cb->editable ? QPalette::Text : QPalette::ButtonText), 8);
            }
        }
        return;
    case CC_SpinBox:
        if (auto sb = qstyleoption_cast<const QStyleOptionSpinBox *>(opt)) {
            if (sb->frame && (sb->subControls & SC_SpinBoxFrame))
                drawField(p, sb->rect, pal, enabled, animate(w, animationKey(HoverKey), hover),
                          animate(w, animationKey(FocusKey), sb->state & State_HasFocus));
            else
                p->fillRect(sb->rect, pal.brush(QPalette::Base));
            if (sb->buttonSymbols == QAbstractSpinBox::NoButtons)
                return;
            const QColor fg = pal.color(QPalette::Text);
            for (const SubControl sc : {SC_SpinBoxUp, SC_SpinBoxDown}) {
                if (!(sb->subControls & sc))
                    continue;
                const QRectF br = proxy()->subControlRect(CC_SpinBox, sb, sc, w);
                const bool stepOk = enabled && (sb->stepEnabled & (sc == SC_SpinBoxUp ? QAbstractSpinBox::StepUpEnabled : QAbstractSpinBox::StepDownEnabled));
                const bool active = stepOk && (sb->activeSubControls & sc);
                const qreal hb = animate(w, animationKey(sc == SC_SpinBoxUp ? SpinUpKey : SpinDownKey), active && (sb->state & State_MouseOver));
                const qreal fill = active && (sb->state & State_Sunken) ? 0.16 : 0.08 * hb;
                if (fill > 0.0)
                    fillRounded(p, br.adjusted(1, 1, -1, -1), Radius - 2, withAlpha(fg, fill));
                const QColor c = stepOk ? fg : withAlpha(fg, 0.35);
                if (sb->buttonSymbols == QAbstractSpinBox::PlusMinus) {
                    p->save();
                    p->setRenderHint(QPainter::Antialiasing);
                    p->setPen(QPen(c, 1.5, Qt::SolidLine, Qt::RoundCap));
                    const QPointF m = br.center();
                    p->drawLine(m + QPointF(-3.5, 0), m + QPointF(3.5, 0));
                    if (sc == SC_SpinBoxUp)
                        p->drawLine(m + QPointF(0, -3.5), m + QPointF(0, 3.5));
                    p->restore();
                } else {
                    drawChevron(p, br.translated(0, sc == SC_SpinBoxUp ? 1 : -1), sc == SC_SpinBoxUp ? Qt::UpArrow : Qt::DownArrow, c, 7);
                }
            }
        }
        return;
    case CC_GroupBox:
        if (auto gb = qstyleoption_cast<const QStyleOptionGroupBox *>(opt)) {
            if ((gb->subControls & SC_GroupBoxFrame) && !(gb->features & QStyleOptionFrame::Flat)) {
                QStyleOptionFrame frame;
                frame.QStyleOption::operator=(*gb);
                frame.features = gb->features;
                frame.lineWidth = gb->lineWidth;
                frame.midLineWidth = gb->midLineWidth;
                frame.rect = proxy()->subControlRect(CC_GroupBox, gb, SC_GroupBoxFrame, w);
                proxy()->drawPrimitive(PE_FrameGroupBox, &frame, p, w);
            }
            if ((gb->subControls & SC_GroupBoxLabel) && !gb->text.isEmpty()) {
                const QRect lr = proxy()->subControlRect(CC_GroupBox, gb, SC_GroupBoxLabel, w);
                int flags = Qt::AlignLeft | Qt::AlignVCenter | Qt::TextShowMnemonic | Qt::TextSingleLine;
                if (!proxy()->styleHint(SH_UnderlineShortcut, gb, w))
                    flags |= Qt::TextHideMnemonic;
                p->save();
                p->setFont(titleFont(w));
                proxy()->drawItemText(p, lr, flags, pal, enabled, gb->text, QPalette::WindowText);
                p->restore();
            }
            if (gb->subControls & SC_GroupBoxCheckBox) {
                QStyleOptionButton box;
                box.QStyleOption::operator=(*gb);
                box.rect = proxy()->subControlRect(CC_GroupBox, gb, SC_GroupBoxCheckBox, w);
                if (!(gb->activeSubControls & SC_GroupBoxCheckBox))
                    box.state &= ~(State_MouseOver | State_Sunken);
                proxy()->drawPrimitive(PE_IndicatorCheckBox, &box, p, w);
            }
        }
        return;
    default:
        break;
    }
    QCommonStyle::drawComplexControl(control, opt, p, w);
}

QRect SvilaStyle::subElementRect(SubElement element, const QStyleOption *opt, const QWidget *w) const
{
    switch (element) {
    case SE_LineEditContents:
        if (auto f = qstyleoption_cast<const QStyleOptionFrame *>(opt)) {
            if (f->lineWidth > 0)
                return visualRect(opt->direction, opt->rect, opt->rect.adjusted(6, FrameWidth, -6, -FrameWidth));
            return opt->rect;
        }
        break;
    case SE_PushButtonFocusRect:
        return opt->rect;
    case SE_TabWidgetTabBar:
    case SE_TabWidgetTabPane:
    case SE_TabWidgetTabContents:
    case SE_TabWidgetLeftCorner:
    case SE_TabWidgetRightCorner:
        if (auto twf = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(opt); twf && twf->lineWidth > 0) {
            const QRect r = twf->rect;
            const QRect band = tabBand(twf);
            const bool vertical = verticalTabs(twf->shape);
            switch (element) {
            case SE_TabWidgetTabPane:
                return r;
            case SE_TabWidgetTabContents: {
                QRect c = r.adjusted(1, 1, -1, -1);
                if (band.isValid()) {
                    switch (twf->shape) {
                    case QTabBar::RoundedSouth:
                    case QTabBar::TriangularSouth:
                        c.setBottom(band.top() - 2);
                        break;
                    case QTabBar::RoundedWest:
                    case QTabBar::TriangularWest:
                        c.setLeft(band.right() + 2);
                        break;
                    case QTabBar::RoundedEast:
                    case QTabBar::TriangularEast:
                        c.setRight(band.left() - 2);
                        break;
                    default:
                        c.setTop(band.bottom() + 2);
                        break;
                    }
                }
                return c;
            }
            case SE_TabWidgetTabBar: {
                QStyleOptionTabWidgetFrame inner(*twf);
                inner.rect = QRect(0, 0, r.width() - 2 * TabInset, r.height() - 2 * TabInset);
                QRect bar = QCommonStyle::subElementRect(element, &inner, w).translated(r.topLeft() + QPoint(TabInset, TabInset));
                if (band.isValid()) {
                    if (vertical)
                        bar.moveLeft(band.left() + (band.width() - bar.width()) / 2);
                    else
                        bar.moveTop(band.top() + (band.height() - bar.height()) / 2);
                }
                return bar;
            }
            default: {
                if (vertical || !band.isValid())
                    return QRect();
                const bool left = element == SE_TabWidgetLeftCorner;
                const QSize s = left ? twf->leftCornerWidgetSize : twf->rightCornerWidgetSize;
                const int y = band.top() + (band.height() - s.height()) / 2;
                const QRect c = left ? QRect(QPoint(r.left() + TabInset, y), s) : QRect(QPoint(r.right() - TabInset - s.width() + 1, y), s);
                return visualRect(twf->direction, r, c);
            }
            }
        }
        break;
    case SE_ProgressBarGroove:
    case SE_ProgressBarContents:
    case SE_ProgressBarLabel:
        if (auto pb = qstyleoption_cast<const QStyleOptionProgressBar *>(opt)) {
            const QRect r = pb->rect;
            const bool horizontal = pb->state & State_Horizontal;
            const bool label = pb->textVisible && horizontal && !pb->text.isEmpty();
            const int lw = label ? qMax(pb->fontMetrics.horizontalAdvance(QStringLiteral("100%")), pb->fontMetrics.horizontalAdvance(pb->text)) + 10 : 0;
            if (element == SE_ProgressBarLabel)
                return label ? visualRect(pb->direction, r, QRect(r.right() - lw + 1, r.top(), lw, r.height())) : QRect();
            if (horizontal) {
                const QRect area(r.left(), r.top() + (r.height() - ProgressThickness) / 2, r.width() - lw, ProgressThickness);
                return visualRect(pb->direction, r, area);
            }
            return QRect(r.left() + (r.width() - ProgressThickness) / 2, r.top(), ProgressThickness, r.height());
        }
        break;
    default:
        break;
    }
    return QCommonStyle::subElementRect(element, opt, w);
}

QRect SvilaStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *opt, SubControl sc,
                                 const QWidget *w) const
{
    switch (control) {
    case CC_ScrollBar:
        if (auto sb = qstyleoption_cast<const QStyleOptionSlider *>(opt)) {
            const QRect r = sb->rect;
            const bool horizontal = sb->orientation == Qt::Horizontal;
            const int len = horizontal ? r.width() : r.height();
            const qint64 range = qint64(sb->maximum) - sb->minimum;
            int sliderLen = len;
            if (range > 0) {
                sliderLen = int(qint64(len) * sb->pageStep / (range + sb->pageStep));
                sliderLen = qBound(qMin(len, proxy()->pixelMetric(PM_ScrollBarSliderMin, sb, w)), sliderLen, len);
            }
            const int pos = sliderPositionFromValue(sb->minimum, sb->maximum, sb->sliderPosition, len - sliderLen, sb->upsideDown);
            QRect ret;
            switch (sc) {
            case SC_ScrollBarGroove:
                ret = r;
                break;
            case SC_ScrollBarSlider:
                ret = horizontal ? QRect(r.left() + pos, r.top(), sliderLen, r.height())
                                 : QRect(r.left(), r.top() + pos, r.width(), sliderLen);
                break;
            case SC_ScrollBarSubPage:
                ret = horizontal ? QRect(r.left(), r.top(), pos, r.height()) : QRect(r.left(), r.top(), r.width(), pos);
                break;
            case SC_ScrollBarAddPage:
                ret = horizontal ? QRect(r.left() + pos + sliderLen, r.top(), len - pos - sliderLen, r.height())
                                 : QRect(r.left(), r.top() + pos + sliderLen, r.width(), len - pos - sliderLen);
                break;
            default:
                return QRect();
            }
            return horizontal ? visualRect(sb->direction, r, ret) : ret;
        }
        break;
    case CC_Slider:
        if (auto s = qstyleoption_cast<const QStyleOptionSlider *>(opt)) {
            const QRect r = s->rect;
            const bool horizontal = s->orientation == Qt::Horizontal;
            switch (sc) {
            case SC_SliderHandle: {
                const int span = (horizontal ? r.width() : r.height()) - SliderHandle;
                const int pos = sliderPositionFromValue(s->minimum, s->maximum, s->sliderPosition, span, s->upsideDown);
                return horizontal ? QRect(r.left() + pos, r.top() + (r.height() - SliderHandle) / 2, SliderHandle, SliderHandle)
                                  : QRect(r.left() + (r.width() - SliderHandle) / 2, r.top() + pos, SliderHandle, SliderHandle);
            }
            case SC_SliderGroove:
                return horizontal ? QRect(r.left(), r.top() + (r.height() - SliderHandle) / 2, r.width(), SliderHandle)
                                  : QRect(r.left() + (r.width() - SliderHandle) / 2, r.top(), SliderHandle, r.height());
            case SC_SliderTickmarks:
                return r;
            default:
                return QRect();
            }
        }
        break;
    case CC_ComboBox:
        if (auto cb = qstyleoption_cast<const QStyleOptionComboBox *>(opt)) {
            const QRect r = cb->rect;
            QRect ret;
            switch (sc) {
            case SC_ComboBoxFrame:
            case SC_ComboBoxListBoxPopup:
                return r;
            case SC_ComboBoxArrow:
                ret = QRect(r.right() - ComboArrowWidth + 1, r.top(), ComboArrowWidth, r.height());
                break;
            case SC_ComboBoxEditField:
                ret = cb->editable ? QRect(r.left() + 6, r.top() + 3, r.width() - ComboArrowWidth - 6, r.height() - 6)
                                   : QRect(r.left() + 10, r.top() + 2, r.width() - ComboArrowWidth - 10, r.height() - 4);
                break;
            default:
                return QRect();
            }
            return visualRect(cb->direction, r, ret);
        }
        break;
    case CC_SpinBox:
        if (auto sb = qstyleoption_cast<const QStyleOptionSpinBox *>(opt)) {
            const QRect r = sb->rect;
            const int fw = sb->frame ? FrameWidth : 0;
            const int bw = sb->buttonSymbols == QAbstractSpinBox::NoButtons ? 0 : SpinButtonWidth;
            const int inner = r.height() - 2 * fw;
            QRect ret;
            switch (sc) {
            case SC_SpinBoxFrame:
                return r;
            case SC_SpinBoxUp:
                if (!bw)
                    return QRect();
                ret = QRect(r.right() - fw - bw + 1, r.top() + fw, bw, inner / 2);
                break;
            case SC_SpinBoxDown:
                if (!bw)
                    return QRect();
                ret = QRect(r.right() - fw - bw + 1, r.top() + fw + inner / 2, bw, inner - inner / 2);
                break;
            case SC_SpinBoxEditField:
                ret = QRect(r.left() + fw + 4, r.top() + fw, r.width() - bw - 2 * fw - 4, inner);
                break;
            default:
                return QRect();
            }
            return visualRect(sb->direction, r, ret);
        }
        break;
    case CC_TitleBar:
        if (auto tb = qstyleoption_cast<const QStyleOptionTitleBar *>(opt))
            return visualRect(tb->direction, tb->rect, titleBarRect(tb, sc));
        break;
    case CC_MdiControls:
        return mdiControlRect(opt, sc);
    case CC_GroupBox:
        if (auto gb = qstyleoption_cast<const QStyleOptionGroupBox *>(opt)) {
            const QRect r = gb->rect;
            const bool checkable = gb->subControls & SC_GroupBoxCheckBox;
            const bool titled = !gb->text.isEmpty() || checkable;
            const QFontMetrics fm(titleFont(w));
            const int th = titled ? qMax(fm.height(), checkable ? IndicatorSize : 0) : 0;
            const int iw = checkable ? IndicatorSize + 6 : 0;
            const bool flat = gb->features & QStyleOptionFrame::Flat;
            const int indent = flat ? 0 : 4;
            QRect ret;
            switch (sc) {
            case SC_GroupBoxCheckBox:
                if (!checkable)
                    return QRect();
                ret = QRect(r.left() + indent, r.top() + (th - IndicatorSize) / 2, IndicatorSize, IndicatorSize);
                break;
            case SC_GroupBoxLabel:
                if (gb->text.isEmpty())
                    return QRect();
                ret = QRect(r.left() + indent + iw, r.top(), qMin(fm.horizontalAdvance(gb->text) + 2, r.width() - indent - iw), th);
                break;
            case SC_GroupBoxFrame:
                return titled ? r.adjusted(0, th + 6, 0, 0) : r;
            case SC_GroupBoxContents: {
                const QRect frame = titled ? r.adjusted(0, th + 6, 0, 0) : r;
                return flat ? frame : frame.adjusted(1, 1, -1, -1);
            }
            default:
                return QRect();
            }
            return visualRect(gb->direction, r, ret);
        }
        break;
    default:
        break;
    }
    return QCommonStyle::subControlRect(control, opt, sc, w);
}

QSize SvilaStyle::sizeFromContents(ContentsType type, const QStyleOption *opt, const QSize &size, const QWidget *w) const
{
    switch (type) {
    case CT_PushButton:
        if (auto btn = qstyleoption_cast<const QStyleOptionButton *>(opt)) {
            if (btn->features & QStyleOptionButton::CommandLinkButton)
                break;
            int width = size.width() + 28;
            if (!btn->text.isEmpty())
                width = qMax(width, 80);
            return QSize(width, qMax(size.height() + 12, ControlHeight));
        }
        break;
    case CT_LineEdit:
        if (auto f = qstyleoption_cast<const QStyleOptionFrame *>(opt)) {
            if (f->lineWidth > 0)
                return QSize(size.width() + 12, qMax(size.height() + 2 * FrameWidth, ControlHeight));
            return size;
        }
        break;
    case CT_ComboBox:
        if (auto cb = qstyleoption_cast<const QStyleOptionComboBox *>(opt))
            return QSize(size.width() + (cb->editable ? 6 : 10) + ComboArrowWidth + 4, qMax(size.height() + 8, ControlHeight));
        break;
    case CT_SpinBox:
        if (auto sb = qstyleoption_cast<const QStyleOptionSpinBox *>(opt)) {
            const int fw = sb->frame ? FrameWidth : 0;
            const int bw = sb->buttonSymbols == QAbstractSpinBox::NoButtons ? 0 : SpinButtonWidth;
            return QSize(size.width() + bw + 2 * fw + 6, qMax(size.height() + 2 * fw, sb->frame ? ControlHeight : size.height()));
        }
        break;
    case CT_ToolButton:
        if (auto tb = qstyleoption_cast<const QStyleOptionToolButton *>(opt)) {
            int width = size.width() + 12;
            if ((tb->features & QStyleOptionToolButton::HasMenu) && !(tb->features & QStyleOptionToolButton::MenuButtonPopup)
                && !(tb->features & QStyleOptionToolButton::PopupDelay))
                width += MenuIndicatorWidth - 4;
            return QSize(width, size.height() + 10);
        }
        return QSize(size.width() + 12, size.height() + 10);
    case CT_MenuItem:
        if (auto mi = qstyleoption_cast<const QStyleOptionMenuItem *>(opt)) {
            if (mi->menuItemType == QStyleOptionMenuItem::Separator)
                return QSize(size.width(), 9);
            if (qobject_cast<const QComboBox *>(w)) {
                int width = 8 + 8 + 8 + mi->fontMetrics.horizontalAdvance(mi->text) + 8;
                if (!mi->icon.isNull())
                    width += mi->maxIconWidth + 4;
                return QSize(width, qMax(mi->fontMetrics.height() + 10, 28));
            }
            int width = 8 + size.width() + 8;
            if (mi->menuHasCheckableItems)
                width += 16 + 6;
            if (mi->maxIconWidth > 0)
                width += mi->maxIconWidth + 4;
            if (mi->reservedShortcutWidth > 0)
                width += mi->reservedShortcutWidth + 24;
            width += 26;
            return QSize(width, qMax(size.height() + 10, 28));
        }
        break;
    case CT_MenuBarItem:
        return QSize(size.width() + 16, size.height() + 8);
    case CT_TabBarTab:
        if (auto tab = qstyleoption_cast<const QStyleOptionTab *>(opt)) {
            const bool vertical = verticalTabs(tab->shape);
            return vertical ? QSize(qMax(size.width(), 32), size.height()) : QSize(size.width(), qMax(size.height(), 32));
        }
        break;
    case CT_TabWidget:
        if (auto twf = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(opt); twf && twf->lineWidth > 0)
            return size + (verticalTabs(twf->shape) ? QSize(2 * TabInset + 2, 2 * TabInset) : QSize(2 * TabInset, 2 * TabInset + 2));
        break;
    case CT_MdiControls: {
        int n = 0;
        if (auto c = qstyleoption_cast<const QStyleOptionComplex *>(opt)) {
            for (const SubControl sc : {SC_MdiMinButton, SC_MdiNormalButton, SC_MdiCloseButton})
                n += (c->subControls & sc) ? 1 : 0;
        } else {
            n = 3;
        }
        return QSize(n > 0 ? n * TitleButtonSize + (n - 1) * 4 + 4 : 0, TitleButtonSize);
    }
    case CT_HeaderSection: {
        const QSize s = QCommonStyle::sizeFromContents(type, opt, size, w);
        return QSize(s.width(), qMax(s.height(), 28));
    }
    case CT_ItemViewItem: {
        const QSize s = QCommonStyle::sizeFromContents(type, opt, size, w);
        if (comboPopupView(w))
            return QSize(s.width() + 8, qMax(s.height() + 4, 28));
        return QSize(s.width(), s.height() + 4);
    }
    case CT_GroupBox:
        if (auto gb = qstyleoption_cast<const QStyleOptionGroupBox *>(opt)) {
            const QFontMetrics bold(titleFont(w));
            const int extra = qMax(0, bold.horizontalAdvance(gb->text) - gb->fontMetrics.horizontalAdvance(gb->text));
            return QSize(size.width() + extra + 8, size.height());
        }
        break;
    default:
        break;
    }
    return QCommonStyle::sizeFromContents(type, opt, size, w);
}

int SvilaStyle::pixelMetric(PixelMetric metric, const QStyleOption *opt, const QWidget *w) const
{
    switch (metric) {
    case PM_DefaultFrameWidth:
        if (w && w->inherits("QComboBoxPrivateContainer") && shadowMargin(w))
            return shadowMargin(w) + 3;
        return FrameWidth;
    case PM_SpinBoxFrameWidth:
    case PM_ComboBoxFrameWidth:
        return FrameWidth;
    case PM_ButtonMargin:
        return 10;
    case PM_ButtonDefaultIndicator:
    case PM_ButtonShiftHorizontal:
    case PM_ButtonShiftVertical:
        return 0;
    case PM_MenuButtonIndicator:
        return 20;
    case PM_IndicatorWidth:
    case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth:
    case PM_ExclusiveIndicatorHeight:
        return IndicatorSize;
    case PM_CheckBoxLabelSpacing:
    case PM_RadioButtonLabelSpacing:
        return 8;
    case PM_ScrollBarExtent:
        return ScrollBarExtent;
    case PM_ScrollBarSliderMin:
        return 32;
    case PM_ScrollView_ScrollBarSpacing:
    case PM_ScrollView_ScrollBarOverlap:
        return 0;
    case PM_SliderThickness:
        return SliderHandle + 2;
    case PM_SliderLength:
    case PM_SliderControlThickness:
        return SliderHandle;
    case PM_SliderTickmarkOffset:
        return 5;
    case PM_ProgressBarChunkWidth:
        return 1;
    case PM_MenuPanelWidth:
        return 1 + shadowMargin(w);
    case PM_SubMenuOverlap:
        if (const int m = shadowMargin(w))
            return proxy()->pixelMetric(PM_MenuHMargin, opt, w) - 1 - m;
        break;
    case PM_MenuHMargin:
    case PM_MenuVMargin:
        return 4;
    case PM_MenuBarPanelWidth:
    case PM_MenuBarItemSpacing:
        return 0;
    case PM_MenuBarHMargin:
        return 4;
    case PM_MenuBarVMargin:
        return 2;
    case PM_TabBarTabHSpace:
        return 24;
    case PM_TabBarTabVSpace:
        return 14;
    case PM_TabBarBaseOverlap:
    case PM_TabBarTabShiftHorizontal:
    case PM_TabBarTabShiftVertical:
    case PM_TabBarBaseHeight:
        return 0;
    case PM_TabCloseIndicatorWidth:
    case PM_TabCloseIndicatorHeight:
        return 16;
    case PM_TabBarScrollButtonWidth:
        return 24;
    case PM_TabBar_ScrollButtonOverlap:
        return 0;
    case PM_DockWidgetTitleMargin:
        return 4;
    case PM_DockWidgetTitleBarButtonMargin:
        return 6;
    case PM_MdiSubWindowFrameWidth:
        return 4;
    case PM_TitleBarButtonSize:
        return TitleButtonSize;
    case PM_TitleBarHeight: {
        const QFontMetrics fm = w ? w->fontMetrics() : QFontMetrics(QApplication::font());
        auto tb = qstyleoption_cast<const QStyleOptionTitleBar *>(opt);
        if (tb && (tb->titleBarFlags & Qt::WindowType_Mask) == Qt::Tool)
            return qMax(fm.height() + 6, 22);
        return qMax(fm.height() + 12, ControlHeight);
    }
    case PM_ToolBarFrameWidth:
        return 0;
    case PM_ToolBarItemMargin:
        return 2;
    case PM_ToolBarItemSpacing:
        return 2;
    case PM_ToolBarHandleExtent:
        return 10;
    case PM_ToolBarSeparatorExtent:
        return 9;
    case PM_HeaderMargin:
        return 6;
    case PM_SplitterWidth:
    case PM_DockWidgetSeparatorExtent:
        return 6;
    case PM_LayoutLeftMargin:
    case PM_LayoutTopMargin:
    case PM_LayoutRightMargin:
    case PM_LayoutBottomMargin:
        return 10;
    case PM_LayoutHorizontalSpacing:
    case PM_LayoutVerticalSpacing:
        return 8;
    case PM_ToolTipLabelFrameWidth:
        return 6;
    case PM_FocusFrameHMargin:
    case PM_FocusFrameVMargin:
        return 2;
    default:
        break;
    }
    return QCommonStyle::pixelMetric(metric, opt, w);
}

int SvilaStyle::styleHint(StyleHint hint, const QStyleOption *opt, const QWidget *w, QStyleHintReturn *ret) const
{
    switch (hint) {
    case SH_UnderlineShortcut:
        return QCommonStyle::styleHint(hint, opt, w, ret) && m_mnemonics;
    case SH_ComboBox_Popup:
        if (auto cb = qstyleoption_cast<const QStyleOptionComboBox *>(opt))
            return !cb->editable;
        return 0;
    case SH_DialogButtonBox_ButtonsHaveIcons:
    case SH_EtchDisabledText:
    case SH_DitherDisabledText:
    case SH_Menu_FlashTriggeredItem:
    case SH_ComboBox_UseNativePopup:
    case SH_ToolBox_SelectedPageTitleBold:
        return 0;
    case SH_ItemView_ShowDecorationSelected:
    case SH_ItemView_PaintAlternatingRowColorsForEmptyArea:
    case SH_ScrollBar_MiddleClickAbsolutePosition:
    case SH_MenuBar_MouseTracking:
    case SH_Menu_MouseTracking:
    case SH_MenuBar_AltKeyNavigation:
    case SH_SpinBox_ButtonsInsideFrame:
    case SH_DockWidget_ButtonsHaveFrame:
    case SH_TitleBar_NoBorder:
    case SH_TitleBar_AutoRaise:
        return 1;
    case SH_Slider_AbsoluteSetButtons:
        return Qt::LeftButton;
    case SH_Slider_PageSetButtons:
        return Qt::MiddleButton;
    case SH_Widget_Animation_Duration:
        return m_animationsEnabled ? 150 : 0;
    case SH_LineEdit_PasswordCharacter:
        return 0x25CF;
    case SH_Table_GridLineColor:
        if (opt)
            return int(mix(opt->palette.color(QPalette::Base), opt->palette.color(QPalette::Text), 0.12).rgba());
        break;
    case SH_GroupBox_TextLabelColor:
        if (opt)
            return int(opt->palette.color(QPalette::WindowText).rgba());
        break;
    case SH_ComboBox_PopupFrameStyle:
        return QFrame::StyledPanel | QFrame::Plain;
    case SH_ToolTip_Mask:
    case SH_Menu_Mask:
    case SH_RubberBand_Mask:
        return 0;
    default:
        break;
    }
    return QCommonStyle::styleHint(hint, opt, w, ret);
}

QIcon SvilaStyle::standardIcon(StandardPixmap sp, const QStyleOption *opt, const QWidget *w) const
{
    Glyph glyph;
    bool accent = false;
    bool arrow = false;
    switch (sp) {
    case SP_TitleBarCloseButton:
    case SP_DockWidgetCloseButton:
        glyph = Glyph::Close;
        break;
    case SP_TitleBarMaxButton:
        glyph = Glyph::Maximize;
        break;
    case SP_TitleBarNormalButton:
        glyph = Glyph::Restore;
        break;
    case SP_TitleBarMinButton:
        glyph = Glyph::Minimize;
        break;
    case SP_TitleBarShadeButton:
        glyph = Glyph::Shade;
        break;
    case SP_TitleBarUnshadeButton:
        glyph = Glyph::Unshade;
        break;
    case SP_TitleBarContextHelpButton:
        glyph = Glyph::Help;
        break;
    case SP_ArrowLeft:
        glyph = Glyph::Left;
        arrow = true;
        break;
    case SP_ArrowRight:
        glyph = Glyph::Right;
        arrow = true;
        break;
    case SP_ArrowUp:
        glyph = Glyph::Up;
        arrow = true;
        break;
    case SP_ArrowDown:
        glyph = Glyph::Down;
        arrow = true;
        break;
    case SP_ToolBarHorizontalExtensionButton:
        glyph = Glyph::ExtendRight;
        break;
    case SP_ToolBarVerticalExtensionButton:
        glyph = Glyph::ExtendDown;
        break;
    case SP_CommandLink:
        glyph = Glyph::Forward;
        accent = true;
        break;
    case SP_LineEditClearButton:
        return QIcon(new GlyphIconEngine(Glyph::Clear, w, QPalette::Text, false));
    default:
        return QCommonStyle::standardIcon(sp, opt, w);
    }
    const bool onAccent = arrow && w && w->inherits("QCalendarWidget");
    return QIcon(new GlyphIconEngine(glyph, w, onAccent ? QPalette::HighlightedText : QPalette::WindowText, accent));
}
