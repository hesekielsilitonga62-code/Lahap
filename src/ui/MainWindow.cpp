#include "ui/MainWindow.h"

#include "ds/PriorityQueue.h"
#include "ds/QuickSort.h"
#include "ui/MapWidget.h"
#include "ui/RestaurantDelegate.h"
#include "ui/Theme.h"

#include <QAction>
#include <QButtonGroup>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {

struct PriceRange {
    const char* label;
    int lo;
    int hi;
};

const PriceRange kPriceRanges[] = {
    {"Semua harga", 0, 100000},
    {"Di bawah Rp25rb", 0, 24},
    {"Rp25rb \u2013 Rp50rb", 25, 50},
    {"Rp51rb \u2013 Rp100rb", 51, 100},
    {"Di atas Rp100rb", 101, 100000},
};

QLabel* makeLabel(const QString& text, const char* objectName, QWidget* parent = nullptr)
{
    auto* l = new QLabel(text, parent);
    l->setObjectName(QString::fromLatin1(objectName));
    return l;
}

QPushButton* makeButton(const QString& text, const char* objectName, QWidget* parent = nullptr)
{
    auto* b = new QPushButton(text, parent);
    b->setObjectName(QString::fromLatin1(objectName));
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

QListWidget* makePanelList(QWidget* parent = nullptr)
{
    auto* list = new QListWidget(parent);
    list->setProperty("panel", true);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    return list;
}

// Left column used by every data-structure tab: title, badge and description.
QWidget* makeExplainer(const QString& title, const QString& badge, QLabel* body, QWidget* parent = nullptr)
{
    auto* w = new QWidget(parent);
    w->setFixedWidth(300);
    auto* v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(8);
    v->addWidget(makeLabel(title, "panelTitle"));
    auto* badgeRow = new QHBoxLayout();
    badgeRow->addWidget(makeLabel(badge, "algoBadge"));
    badgeRow->addStretch();
    v->addLayout(badgeRow);
    body->setObjectName(QStringLiteral("panelBody"));
    body->setWordWrap(true);
    body->setTextFormat(Qt::RichText);
    v->addWidget(body);
    v->addStretch();
    return w;
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), m_restaurants(allRestaurants()), m_city(m_restaurants)
{
    setWindowTitle(QStringLiteral("lahap \u2013 Cari Restoran di Sekitar Anda"));
    resize(1400, 900);
    setMinimumSize(1120, 720);

    m_index.build(m_restaurants);
    buildPriceTree();

    auto* central = new QWidget(this);
    auto* root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(buildSidePanel());

    auto* right = new QWidget(central);
    right->setObjectName(QStringLiteral("rightPane"));
    auto* rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    m_map = new MapWidget(m_restaurants, m_city, right);
    rightLayout->addWidget(m_map, 1);

    m_tabs = new QTabWidget(right);
    m_tabs->setObjectName(QStringLiteral("dsTabs"));
    m_tabs->setDocumentMode(true);
    m_tabs->setFixedHeight(290);
    m_tabs->addTab(buildRoutePage(), QStringLiteral("Rute \u00B7 Graph"));
    m_tabs->addTab(buildHistoryPage(), QStringLiteral("Riwayat \u00B7 Stack"));
    m_tabs->addTab(buildQueuePage(), QStringLiteral("Antrian Pesanan \u00B7 Queue"));
    m_tabs->addTab(buildHeapPage(), QStringLiteral("Rekomendasi \u00B7 Heap"));
    m_tabs->addTab(buildTreePage(), QStringLiteral("Pohon Harga \u00B7 BST"));
    rightLayout->addWidget(m_tabs);

    root->addWidget(right, 1);
    setCentralWidget(central);
    statusBar()->showMessage(QStringLiteral("Klik restoran di daftar atau pin di peta untuk melihat rute."));

    connect(m_map, &MapWidget::restaurantClicked, this, [this](int r) { select(r); });
    connect(m_map, &MapWidget::closeRequested, this, [this] { select(-1, false); });
    connect(m_map, &MapWidget::orderRequested, this, &MainWindow::enqueueOrder);
    connect(m_map, &MapWidget::navigateToggled, this, [this](bool on) {
        m_navigating = on;
        m_map->setNavigating(on);
        if (on) m_tabs->setCurrentIndex(0);
        statusBar()->showMessage(on ? QStringLiteral("Navigasi dimulai \u2013 ikuti jalur oranye di peta.")
                                    : QStringLiteral("Navigasi selesai."),
                                 4000);
    });

    refresh();
    updateRoutePage();
    updateHistoryPage();
    updateQueuePage();
}

// ---------------------------------------------------------------- side panel

QWidget* MainWindow::buildSidePanel()
{
    auto* panel = new QFrame(this);
    panel->setObjectName(QStringLiteral("sidePanel"));
    panel->setFixedWidth(490);
    auto* v = new QVBoxLayout(panel);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(0);

    auto* header = new QWidget(panel);
    auto* h = new QVBoxLayout(header);
    h->setContentsMargins(28, 26, 28, 14);
    h->setSpacing(0);

    // Brand row
    auto* brandRow = new QHBoxLayout();
    brandRow->setSpacing(10);
    auto* logo = new QLabel(header);
    logo->setPixmap(theme::logo(40));
    logo->setFixedSize(40, 40);
    brandRow->addWidget(logo);
    auto* brandText = new QVBoxLayout();
    brandText->setSpacing(0);
    brandText->addWidget(makeLabel(QStringLiteral("lahap"), "brand"));
    brandText->addWidget(makeLabel(QStringLiteral("Jl. Senopati No. 21, Jakarta Selatan"), "location"));
    brandRow->addLayout(brandText);
    brandRow->addStretch();
    auto* avatar = makeLabel(QStringLiteral("RA"), "avatar");
    avatar->setFixedSize(40, 40);
    avatar->setAlignment(Qt::AlignCenter);
    brandRow->addWidget(avatar);
    h->addLayout(brandRow);
    h->addSpacing(20);

    h->addWidget(makeLabel(QStringLiteral("Mau makan apa hari ini?"), "title"));
    h->addSpacing(12);

    m_search = new QLineEdit(header);
    m_search->setObjectName(QStringLiteral("search"));
    m_search->setPlaceholderText(QStringLiteral("Cari restoran atau menu, mis. \"ayam\""));
    m_search->setClearButtonEnabled(true);
    m_search->addAction(theme::searchIcon(), QLineEdit::LeadingPosition);
    h->addWidget(m_search);
    h->addSpacing(6);
    m_searchInfo = makeLabel(QString(), "caption", header);
    h->addWidget(m_searchInfo);
    h->addSpacing(10);

    // Category chips
    auto* chipRow = new QHBoxLayout();
    chipRow->setSpacing(6);
    auto* chipGroup = new QButtonGroup(header);
    for (const QString& c : allCategories()) {
        auto* chip = makeButton(QString(c).replace(QLatin1Char('&'), QStringLiteral("&&")), "", header);
        chip->setProperty("chip", true);
        chip->setCheckable(true);
        chip->setChecked(c == m_category);
        chip->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        chipGroup->addButton(chip);
        chipRow->addWidget(chip);
        connect(chip, &QPushButton::clicked, this, [this, c] {
            m_category = c;
            refresh();
        });
    }
    chipRow->addStretch();
    h->addLayout(chipRow);
    v->addWidget(header);

    // Sort + price filter
    auto* divider = new QFrame(panel);
    divider->setFixedHeight(1);
    divider->setStyleSheet(QStringLiteral("background: #F0F0F0;"));
    v->addWidget(divider);

    auto* controls = new QWidget(panel);
    auto* c = new QVBoxLayout(controls);
    c->setContentsMargins(28, 12, 28, 8);
    c->setSpacing(10);

    auto* sortRow = new QHBoxLayout();
    sortRow->setSpacing(10);
    sortRow->addWidget(makeLabel(QStringLiteral("Urutkan"), "sectionLabel"));
    auto* fieldSegment = new QFrame(controls);
    fieldSegment->setObjectName(QStringLiteral("fieldSegment"));
    auto* fieldLayout = new QHBoxLayout(fieldSegment);
    fieldLayout->setContentsMargins(4, 4, 4, 4);
    fieldLayout->setSpacing(2);
    m_fieldGroup = new QButtonGroup(controls);
    const QPair<QString, SortKey> fields[] = {
        {QStringLiteral("Nama"), SortKey::Name},
        {QStringLiteral("Harga"), SortKey::Price},
        {QStringLiteral("Jarak"), SortKey::Distance},
    };
    for (const auto& f : fields) {
        auto* b = makeButton(f.first, "", fieldSegment);
        b->setProperty("seg", QStringLiteral("field"));
        b->setCheckable(true);
        b->setChecked(f.second == m_sortKey);
        m_fieldGroup->addButton(b, int(f.second));
        fieldLayout->addWidget(b, 1);
    }
    sortRow->addWidget(fieldSegment, 1);
    c->addLayout(sortRow);

    auto* dirRow = new QHBoxLayout();
    dirRow->setSpacing(10);
    m_priceCombo = new QComboBox(controls);
    for (const PriceRange& r : kPriceRanges) m_priceCombo->addItem(QString::fromUtf8(r.label));
    m_priceCombo->setToolTip(QStringLiteral("Rentang harga dicari dengan range query pada BST"));
    m_priceCombo->setCursor(Qt::PointingHandCursor);
    dirRow->addWidget(m_priceCombo);
    dirRow->addStretch();
    auto* dirSegment = new QFrame(controls);
    dirSegment->setObjectName(QStringLiteral("dirSegment"));
    auto* dirLayout = new QHBoxLayout(dirSegment);
    dirLayout->setContentsMargins(3, 3, 3, 3);
    dirLayout->setSpacing(2);
    auto* dirGroup = new QButtonGroup(controls);
    m_dirAsc = makeButton(QString(), "", dirSegment);
    m_dirDesc = makeButton(QString(), "", dirSegment);
    for (QPushButton* b : {m_dirAsc, m_dirDesc}) {
        b->setProperty("seg", QStringLiteral("dir"));
        b->setCheckable(true);
        dirGroup->addButton(b);
        dirLayout->addWidget(b);
    }
    m_dirAsc->setChecked(true);
    dirRow->addWidget(dirSegment);
    c->addLayout(dirRow);

    m_resultSummary = makeLabel(QString(), "caption", controls);
    m_resultSummary->setTextFormat(Qt::RichText);
    c->addWidget(m_resultSummary);
    v->addWidget(controls);

    // Results
    m_list = new QListWidget(panel);
    m_list->setObjectName(QStringLiteral("results"));
    m_list->setMouseTracking(true);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_delegate = new RestaurantDelegate(m_restaurants, m_city, m_list);
    m_list->setItemDelegate(m_delegate);
    v->addWidget(m_list, 1);

    updateSortButtons();

    connect(m_search, &QLineEdit::textChanged, this, [this](const QString& text) {
        m_query = text;
        refresh();
    });
    connect(m_priceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int i) {
        m_priceFilter = i;
        refresh();
        updateTreePage();
    });
    connect(m_fieldGroup, &QButtonGroup::idClicked, this, [this](int id) {
        m_sortKey = SortKey(id);
        m_sortDir = SortDir::Asc;
        m_dirAsc->setChecked(true);
        updateSortButtons();
        refresh();
    });
    connect(m_dirAsc, &QPushButton::clicked, this, [this] {
        m_sortDir = SortDir::Asc;
        refresh();
    });
    connect(m_dirDesc, &QPushButton::clicked, this, [this] {
        m_sortDir = SortDir::Desc;
        refresh();
    });
    connect(m_list, &QListWidget::currentItemChanged, this, [this](QListWidgetItem* item) {
        if (m_syncing || !item) return;
        select(item->data(RestaurantDelegate::RestaurantRole).toInt());
    });

    return panel;
}

