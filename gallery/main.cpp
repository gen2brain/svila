#include <QtWidgets>

namespace {

QIcon themed(const char *name)
{
    return QIcon::fromTheme(QString::fromLatin1(name));
}

QWidget *buttonsPage()
{
    auto page = new QWidget;
    auto grid = new QGridLayout(page);

    auto push = new QGroupBox(QStringLiteral("Push buttons"));
    auto pushLayout = new QGridLayout(push);
    auto normal = new QPushButton(QStringLiteral("Normal"));
    auto def = new QPushButton(QStringLiteral("Default"));
    def->setDefault(true);
    auto flat = new QPushButton(QStringLiteral("Flat"));
    flat->setFlat(true);
    auto toggle = new QPushButton(QStringLiteral("Toggle"));
    toggle->setCheckable(true);
    toggle->setChecked(true);
    auto disabled = new QPushButton(QStringLiteral("Disabled"));
    disabled->setEnabled(false);
    auto withMenu = new QPushButton(QStringLiteral("Menu"));
    auto menu = new QMenu(withMenu);
    menu->addAction(QStringLiteral("First"));
    menu->addAction(QStringLiteral("Second"));
    withMenu->setMenu(menu);
    auto withIcon = new QPushButton(themed("document-save"), QStringLiteral("Save"));
    auto defDisabled = new QPushButton(QStringLiteral("Default off"));
    defDisabled->setDefault(true);
    defDisabled->setEnabled(false);
    pushLayout->addWidget(normal, 0, 0);
    pushLayout->addWidget(def, 0, 1);
    pushLayout->addWidget(flat, 0, 2);
    pushLayout->addWidget(toggle, 0, 3);
    pushLayout->addWidget(disabled, 1, 0);
    pushLayout->addWidget(withMenu, 1, 1);
    pushLayout->addWidget(withIcon, 1, 2);
    pushLayout->addWidget(defDisabled, 1, 3);

    auto tools = new QGroupBox(QStringLiteral("Tool buttons"));
    auto toolLayout = new QHBoxLayout(tools);
    auto t1 = new QToolButton;
    t1->setIcon(themed("edit-copy"));
    t1->setAutoRaise(true);
    auto t2 = new QToolButton;
    t2->setIcon(themed("edit-paste"));
    t2->setText(QStringLiteral("Paste"));
    t2->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    t2->setAutoRaise(true);
    auto t3 = new QToolButton;
    t3->setText(QStringLiteral("Checked"));
    t3->setCheckable(true);
    t3->setChecked(true);
    t3->setAutoRaise(true);
    auto t4 = new QToolButton;
    t4->setText(QStringLiteral("Popup"));
    t4->setMenu(menu);
    t4->setPopupMode(QToolButton::MenuButtonPopup);
    auto t5 = new QToolButton;
    t5->setArrowType(Qt::RightArrow);
    auto t6 = new QToolButton;
    t6->setText(QStringLiteral("..."));
    toolLayout->addWidget(t1);
    toolLayout->addWidget(t2);
    toolLayout->addWidget(t3);
    toolLayout->addWidget(t4);
    toolLayout->addWidget(t5);
    toolLayout->addWidget(t6);
    toolLayout->addStretch();

    auto checks = new QGroupBox(QStringLiteral("Check boxes"));
    auto checkLayout = new QVBoxLayout(checks);
    auto c1 = new QCheckBox(QStringLiteral("Unchecked"));
    auto c2 = new QCheckBox(QStringLiteral("&Checked"));
    c2->setChecked(true);
    auto c3 = new QCheckBox(QStringLiteral("Partially checked"));
    c3->setTristate(true);
    c3->setCheckState(Qt::PartiallyChecked);
    auto c4 = new QCheckBox(QStringLiteral("Disabled checked"));
    c4->setChecked(true);
    c4->setEnabled(false);
    auto c5 = new QCheckBox(QStringLiteral("Disabled"));
    c5->setEnabled(false);
    for (auto c : {c1, c2, c3, c4, c5})
        checkLayout->addWidget(c);

    auto radios = new QGroupBox(QStringLiteral("Radio buttons"));
    auto radioLayout = new QVBoxLayout(radios);
    auto r1 = new QRadioButton(QStringLiteral("First"));
    auto r2 = new QRadioButton(QStringLiteral("Second"));
    r2->setChecked(true);
    auto r3 = new QRadioButton(QStringLiteral("Third"));
    auto r4 = new QRadioButton(QStringLiteral("Disabled"));
    r4->setEnabled(false);
    for (auto r : {r1, r2, r3, r4})
        radioLayout->addWidget(r);
    radioLayout->addStretch();

    auto checkable = new QGroupBox(QStringLiteral("Checkable group"));
    checkable->setCheckable(true);
    auto checkableLayout = new QFormLayout(checkable);
    checkableLayout->addRow(QStringLiteral("Name:"), new QLineEdit(QStringLiteral("Svila")));
    checkableLayout->addRow(QStringLiteral("Mode:"), new QComboBox);

    auto flatGroup = new QGroupBox(QStringLiteral("Flat group"));
    flatGroup->setFlat(true);
    auto flatLayout = new QVBoxLayout(flatGroup);
    flatLayout->addWidget(new QLabel(QStringLiteral("A flat group box has no card.")));
    flatLayout->addWidget(new QCheckBox(QStringLiteral("Option inside")));

    grid->addWidget(push, 0, 0, 1, 2);
    grid->addWidget(tools, 1, 0, 1, 2);
    grid->addWidget(checks, 2, 0);
    grid->addWidget(radios, 2, 1);
    grid->addWidget(checkable, 3, 0);
    grid->addWidget(flatGroup, 3, 1);
    grid->setRowStretch(4, 1);
    return page;
}

QWidget *inputsPage()
{
    auto page = new QWidget;
    auto columns = new QHBoxLayout(page);
    auto form = new QFormLayout;
    columns->addLayout(form, 1);

    form->addRow(QStringLiteral("Line edit:"), new QLineEdit(QStringLiteral("Some text")));
    auto placeholder = new QLineEdit;
    placeholder->setPlaceholderText(QStringLiteral("Placeholder"));
    form->addRow(QStringLiteral("Placeholder:"), placeholder);
    auto password = new QLineEdit(QStringLiteral("secret"));
    password->setEchoMode(QLineEdit::Password);
    form->addRow(QStringLiteral("Password:"), password);
    auto clear = new QLineEdit(QStringLiteral("Clear button"));
    clear->setClearButtonEnabled(true);
    form->addRow(QStringLiteral("Clearable:"), clear);
    auto disabledEdit = new QLineEdit(QStringLiteral("Disabled"));
    disabledEdit->setEnabled(false);
    form->addRow(QStringLiteral("Disabled:"), disabledEdit);

    auto combo = new QComboBox;
    combo->addItems({QStringLiteral("Apple"), QStringLiteral("Banana"), QStringLiteral("Cherry")});
    form->addRow(QStringLiteral("Combo box:"), combo);
    auto editable = new QComboBox;
    editable->setEditable(true);
    editable->addItems({QStringLiteral("Editable"), QStringLiteral("Other")});
    form->addRow(QStringLiteral("Editable:"), editable);
    auto disabledCombo = new QComboBox;
    disabledCombo->addItem(QStringLiteral("Disabled"));
    disabledCombo->setEnabled(false);
    form->addRow(QStringLiteral("Disabled:"), disabledCombo);

    auto spin = new QSpinBox;
    spin->setRange(0, 100);
    spin->setValue(42);
    form->addRow(QStringLiteral("Spin box:"), spin);
    auto dspin = new QDoubleSpinBox;
    dspin->setSuffix(QStringLiteral(" mm"));
    dspin->setValue(3.5);
    form->addRow(QStringLiteral("Double:"), dspin);
    auto plus = new QSpinBox;
    plus->setButtonSymbols(QAbstractSpinBox::PlusMinus);
    form->addRow(QStringLiteral("Plus/minus:"), plus);
    auto date = new QDateTimeEdit(QDateTime(QDate(2026, 12, 18), QTime(17, 0)));
    date->setCalendarPopup(true);
    form->addRow(QStringLiteral("Date:"), date);

    auto right = new QVBoxLayout;
    columns->addLayout(right, 1);
    auto sliders = new QGroupBox(QStringLiteral("Sliders"));
    auto sliderLayout = new QVBoxLayout(sliders);
    auto s1 = new QSlider(Qt::Horizontal);
    s1->setValue(35);
    auto s2 = new QSlider(Qt::Horizontal);
    s2->setValue(60);
    s2->setTickPosition(QSlider::TicksBelow);
    s2->setTickInterval(10);
    auto s3 = new QSlider(Qt::Horizontal);
    s3->setValue(50);
    s3->setEnabled(false);
    sliderLayout->addWidget(s1);
    sliderLayout->addWidget(s2);
    sliderLayout->addWidget(s3);
    auto dial = new QDial;
    dial->setValue(30);
    auto vertical = new QHBoxLayout;
    auto vs = new QSlider(Qt::Vertical);
    vs->setValue(70);
    auto vp = new QProgressBar;
    vp->setOrientation(Qt::Vertical);
    vp->setValue(40);
    vertical->addWidget(vs);
    vertical->addWidget(vp);
    vertical->addWidget(dial);
    sliderLayout->addLayout(vertical);
    right->addWidget(sliders);

    auto progress = new QGroupBox(QStringLiteral("Progress"));
    auto progressLayout = new QVBoxLayout(progress);
    auto p0 = new QProgressBar;
    p0->setValue(0);
    auto p1 = new QProgressBar;
    p1->setValue(42);
    auto p2 = new QProgressBar;
    p2->setValue(100);
    auto p3 = new QProgressBar;
    p3->setRange(0, 0);
    auto p4 = new QProgressBar;
    p4->setValue(70);
    p4->setTextVisible(false);
    for (auto pb : {p0, p1, p2, p3, p4})
        progressLayout->addWidget(pb);
    right->addWidget(progress);

    auto hs = new QScrollBar(Qt::Horizontal);
    hs->setRange(0, 100);
    hs->setPageStep(20);
    hs->setValue(30);
    right->addWidget(hs);
    right->addStretch();
    return page;
}

QWidget *viewsPage()
{
    auto split = new QSplitter(Qt::Horizontal);

    auto tree = new QTreeWidget;
    tree->setHeaderLabels({QStringLiteral("Name"), QStringLiteral("Size"), QStringLiteral("Type")});
    tree->setAlternatingRowColors(true);
    tree->setSortingEnabled(true);
    for (int i = 0; i < 6; ++i) {
        auto top = new QTreeWidgetItem(tree, {QStringLiteral("Folder %1").arg(i + 1), QString(), QStringLiteral("Folder")});
        top->setIcon(0, themed("folder"));
        for (int j = 0; j < 4; ++j) {
            auto child = new QTreeWidgetItem(top, {QStringLiteral("File %1.txt").arg(j + 1), QStringLiteral("%1 KiB").arg((j + 1) * 13), QStringLiteral("Text")});
            child->setIcon(0, themed("text-x-generic"));
            child->setCheckState(0, j % 2 ? Qt::Checked : Qt::Unchecked);
        }
    }
    tree->expandItem(tree->topLevelItem(0));
    tree->expandItem(tree->topLevelItem(2));
    tree->setCurrentItem(tree->topLevelItem(0)->child(1));
    tree->resizeColumnToContents(0);

    auto right = new QSplitter(Qt::Vertical);
    auto list = new QListWidget;
    for (const char *name : {"document-new", "document-open", "document-save", "edit-copy", "edit-cut", "edit-paste", "edit-delete"})
        new QListWidgetItem(themed(name), QString::fromLatin1(name), list);
    list->setCurrentRow(2);

    auto table = new QTableWidget(8, 4);
    table->setHorizontalHeaderLabels({QStringLiteral("Alpha"), QStringLiteral("Beta"), QStringLiteral("Gamma"), QStringLiteral("Delta")});
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 4; ++c)
            table->setItem(r, c, new QTableWidgetItem(QString::number((r + 1) * (c + 3))));
    table->setSortingEnabled(true);
    table->setCurrentCell(1, 1);