void MainWindow::updateSortButtons()
{
    switch (m_sortKey) {
    case SortKey::Name:
        m_dirAsc->setText(QStringLiteral("A\u2013Z"));
        m_dirDesc->setText(QStringLiteral("Z\u2013A"));
        break;
    case SortKey::Price:
        m_dirAsc->setText(QStringLiteral("Termurah"));
        m_dirDesc->setText(QStringLiteral("Termahal"));
        break;
    case SortKey::Distance:
        m_dirAsc->setText(QStringLiteral("Terdekat"));
        m_dirDesc->setText(QStringLiteral("Terjauh"));
        break;
    }
    m_delegate->setSortKey(m_sortKey);
}

// ---------------------------------------------------------------- data flow

void MainWindow::refresh()
{
    // 1. Binary search on the keyword index.
    const QVector<int> found = m_index.search(m_query);

    // 2. Price range via BST range query.
    QVector<bool> inRange(m_restaurants.size(), false);
    const PriceRange& range = kPriceRanges[m_priceFilter];
    m_priceTree.rangeQuery(range.lo, range.hi, [&](int, int restaurant) { inRange[restaurant] = true; });

    // 3. Category filter.
    std::vector<int> results;
    for (int i : found) {
        if (!inRange[i]) continue;
        if (m_category != QStringLiteral("Semua") && m_restaurants[i].category != m_category) continue;
        results.push_back(i);
    }

    // 4. Quick sort by the selected key; ties fall back to name order.
    const SortKey key = m_sortKey;
    const bool asc = m_sortDir == SortDir::Asc;
    ds::quickSort(results, [&](int a, int b) {
        const Restaurant& ra = m_restaurants[a];
        const Restaurant& rb = m_restaurants[b];
        const int byName = QString::localeAwareCompare(ra.name.toLower(), rb.name.toLower());
        double primary = 0;
        switch (key) {
        case SortKey::Name: primary = byName; break;
        case SortKey::Price: primary = ra.price - rb.price; break;
        case SortKey::Distance: primary = m_city.routeMeters(a) - m_city.routeMeters(b); break;
        }
        if (!asc) primary = -primary;
        if (primary != 0) return primary < 0;
        return byName != 0 ? byName < 0 : a < b;
    });
    m_results = QVector<int>(results.begin(), results.end());

    // Rebuild list
    m_syncing = true;
    m_list->clear();
    for (int i : m_results) {
        auto* item = new QListWidgetItem(m_list);
        item->setData(RestaurantDelegate::RestaurantRole, i);
        item->setText(m_restaurants[i].name); // accessibility / type-ahead
        item->setSizeHint(m_delegate->sizeHint(QStyleOptionViewItem(), m_list->model()->index(m_list->count() - 1, 0)));
    }
    m_syncing = false;

    static const char* const summaries[3][2] = {
        {"nama A\u2013Z", "nama Z\u2013A"},
        {"harga termurah", "harga termahal"},
        {"jarak terdekat", "jarak terjauh"},
    };
    m_resultSummary->setText(QStringLiteral("<b style='color:#171717'>%1</b> restoran &nbsp;\u00B7&nbsp; diurutkan "
                                            "dari %2 <span style='color:#A3A3A3'>(quick sort)</span>")
                                 .arg(m_results.size())
                                 .arg(QString::fromUtf8(summaries[int(m_sortKey)][asc ? 0 : 1])));
    m_searchInfo->setText(
        m_query.trimmed().isEmpty()
            ? QStringLiteral("Indeks %1 kata kunci siap dicari dengan binary search").arg(m_index.entryCount())
            : QStringLiteral("Binary search: %1 langkah pada %2 kata kunci \u2192 %3 cocok")
                  .arg(m_index.lastSteps())
                  .arg(m_index.entryCount())
                  .arg(found.size()));

    m_map->setVisibleRestaurants(m_results);
    if (m_selected >= 0 && !m_results.contains(m_selected)) select(-1, false);
    syncListSelection();
    updateHeapPage();
}

void MainWindow::select(int restaurant, bool recordHistory)
{
    m_selected = restaurant;
    m_navigating = false;
    m_map->setNavigating(false);
    m_map->setSelected(restaurant);
    if (restaurant >= 0) {
        m_map->focusOn(restaurant);
        if (recordHistory && (m_history.empty() || m_history.top() != restaurant)) m_history.push(restaurant);
        statusBar()->showMessage(QStringLiteral("%1 \u2013 rute %2 dihitung dengan Dijkstra.")
                                     .arg(m_restaurants[restaurant].name, formatDistance(m_city.routeMeters(restaurant))),
                                 5000);
    }
    syncListSelection();
    updateRoutePage();
    updateHistoryPage();
    updateQueuePage();
}

void MainWindow::syncListSelection()
{
    m_syncing = true;
    int row = -1;
    for (int i = 0; i < m_list->count(); ++i)
        if (m_list->item(i)->data(RestaurantDelegate::RestaurantRole).toInt() == m_selected) row = i;
    if (row >= 0) {
        m_list->setCurrentRow(row);
        m_list->scrollToItem(m_list->item(row));
    } else {
        m_list->clearSelection();
        m_list->setCurrentRow(-1);
    }
    m_syncing = false;
}

// ---------------------------------------------------------------- Graph tab