    auto text = new QTextEdit;
    text->setHtml(QStringLiteral("<h3>Svila</h3><p>A Qt style with no KDE dependencies. <a href=\"#\">A link</a>.</p><ul><li>Light and dark</li><li>Accent color</li></ul>"));

    right->addWidget(list);
    right->addWidget(table);
    right->addWidget(text);
    split->addWidget(tree);
    split->addWidget(right);
    split->setStretchFactor(0, 1);
    split->setStretchFactor(1, 1);
    return split;
}

QWidget *containersPage()
{
    auto page = new QWidget;
    auto grid = new QGridLayout(page);

    auto tabs = new QTabWidget;
    tabs->setTabsClosable(true);
    for (const char *name : {"General", "Appearance", "Advanced"}) {
        auto inner = new QWidget;
        auto l = new QVBoxLayout(inner);
        l->addWidget(new QLabel(QStringLiteral("Page %1").arg(QString::fromLatin1(name))));
        l->addWidget(new QCheckBox(QStringLiteral("An option")));
        l->addStretch();
        tabs->addTab(inner, QString::fromLatin1(name));
    }
    grid->addWidget(tabs, 0, 0);

    auto south = new QTabWidget;
    south->setTabPosition(QTabWidget::South);
    south->addTab(new QLabel(QStringLiteral("South tabs")), QStringLiteral("One"));
    south->addTab(new QLabel(QStringLiteral("Two")), QStringLiteral("Two"));
    grid->addWidget(south, 0, 1);

    auto west = new QTabWidget;
    west->setTabPosition(QTabWidget::West);
    west->addTab(new QLabel(QStringLiteral("West tabs")), QStringLiteral("One"));
    west->addTab(new QLabel(QStringLiteral("Two")), QStringLiteral("Two"));
    grid->addWidget(west, 1, 0);

    auto doc = new QTabBar;
    doc->setDocumentMode(true);
    doc->setTabsClosable(true);
    doc->addTab(QStringLiteral("main.cpp"));
    doc->addTab(QStringLiteral("svilastyle.cpp"));
    doc->addTab(QStringLiteral("CMakeLists.txt"));
    auto docBox = new QVBoxLayout;
    docBox->addWidget(doc);
    auto styled = new QFrame;
    styled->setFrameShape(QFrame::StyledPanel);
    auto styledLayout = new QVBoxLayout(styled);
    styledLayout->addWidget(new QLabel(QStringLiteral("Styled panel")));
    auto line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    styledLayout->addWidget(line);
    styledLayout->addWidget(new QLabel(QStringLiteral("Below a horizontal line")));
    docBox->addWidget(styled);
    grid->addLayout(docBox, 1, 1);

    auto box = new QToolBox;
    box->addItem(new QLabel(QStringLiteral("First page")), QStringLiteral("First"));
    box->addItem(new QLabel(QStringLiteral("Second page")), QStringLiteral("Second"));
    grid->addWidget(box, 2, 0);

    auto calendar = new QCalendarWidget;
    calendar->setSelectedDate(QDate(2026, 12, 18));
    grid->addWidget(calendar, 2, 1);
    return page;
}