QWidget* MainWindow::buildRoutePage()
{
    auto* page = new QWidget(this);
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(24, 16, 24, 16);
    h->setSpacing(20);
    m_routeSummary = new QLabel(page);
    h->addWidget(makeExplainer(QStringLiteral("Rute terpendek"), QStringLiteral("Graph \u00B7 Dijkstra + min-heap"),
                               m_routeSummary, page));
    m_routeSteps = makePanelList(page);
    m_routeSteps->setSelectionMode(QAbstractItemView::NoSelection);
    h->addWidget(m_routeSteps, 1);
    return page;
}

void MainWindow::updateRoutePage()
{
    const ds::Graph& g = m_city.graph();
    const QString graphInfo = QStringLiteral("Graf jalan: <b>%1 simpul</b> (%2 persimpangan, titik jemput, lokasi Anda "
                                             "dan %3 restoran) serta <b>%4 sisi</b> berbobot jarak.")
                                  .arg(g.nodeCount())
                                  .arg(m_city.junctionCount())
                                  .arg(m_restaurants.size())
                                  .arg(g.edgeCount());
    m_routeSteps->clear();
    if (m_selected < 0) {
        m_routeSummary->setText(QStringLiteral("Pilih restoran untuk melihat rute terpendek dari lokasi Anda.<br><br>") +
                                graphInfo);
        m_routeSteps->addItem(QStringLiteral("Belum ada restoran yang dipilih."));
        return;
    }
    const Restaurant& r = m_restaurants[m_selected];
    const double meters = m_city.routeMeters(m_selected);
    m_routeSummary->setText(QStringLiteral("<b style='color:#171717'>%1</b><br>%2 &nbsp;\u00B7&nbsp; \u00B1%3 menit "
                                           "&nbsp;\u00B7&nbsp; %4 persimpangan<br><br>%5")
                                .arg(r.name.toHtmlEscaped(), formatDistance(meters))
                                .arg(etaMinutes(meters))
                                .arg(m_city.junctionsOnRoute(m_selected))
                                .arg(graphInfo));
    const auto steps = m_city.routeSteps(m_selected);
    for (size_t i = 0; i < steps.size(); ++i) {
        const auto& s = steps[i];
        QString text = QStringLiteral("%1.  %2").arg(i + 1).arg(s.text);
        if (s.meters > 0) text += QStringLiteral("   \u2014   %1").arg(formatDistance(s.meters));
        m_routeSteps->addItem(text);
    }
}

// ---------------------------------------------------------------- Stack tab

QWidget* MainWindow::buildHistoryPage()
{
    auto* page = new QWidget(this);
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(24, 16, 24, 16);
    h->setSpacing(20);
    m_historyInfo = new QLabel(page);
    auto* left = makeExplainer(QStringLiteral("Riwayat dilihat"), QStringLiteral("Stack \u00B7 LIFO"), m_historyInfo, page);
    auto* buttons = new QHBoxLayout();
    m_backButton = makeButton(QStringLiteral("\u2190 Kembali (pop)"), "primary", page);
    m_clearHistoryButton = makeButton(QStringLiteral("Kosongkan"), "ghost", page);
    buttons->addWidget(m_backButton);
    buttons->addWidget(m_clearHistoryButton);
    buttons->addStretch();
    static_cast<QVBoxLayout*>(left->layout())->insertLayout(3, buttons);
    h->addWidget(left);
    m_historyList = makePanelList(page);
    h->addWidget(m_historyList, 1);

    connect(m_backButton, &QPushButton::clicked, this, &MainWindow::goBack);
    connect(m_clearHistoryButton, &QPushButton::clicked, this, [this] {
        m_history.clear();
        updateHistoryPage();
    });
    connect(m_historyList, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        const int r = item->data(Qt::UserRole).toInt();
        if (r >= 0 && m_results.contains(r)) select(r);
    });
    return page;
}