QWidget *windowsPage(bool maximized)
{
    auto page = new QWidget;
    auto columns = new QHBoxLayout(page);

    auto inner = new QMainWindow;
    inner->setWindowFlags(Qt::Widget);
    auto mdi = new QMdiArea;
    QMdiSubWindow *last = nullptr;
    for (int i = 0; i < 2; ++i) {
        auto edit = new QTextEdit(QStringLiteral("Document %1").arg(i + 1));
        last = mdi->addSubWindow(edit);
        last->setWindowTitle(QStringLiteral("Document %1").arg(i + 1));
        last->setWindowIcon(themed("text-x-generic"));
        last->setGeometry(12 + i * 60, 12 + i * 110, 240, 180);
    }
    auto tool = mdi->addSubWindow(new QLabel(QStringLiteral("Tool window")), Qt::Tool);
    tool->setWindowTitle(QStringLiteral("Tool"));
    tool->setGeometry(60, 410, 200, 100);
    mdi->setActiveSubWindow(last);
    inner->setCentralWidget(mdi);
    auto windowMenu = inner->menuBar()->addMenu(QStringLiteral("&Window"));
    windowMenu->addAction(QStringLiteral("&Tile"), mdi, &QMdiArea::tileSubWindows);
    windowMenu->addAction(QStringLiteral("&Cascade"), mdi, &QMdiArea::cascadeSubWindows);
    if (maximized)
        last->showMaximized();

    auto dock = new QDockWidget(QStringLiteral("Dock widget"));
    auto dockList = new QListWidget;
    for (const char *name : {"Layers", "Channels", "Paths", "History"})
        dockList->addItem(QString::fromLatin1(name));
    dock->setWidget(dockList);
    inner->addDockWidget(Qt::LeftDockWidgetArea, dock);
    columns->addWidget(inner, 3);

    auto right = new QVBoxLayout;
    auto links = new QGroupBox(QStringLiteral("Command links"));
    auto linkLayout = new QVBoxLayout(links);
    linkLayout->addWidget(new QCommandLinkButton(QStringLiteral("Open a project"), QStringLiteral("Continue where you left off.")));
    auto linkOff = new QCommandLinkButton(QStringLiteral("Disabled link"), QStringLiteral("Not available right now."));
    linkOff->setEnabled(false);
    linkLayout->addWidget(linkOff);
    right->addWidget(links);

    auto many = new QTabWidget;
    many->setUsesScrollButtons(true);
    for (int i = 0; i < 12; ++i)
        many->addTab(new QLabel(QStringLiteral("Tab %1").arg(i + 1)), QStringLiteral("Tab %1").arg(i + 1));
    many->setCurrentIndex(3);
    right->addWidget(many);

    auto dials = new QHBoxLayout;
    auto notched = new QDial;
    notched->setNotchesVisible(true);
    notched->setValue(65);
    auto wrapping = new QDial;
    wrapping->setWrapping(true);
    wrapping->setValue(20);
    auto dialOff = new QDial;
    dialOff->setValue(40);
    dialOff->setEnabled(false);
    dials->addWidget(notched);
    dials->addWidget(wrapping);
    dials->addWidget(dialOff);
    right->addLayout(dials);
    right->addStretch();
    columns->addLayout(right, 2);
    return page;
}

}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("svila-gallery"));

    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption schemeOpt(QStringLiteral("scheme"), QStringLiteral("light or dark"), QStringLiteral("scheme"));
    QCommandLineOption tabOpt(QStringLiteral("tab"), QStringLiteral("Page to show"), QStringLiteral("index"), QStringLiteral("0"));
    QCommandLineOption shotOpt(QStringLiteral("shot"), QStringLiteral("Save a picture of the window and quit"), QStringLiteral("file"));
    QCommandLineOption sizeOpt(QStringLiteral("size"), QStringLiteral("Window size WxH"), QStringLiteral("size"), QStringLiteral("1000x720"));
    QCommandLineOption iconsOpt(QStringLiteral("icons"), QStringLiteral("Icon theme"), QStringLiteral("name"));
    QCommandLineOption maximizedOpt(QStringLiteral("mdi-maximized"), QStringLiteral("Maximize the active MDI window"));
    parser.addOptions({schemeOpt, tabOpt, shotOpt, sizeOpt, iconsOpt, maximizedOpt});
    parser.process(app);

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if (parser.value(schemeOpt) == QLatin1String("dark"))
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
    else if (parser.value(schemeOpt) == QLatin1String("light"))
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);
#else
    const QString scheme = parser.value(schemeOpt);
    if ((scheme == QLatin1String("dark") || scheme == QLatin1String("light")) && app.style()->name().compare(QLatin1String("svila"), Qt::CaseInsensitive) == 0)
        QApplication::setStyle(QStringLiteral("svila-") + scheme);