void MainWindow::goBack()
{
    if (m_history.empty()) return;
    const int current = m_history.pop();
    if (!m_history.empty()) {
        const int previous = m_history.top();
        if (!m_results.contains(previous)) {
            // Previous restaurant is hidden by the filters; reset them so it can be shown.
            m_search->clear();
            m_priceCombo->setCurrentIndex(0);
        }
        select(previous, false);
        statusBar()->showMessage(QStringLiteral("Pop: %1 \u2192 kembali ke %2")
                                     .arg(m_restaurants[current].name, m_restaurants[previous].name),
                                 4000);
    } else {
        select(-1, false);
        statusBar()->showMessage(QStringLiteral("Pop: %1 \u2192 riwayat kosong").arg(m_restaurants[current].name), 4000);
    }
}

void MainWindow::updateHistoryPage()
{
    m_historyList->clear();
    int depth = 0;
    m_history.forEach([&](int r) {
        auto* item = new QListWidgetItem(
            QStringLiteral("%1%2").arg(depth == 0 ? QStringLiteral("TOP  \u25B8  ") : QStringLiteral("          "),
                                       m_restaurants[r].name),
            m_historyList);
        item->setData(Qt::UserRole, r);
        if (depth == 0) {
            QFont f = item->font();
            f.setBold(true);
            item->setFont(f);
            item->setForeground(theme::orange());
        }
        ++depth;
    });
    if (m_history.empty()) m_historyList->addItem(QStringLiteral("Riwayat masih kosong. Pilih restoran untuk push."));

    m_historyInfo->setText(
        QStringLiteral("Setiap restoran yang dibuka di-<b>push</b> ke stack. Tombol Kembali melakukan <b>pop</b> dan "
                       "membuka restoran di bawahnya.<br><br>Ukuran: <b>%1</b>%2")
            .arg(m_history.size())
            .arg(m_history.empty() ? QString()
                                   : QStringLiteral(" &nbsp;\u00B7&nbsp; Top: <b>%1</b>")
                                         .arg(m_restaurants[m_history.top()].name.toHtmlEscaped())));
    m_backButton->setEnabled(!m_history.empty());
    m_clearHistoryButton->setEnabled(!m_history.empty());
}

// ---------------------------------------------------------------- Queue tab

QWidget* MainWindow::buildQueuePage()
{
    auto* page = new QWidget(this);
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(24, 16, 24, 16);
    h->setSpacing(20);
    m_queueInfo = new QLabel(page);
    auto* left = makeExplainer(QStringLiteral("Antrian pesanan"), QStringLiteral("Queue \u00B7 FIFO"), m_queueInfo, page);
    auto* buttons = new QHBoxLayout();
    m_enqueueButton = makeButton(QStringLiteral("+ Pesan (enqueue)"), "secondary", page);
    m_dequeueButton = makeButton(QStringLiteral("Proses (dequeue)"), "primary", page);
    buttons->addWidget(m_enqueueButton);
    buttons->addWidget(m_dequeueButton);
    buttons->addStretch();
    static_cast<QVBoxLayout*>(left->layout())->insertLayout(3, buttons);
    h->addWidget(left);
    m_queueList = makePanelList(page);
    m_queueList->setSelectionMode(QAbstractItemView::NoSelection);
    h->addWidget(m_queueList, 1);

    connect(m_enqueueButton, &QPushButton::clicked, this, [this] { enqueueOrder(m_selected); });
    connect(m_dequeueButton, &QPushButton::clicked, this, &MainWindow::processNextOrder);
    return page;
}

void MainWindow::enqueueOrder(int restaurant)
{
    if (restaurant < 0) return;
    const Restaurant& r = m_restaurants[restaurant];
    if (!r.open) {
        statusBar()->showMessage(QStringLiteral("%1 sedang tutup, pesanan tidak bisa dibuat.").arg(r.name), 4000);
        return;
    }
    m_orders.enqueue({m_nextOrderNumber++, restaurant, QTime::currentTime()});
    m_tabs->setCurrentIndex(2);
    statusBar()->showMessage(QStringLiteral("Enqueue: pesanan dari %1 masuk antrian (posisi %2).")
                                 .arg(r.name)
                                 .arg(m_orders.size()),
                             4000);
    updateQueuePage();
}

void MainWindow::processNextOrder()
{
    if (m_orders.empty()) return;
    const Order o = m_orders.dequeue();
    statusBar()->showMessage(QStringLiteral("Dequeue: pesanan #%1 dari %2 sedang diproses driver.")
                                 .arg(o.number)
                                 .arg(m_restaurants[o.restaurant].name),
                             5000);
    updateQueuePage();
}