#endif
    if (parser.isSet(iconsOpt))
        QIcon::setThemeName(parser.value(iconsOpt));
    else if (QIcon::themeName().isEmpty() || QIcon::themeName() == QLatin1String("hicolor"))
        QIcon::setThemeName(QStringLiteral("Adwaita"));

    QMainWindow win;
    win.setWindowTitle(QStringLiteral("Svila Gallery"));

    auto file = win.menuBar()->addMenu(QStringLiteral("&File"));
    file->addAction(themed("document-new"), QStringLiteral("&New"), QKeySequence::New, [] {});
    file->addAction(themed("document-open"), QStringLiteral("&Open..."), QKeySequence::Open, [] {});
    auto recent = file->addMenu(QStringLiteral("Open &Recent"));
    recent->addAction(QStringLiteral("notes.txt"));
    recent->addAction(QStringLiteral("report.odt"));
    file->addSeparator();
    auto toolbarVisible = file->addAction(QStringLiteral("Show &Toolbar"));
    toolbarVisible->setCheckable(true);
    toolbarVisible->setChecked(true);
    auto sizes = new QActionGroup(&win);
    for (const char *name : {"&Small", "&Medium", "&Large"}) {
        auto a = file->addAction(QString::fromLatin1(name));
        a->setCheckable(true);
        sizes->addAction(a);
    }
    sizes->actions().at(1)->setChecked(true);
    auto off = file->addAction(QStringLiteral("Disabled item"));
    off->setEnabled(false);
    file->addSeparator();
    file->addAction(themed("application-exit"), QStringLiteral("&Quit"), QKeySequence::Quit, &app, &QApplication::quit);
    auto editMenu = win.menuBar()->addMenu(QStringLiteral("&Edit"));
    editMenu->addAction(themed("edit-undo"), QStringLiteral("&Undo"), QKeySequence::Undo, [] {});
    editMenu->addAction(themed("edit-redo"), QStringLiteral("&Redo"), QKeySequence::Redo, [] {});
    editMenu->addSeparator();
    editMenu->addAction(themed("edit-cut"), QStringLiteral("Cu&t"), QKeySequence::Cut, [] {});
    editMenu->addAction(themed("edit-copy"), QStringLiteral("&Copy"), QKeySequence::Copy, [] {});
    editMenu->addAction(themed("edit-paste"), QStringLiteral("&Paste"), QKeySequence::Paste, [] {});
    win.menuBar()->addMenu(QStringLiteral("&View"));
    win.menuBar()->addMenu(QStringLiteral("&Help"));

    auto toolbar = win.addToolBar(QStringLiteral("Main"));
    toolbar->addAction(themed("document-new"), QStringLiteral("New"));
    toolbar->addAction(themed("document-open"), QStringLiteral("Open"));
    toolbar->addAction(themed("document-save"), QStringLiteral("Save"));
    toolbar->addSeparator();
    auto bold = toolbar->addAction(themed("format-text-bold"), QStringLiteral("Bold"));
    bold->setCheckable(true);
    bold->setChecked(true);
    toolbar->addAction(themed("format-text-italic"), QStringLiteral("Italic"));
    toolbar->addSeparator();
    auto search = new QLineEdit;
    search->setPlaceholderText(QStringLiteral("Search"));
    search->setMaximumWidth(220);
    toolbar->addWidget(search);
    QObject::connect(toolbarVisible, &QAction::toggled, toolbar, &QToolBar::setVisible);

    auto pages = new QTabWidget;
    pages->setDocumentMode(true);
    pages->addTab(buttonsPage(), QStringLiteral("Buttons"));
    pages->addTab(inputsPage(), QStringLiteral("Inputs"));
    pages->addTab(viewsPage(), QStringLiteral("Views"));
    pages->addTab(containersPage(), QStringLiteral("Containers"));
    pages->addTab(windowsPage(parser.isSet(maximizedOpt)), QStringLiteral("Windows"));
    pages->setCurrentIndex(parser.value(tabOpt).toInt());
    win.setCentralWidget(pages);

    auto status = new QProgressBar;
    status->setRange(0, 0);
    status->setMaximumWidth(160);
    win.statusBar()->addPermanentWidget(status);
    win.statusBar()->showMessage(QStringLiteral("Style: %1").arg(app.style()->name()));

    const QStringList wh = parser.value(sizeOpt).split(QLatin1Char('x'));
    if (wh.size() == 2)
        win.resize(wh.at(0).toInt(), wh.at(1).toInt());
    win.show();

    if (parser.isSet(shotOpt)) {
        const QString path = parser.value(shotOpt);
        QTimer::singleShot(800, &win, [&win, path] {
            if (!win.grab().save(path)) {
                qWarning("svila-gallery: cannot save %s", qPrintable(path));
                QApplication::exit(1);
                return;
            }
            QApplication::quit();
        });
    }
    return app.exec();
}