void MainWindow::updateQueuePage()
{
    m_queueList->clear();
    int position = 0;
    m_orders.forEach([&](const Order& o) {
        const QString tag = position == 0 ? QStringLiteral("FRONT") : QStringLiteral("%1").arg(position + 1);
        auto* item = new QListWidgetItem(QStringLiteral("%1   \u00B7   Pesanan #%2   \u00B7   %3   \u00B7   %4")
                                             .arg(tag, -6)
                                             .arg(o.number)
                                             .arg(m_restaurants[o.restaurant].name, o.placedAt.toString(QStringLiteral("HH:mm"))),
                                         m_queueList);
        if (position == 0) {
            QFont f = item->font();
            f.setBold(true);
            item->setFont(f);
            item->setForeground(theme::emeraldDark());
        }
        ++position;
    });
    if (m_orders.empty())
        m_queueList->addItem(QStringLiteral("Antrian kosong. Pilih restoran yang buka lalu tekan Pesan."));

    m_queueInfo->setText(
        QStringLiteral("Pesanan baru masuk di belakang (<b>enqueue</b>) dan diproses dari depan (<b>dequeue</b>), "
                       "sesuai urutan datang.<br><br>Jumlah antrian: <b>%1</b>%2")
            .arg(m_orders.size())
            .arg(m_orders.empty() ? QString()
                                  : QStringLiteral(" &nbsp;\u00B7&nbsp; Depan: <b>#%1</b>").arg(m_orders.front().number)));
    const bool canOrder = m_selected >= 0 && m_restaurants[m_selected].open;
    m_enqueueButton->setEnabled(canOrder);
    m_enqueueButton->setText(m_selected >= 0
                                 ? QStringLiteral("+ Pesan %1").arg(m_restaurants[m_selected].name.section(' ', 0, 1))
                                 : QStringLiteral("+ Pesan (enqueue)"));
    m_dequeueButton->setEnabled(!m_orders.empty());
    m_map->setQueuedCount(m_orders.size());
}

// ---------------------------------------------------------------- Heap tab

QWidget* MainWindow::buildHeapPage()
{
    auto* page = new QWidget(this);
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(24, 16, 24, 16);
    h->setSpacing(20);
    m_heapInfo = new QLabel(page);
    auto* left = makeExplainer(QStringLiteral("Top 5 rekomendasi"), QStringLiteral("Heap \u00B7 Priority Queue"),
                               m_heapInfo, page);
    m_heapMode = new QComboBox(page);
    m_heapMode->addItems({QStringLiteral("Prioritas: rating tertinggi (max-heap)"),
                          QStringLiteral("Prioritas: rute terdekat (min-heap)"),
                          QStringLiteral("Prioritas: harga termurah (min-heap)")});
    m_heapMode->setCursor(Qt::PointingHandCursor);
    static_cast<QVBoxLayout*>(left->layout())->insertWidget(3, m_heapMode);
    h->addWidget(left);
    m_heapList = makePanelList(page);
    h->addWidget(m_heapList, 1);

    connect(m_heapMode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { updateHeapPage(); });
    connect(m_heapList, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        const int r = item->data(Qt::UserRole).toInt();
        if (r >= 0) select(r);
    });
    return page;
}

void MainWindow::updateHeapPage()
{
    if (!m_heapList) return;
    const int mode = m_heapMode->currentIndex();
    auto higher = [this, mode](int a, int b) {
        const Restaurant& ra = m_restaurants[a];
        const Restaurant& rb = m_restaurants[b];
        switch (mode) {
        case 0: return ra.rating != rb.rating ? ra.rating > rb.rating : ra.reviews > rb.reviews;
        case 1: return m_city.routeMeters(a) < m_city.routeMeters(b);
        default: return ra.price != rb.price ? ra.price < rb.price : ra.rating > rb.rating;
        }
    };
    ds::PriorityQueue<int, decltype(higher)> heap(higher);
    for (int i : m_results) heap.push(i);

    m_heapList->clear();
    const int heapSize = heap.size();
    for (int rank = 1; rank <= 5 && !heap.empty(); ++rank) {
        const int i = heap.pop();
        const Restaurant& r = m_restaurants[i];
        QString metric;
        switch (mode) {
        case 0: metric = QStringLiteral("\u2605 %1 (%2 ulasan)").arg(QString::number(r.rating, 'f', 1), formatCount(r.reviews)); break;
        case 1: metric = formatDistance(m_city.routeMeters(i)); break;
        default: metric = QStringLiteral("%1/orang").arg(formatPrice(r.price)); break;
        }
        auto* item = new QListWidgetItem(QStringLiteral("#%1   %2   \u2014   %3").arg(rank).arg(r.name, metric), m_heapList);
        item->setIcon(QIcon(theme::dishAvatar(r.sprite, 28, !r.open)));
        item->setData(Qt::UserRole, i);
    }
    m_heapList->setIconSize(QSize(28, 28));
    if (heapSize == 0) m_heapList->addItem(QStringLiteral("Tidak ada restoran pada hasil pencarian saat ini."));

    m_heapInfo->setText(QStringLiteral("Semua <b>%1</b> hasil pencarian di-push ke binary heap, lalu 5 elemen "
                                       "teratas di-pop (O(log n) per pop). Dijkstra pada tab Rute juga memakai "
                                       "priority queue ini.")
                            .arg(heapSize));
}

// ---------------------------------------------------------------- BST tab

void MainWindow::buildPriceTree()
{
    for (int i = 0; i < m_restaurants.size(); ++i) m_priceTree.insert(m_restaurants[i].price, i);
}

QWidget* MainWindow::buildTreePage()
{
    auto* page = new QWidget(this);
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(24, 16, 24, 16);
    h->setSpacing(20);
    m_treeInfo = new QLabel(page);
    h->addWidget(makeExplainer(QStringLiteral("Indeks harga"), QStringLiteral("Binary Search Tree \u00B7 range query"),
                               m_treeInfo, page));
    m_tree = new QTreeWidget(page);
    m_tree->setHeaderHidden(true);
    m_tree->setIndentation(22);
    m_tree->setAnimated(true);
    m_tree->addTopLevelItem(addTreeNode(m_priceTree.root(), QStringLiteral("Akar")));
    m_tree->expandToDepth(2);
    h->addWidget(m_tree, 1);

    connect(m_tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item) {
        const int r = item->data(0, Qt::UserRole).toInt();
        if (m_results.contains(r)) select(r);
    });
    updateTreePage();
    return page;
}

QTreeWidgetItem* MainWindow::addTreeNode(const ds::BinarySearchTree<int, int>::Node* node, const QString& side)
{
    auto* item = new QTreeWidgetItem();
    item->setText(0, QStringLiteral("%1  \u00B7  %2  \u2014  %3")
                         .arg(side, formatPrice(node->key), m_restaurants[node->value].name));
    item->setData(0, Qt::UserRole, node->value);
    m_treeItems.insert(node->value, item);
    if (node->left) item->addChild(addTreeNode(node->left, QStringLiteral("Kiri")));
    if (node->right) item->addChild(addTreeNode(node->right, QStringLiteral("Kanan")));
    return item;
}

void MainWindow::updateTreePage()
{
    if (!m_tree) return;
    const PriceRange& range = kPriceRanges[m_priceFilter];
    int matches = 0;
    QVector<bool> inRange(m_restaurants.size(), false);
    m_priceTree.rangeQuery(range.lo, range.hi, [&](int, int r) {
        inRange[r] = true;
        ++matches;
    });
    for (auto it = m_treeItems.begin(); it != m_treeItems.end(); ++it) {
        QFont f = it.value()->font(0);
        f.setBold(m_priceFilter != 0 && inRange[it.key()]);
        it.value()->setFont(0, f);
        it.value()->setForeground(0, m_priceFilter != 0 && inRange[it.key()] ? theme::orange() : QColor(0x404040));
    }
    m_treeInfo->setText(QStringLiteral("Kunci: harga per orang. Nilai lebih kecil ke kiri, lebih besar atau sama "
                                       "ke kanan.<br><br><b>%1</b> simpul &nbsp;\u00B7&nbsp; tinggi <b>%2</b><br>"
                                       "Rentang aktif: <b>%3</b> \u2192 <b>%4</b> restoran%5")
                            .arg(m_priceTree.size())
                            .arg(m_priceTree.height())
                            .arg(QString::fromUtf8(range.label))
                            .arg(matches)
                            .arg(m_priceFilter != 0 ? QStringLiteral(" (disorot oranye)") : QString()));
}
