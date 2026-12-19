#include "devicemanagerwidget.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLinearGradient>
#include <QMetaObject>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QStringList>
#include <QStyle>
#include <QVariant>
#include <QVBoxLayout>

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {

QPixmap createWavingRobotPixmap(int size)
{
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal s = static_cast<qreal>(size);

    // Soft pastel aura behind robot
    QRadialGradient aura(s * 0.50, s * 0.54, s * 0.46);
    aura.setColorAt(0.0, QColor(94, 234, 212, 95));
    aura.setColorAt(0.7, QColor(196, 181, 253, 55));
    aura.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(aura);
    p.drawEllipse(QRectF(s * 0.04, s * 0.08, s * 0.92, s * 0.88));

    // Antenna
    p.setPen(QPen(QColor("#64748b"), 2.2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(s * 0.46, s * 0.12), QPointF(s * 0.46, s * 0.22));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#2dd4bf"));
    p.drawEllipse(QPointF(s * 0.46, s * 0.10), s * 0.055, s * 0.055);

    // Waving right arm
    p.setPen(QPen(QColor("#94a3b8"), 4.2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(s * 0.70, s * 0.72), QPointF(s * 0.86, s * 0.56));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#2dd4bf"));
    p.drawEllipse(QPointF(s * 0.87, s * 0.54), s * 0.06, s * 0.06);

    // Left arm
    p.setPen(QPen(QColor("#94a3b8"), 4.2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(s * 0.22, s * 0.72), QPointF(s * 0.15, s * 0.82));

    // Torso
    QLinearGradient bodyGrad(s * 0.24, s * 0.64, s * 0.68, s * 0.92);
    bodyGrad.setColorAt(0.0, QColor("#ffffff"));
    bodyGrad.setColorAt(1.0, QColor("#e2e8f0"));
    p.setBrush(bodyGrad);
    p.setPen(QPen(QColor("#cbd5e1"), 1.3));
    p.drawRoundedRect(QRectF(s * 0.26, s * 0.65, s * 0.40, s * 0.26), 10, 10);

    // Teal chest core
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#14b8a6"));
    p.drawEllipse(QPointF(s * 0.46, s * 0.77), s * 0.065, s * 0.065);

    // Ear pods
    p.setBrush(QColor("#5eead4"));
    p.drawRoundedRect(QRectF(s * 0.14, s * 0.36, s * 0.09, s * 0.18), 4, 4);
    p.drawRoundedRect(QRectF(s * 0.69, s * 0.36, s * 0.09, s * 0.18), 4, 4);

    // White glossy robot head
    QLinearGradient headGrad(s * 0.20, s * 0.21, s * 0.72, s * 0.64);
    headGrad.setColorAt(0.0, QColor("#ffffff"));
    headGrad.setColorAt(1.0, QColor("#e2e8f0"));
    p.setBrush(headGrad);
    p.setPen(QPen(QColor("#cbd5e1"), 1.4));
    p.drawRoundedRect(QRectF(s * 0.19, s * 0.22, s * 0.54, s * 0.44), 13, 13);

    // Dark slate visor
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#0f172a"));
    p.drawRoundedRect(QRectF(s * 0.25, s * 0.30, s * 0.42, s * 0.24), 8, 8);

    // Happy glowing cyan eyes & smile
    p.setBrush(QColor("#5eead4"));
    p.drawEllipse(QPointF(s * 0.37, s * 0.40), s * 0.048, s * 0.056);
    p.drawEllipse(QPointF(s * 0.55, s * 0.40), s * 0.048, s * 0.056);

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#5eead4"), 2.0, Qt::SolidLine, Qt::RoundCap));
    p.drawArc(QRectF(s * 0.39, s * 0.42, s * 0.14, s * 0.08), 200 * 16, 140 * 16);

    return pix;
}

QPixmap createPastelDeviceIcon(int deviceIdx, bool isOn)
{
    const int size = 44;
    QPixmap pix(size, size);
    pix.fill(Qt::transparent);

    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    static const char *accentColors[5] = {
        "#d97706", // Living Room Light - Warm Amber
        "#7c3aed", // Bedroom Light - Soft Violet
        "#0891b2", // Smart Fan - Cyan/Teal
        "#0d9488", // Air Conditioner - Teal
        "#475569"  // Smart Door Lock - Slate
    };
    static const char *softFillColors[5] = {
        "#fde68a",
        "#ddd6fe",
        "#cffafe",
        "#ccfbf1",
        "#cbd5e1"
    };

    QColor accent(accentColors[deviceIdx]);
    QColor softFill(softFillColors[deviceIdx]);

    // Soft glass icon tile
    p.setPen(QPen(isOn ? accent.lighter(135) : QColor("#e2e8f0"), 1.2));
    p.setBrush(isOn ? QColor(255, 255, 255, 215) : QColor(248, 250, 252, 230));
    p.drawRoundedRect(QRectF(1.5, 1.5, size - 3, size - 3), 11, 11);

    QColor stroke = isOn ? accent : QColor("#94a3b8");
    p.setPen(QPen(stroke, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));

    if (deviceIdx == 0) {
        // Table Lamp (Living Room Light)
        p.setBrush(isOn ? QBrush(softFill) : QBrush(QColor("#f1f5f9")));
        QPolygonF shade;
        shade << QPointF(15, 12) << QPointF(29, 12) << QPointF(33, 22) << QPointF(11, 22);
        p.drawPolygon(shade);
        p.drawLine(QPointF(22, 22), QPointF(22, 31));
        p.drawLine(QPointF(16, 32), QPointF(28, 32));
    } else if (deviceIdx == 1) {
        // Glowing Bulb (Bedroom Light)
        p.setBrush(isOn ? QBrush(softFill) : QBrush(QColor("#f1f5f9")));
        p.drawEllipse(QRectF(14, 9, 16, 16));
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(18, 28), QPointF(26, 28));
        p.drawLine(QPointF(19, 32), QPointF(25, 32));
    } else if (deviceIdx == 2) {
        // Smart Fan
        p.setBrush(isOn ? QBrush(softFill) : QBrush(QColor("#f1f5f9")));
        p.drawEllipse(QRectF(18.5, 8, 7, 10));
        p.drawEllipse(QRectF(25, 18.5, 10, 7));
        p.drawEllipse(QRectF(18.5, 26, 7, 10));
        p.drawEllipse(QRectF(9, 18.5, 10, 7));
        p.setBrush(QBrush(stroke));
        p.drawEllipse(QPointF(22, 22), 2.8, 2.8);
    } else if (deviceIdx == 3) {
        // Air Conditioner Unit + airflow waves
        p.setBrush(isOn ? QBrush(softFill) : QBrush(QColor("#f1f5f9")));
        p.drawRoundedRect(QRectF(9, 12, 26, 12), 3, 3);
        p.drawLine(QPointF(13, 19), QPointF(31, 19));
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(15, 27), QPointF(13, 32));
        p.drawLine(QPointF(22, 27), QPointF(22, 33));
        p.drawLine(QPointF(29, 27), QPointF(31, 32));
    } else {
        // Smart Door Lock
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(16, 9, 12, 12), 0, 180 * 16);
        p.setBrush(isOn ? QBrush(QColor("#a7f3d0")) : QBrush(QColor("#e2e8f0")));
        p.drawRoundedRect(QRectF(13, 18, 18, 15), 4, 4);
        p.setBrush(QBrush(stroke));
        p.drawEllipse(QPointF(22, 25), 2.0, 2.0);
    }

    return pix;
}

QIcon createStatMiniIcon(int kind)
{
    QPixmap pix(18, 18);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, true);

    if (kind == 0) {
        // Chip / devices icon
        p.setPen(QPen(QColor("#0d9488"), 1.6));
        p.setBrush(QColor("#ccfbf1"));
        p.drawRoundedRect(QRectF(4, 4, 10, 10), 2, 2);
        p.drawLine(QPointF(7, 1), QPointF(7, 4));
        p.drawLine(QPointF(11, 1), QPointF(11, 4));
        p.drawLine(QPointF(7, 14), QPointF(7, 17));
        p.drawLine(QPointF(11, 14), QPointF(11, 17));
    } else {
        // Glowing active dot
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(20, 184, 166, 65));
        p.drawEllipse(QPointF(9, 9), 7, 7);
        p.setBrush(QColor("#14b8a6"));
        p.drawEllipse(QPointF(9, 9), 4, 4);
    }
    return QIcon(pix);
}

} // namespace

// ----------------- PillToggleSwitch -----------------

PillToggleSwitch::PillToggleSwitch(QWidget *parent)
    : QAbstractButton(parent)
{
    setCheckable(true);
    setFixedSize(46, 24);
    setCursor(Qt::PointingHandCursor);
}

QSize PillToggleSwitch::sizeHint() const
{
    return QSize(46, 24);
}

void PillToggleSwitch::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const bool checked = isChecked();
    QColor trackColor = checked ? QColor("#2dd4bf") : QColor("#cbd5e1");
    if (underMouse()) {
        trackColor = checked ? QColor("#14b8a6") : QColor("#94a3b8");
    }

    p.setPen(Qt::NoPen);
    p.setBrush(trackColor);
    p.drawRoundedRect(QRectF(0, 0, width(), height()), height() / 2.0, height() / 2.0);

    const qreal knobSize = height() - 6.0;
    const qreal knobX = checked ? (width() - knobSize - 3.0) : 3.0;
    p.setBrush(QColor("#ffffff"));
    p.drawEllipse(QRectF(knobX, 3.0, knobSize, knobSize));
}

// ----------------- SchedulingChartWidget -----------------

SchedulingChartWidget::SchedulingChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(140);
}

void SchedulingChartWidget::setMetrics(const std::vector<int> &counts,
                                      const std::vector<double> &fcfsWaits,
                                      const std::vector<double> &prioWaits)
{
    taskCounts = counts;
    fcfsValues = fcfsWaits;
    prioValues = prioWaits;
    update();
}

void SchedulingChartWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF area = rect().adjusted(8, 10, -8, -24);
    if (taskCounts.empty() || area.width() < 40 || area.height() < 40) {
        return;
    }

    double maxVal = 1.0;
    for (double v : fcfsValues) maxVal = std::max(maxVal, v);
    for (double v : prioValues) maxVal = std::max(maxVal, v);
    maxVal *= 1.12;

    // Subtle horizontal gridlines
    p.setPen(QPen(QColor("#e2e8f0"), 1.0, Qt::DashLine));
    for (int g = 1; g <= 3; ++g) {
        qreal y = area.bottom() - (area.height() * g / 3.0);
        p.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
    }

    const int n = static_cast<int>(taskCounts.size());
    const qreal groupW = area.width() / n;
    const qreal barW = std::min<qreal>(14.0, groupW * 0.28);

    QPainterPath fcfsPath;
    QPainterPath prioPath;

    for (int i = 0; i < n; ++i) {
        const qreal cx = area.left() + (i + 0.5) * groupW;
        const qreal hFcfs = (fcfsValues[i] / maxVal) * area.height();
        const qreal hPrio = (prioValues[i] / maxVal) * area.height();

        QRectF rFcfs(cx - barW - 2.0, area.bottom() - hFcfs, barW, hFcfs);
        QRectF rPrio(cx + 2.0, area.bottom() - hPrio, barW, hPrio);

        // FCFS bar (soft mint-teal)
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(94, 234, 212, 190));
        p.drawRoundedRect(rFcfs, 3, 3);

        // Priority bar (lavender-violet)
        p.setBrush(QColor(167, 139, 250, 210));
        p.drawRoundedRect(rPrio, 3, 3);

        QPointF ptF(rFcfs.center().x(), rFcfs.top());
        QPointF ptP(rPrio.center().x(), rPrio.top());
        if (i == 0) {
            fcfsPath.moveTo(ptF);
            prioPath.moveTo(ptP);
        } else {
            fcfsPath.lineTo(ptF);
            prioPath.lineTo(ptP);
        }

        // X-axis label
        p.setPen(QColor("#64748b"));
        QFont f = p.font();
        f.setPointSize(8);
        p.setFont(f);
        p.drawText(QRectF(cx - groupW / 2.0, area.bottom() + 4, groupW, 18),
                   Qt::AlignCenter,
                   QString("%1").arg(taskCounts[i]));
    }

    // Smooth trend curves over bars
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#0d9488"), 2.0, Qt::SolidLine, Qt::RoundCap));
    p.drawPath(fcfsPath);

    p.setPen(QPen(QColor("#7c3aed"), 2.0, Qt::SolidLine, Qt::RoundCap));
    p.drawPath(prioPath);
}

// ----------------- DeviceManagerWidget -----------------

DeviceManagerWidget::DeviceManagerWidget(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    applyStyles();
    updateActiveDevices();
    runSchedulingBenchmarkUi();

    if (pthread_mutex_init(&queueMutex, nullptr) != 0) {
        perror("pthread_mutex_init failed");
    }
    if (sem_init(&taskSem, 0, 0) != 0) {
        perror("sem_init failed");
    }
    syncInitialized = true;
    printf("[M5] Queue mutex and counting semaphore initialized.\n");
    std::fflush(stdout);

    appendActivityLog("System online · Mutex & counting semaphore initialized.");

    ensureFifosExist();
    startWorkerThreads();
}

void DeviceManagerWidget::buildUi()
{
    setObjectName("deviceManagerRoot");

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(20, 16, 20, 18);
    rootLayout->setSpacing(16);

    // Top Welcome Glass Banner (Concept 2 style)
    auto *welcomeBanner = new QFrame(this);
    welcomeBanner->setObjectName("welcomeBanner");
    auto *bannerLayout = new QHBoxLayout(welcomeBanner);
    bannerLayout->setContentsMargins(20, 14, 20, 14);
    bannerLayout->setSpacing(16);

    auto *robotLabel = new QLabel(welcomeBanner);
    robotLabel->setPixmap(createWavingRobotPixmap(66));
    robotLabel->setFixedSize(66, 66);
    bannerLayout->addWidget(robotLabel);

    auto *greetBox = new QVBoxLayout();
    greetBox->setSpacing(3);
    auto *greetTitle = new QLabel("Welcome back, Ifra!", welcomeBanner);
    greetTitle->setObjectName("greetTitle");
    auto *greetSub = new QLabel("Your smart home devices are running smoothly.", welcomeBanner);
    greetSub->setObjectName("greetSub");
    greetBox->addWidget(greetTitle);
    greetBox->addWidget(greetSub);
    bannerLayout->addLayout(greetBox, 1);

    // 3 Stat Cards inside Welcome Banner
    auto makeBannerStat = [welcomeBanner](const QString &objName,
                                          const QIcon &miniIcon,
                                          const QString &valText,
                                          const QString &subText,
                                          QLabel **valOut,
                                          QLabel **subOut = nullptr) {
        auto *card = new QFrame(welcomeBanner);
        card->setObjectName(objName);
        auto *lay = new QVBoxLayout(card);
        lay->setContentsMargins(14, 10, 14, 10);
        lay->setSpacing(2);

        auto *iconLbl = new QLabel(card);
        iconLbl->setPixmap(miniIcon.pixmap(16, 16));
        lay->addWidget(iconLbl);

        auto *valLbl = new QLabel(valText, card);
        valLbl->setObjectName("bannerStatValue");
        auto *subLbl = new QLabel(subText, card);
        subLbl->setObjectName("bannerStatSub");
        lay->addWidget(valLbl);
        lay->addWidget(subLbl);

        *valOut = valLbl;
        if (subOut) {
            *subOut = subLbl;
        }
        return card;
    };

    bannerLayout->addWidget(
        makeBannerStat("statCardNeutral", createStatMiniIcon(0),
                       "5 Devices", "Total connected", &totalDevicesValueLabel));
    bannerLayout->addWidget(
        makeBannerStat("statCardMint", createStatMiniIcon(1),
                       "0 Active", "Currently on", &activeDevicesValueLabel));
    bannerLayout->addWidget(
        makeBannerStat("statCardLavender", createStatMiniIcon(0),
                       "Priority Mode", "Queued: 0 tasks",
                       &schedulerSummaryValueLabel, &pendingSummarySubLabel));

    // Action Pill Buttons on far right
    auto *quickBtnCol = new QVBoxLayout();
    quickBtnCol->setSpacing(7);

    auto *allOnBtn = new QPushButton("+ All ON", welcomeBanner);
    allOnBtn->setObjectName("tealPillBtn");
    allOnBtn->setFixedWidth(124);
    allOnBtn->setCursor(Qt::PointingHandCursor);
    connect(allOnBtn, &QPushButton::clicked, this, [this]() {
        setAllDevices(true);
    });

    auto *allOffBtn = new QPushButton("All OFF", welcomeBanner);
    allOffBtn->setObjectName("lavenderPillBtn");
    allOffBtn->setFixedWidth(124);
    allOffBtn->setCursor(Qt::PointingHandCursor);
    connect(allOffBtn, &QPushButton::clicked, this, [this]() {
        setAllDevices(false);
    });

    quickBtnCol->addWidget(allOnBtn);
    quickBtnCol->addWidget(allOffBtn);
    bannerLayout->addLayout(quickBtnCol);

    rootLayout->addWidget(welcomeBanner);

    // Main Split Body: Left = Connected Devices (3x2), Right = Chart + Activity Feed
    auto *bodyLayout = new QHBoxLayout();
    bodyLayout->setSpacing(16);

    // Left Container Panel: Connected Devices
    auto *devicesContainer = new QFrame(this);
    devicesContainer->setObjectName("glassContainer");
    auto *devicesWrapLayout = new QVBoxLayout(devicesContainer);
    devicesWrapLayout->setContentsMargins(18, 16, 18, 18);
    devicesWrapLayout->setSpacing(14);

    auto *devHeaderRow = new QHBoxLayout();
    auto *devHeaderText = new QVBoxLayout();
    devHeaderText->setSpacing(1);
    auto *devTitle = new QLabel("Connected Devices", devicesContainer);
    devTitle->setObjectName("sectionTitle");
    auto *devSub = new QLabel("All Devices (5)  ·  Process Worker & Mutex Sync", devicesContainer);
    devSub->setObjectName("sectionSub");
    devHeaderText->addWidget(devTitle);
    devHeaderText->addWidget(devSub);

    auto *ipcPill = new QLabel("IPC: rule_to_device", devicesContainer);
    ipcPill->setObjectName("filterPill");

    devHeaderRow->addLayout(devHeaderText, 1);
    devHeaderRow->addWidget(ipcPill);
    devicesWrapLayout->addLayout(devHeaderRow);

    auto *devicesGrid = new QGridLayout();
    devicesGrid->setSpacing(14);

    struct DeviceMeta {
        const char *name;
        const char *sub;
        const char *cardObj;
    };
    static const DeviceMeta deviceMeta[5] = {
        {"Living Room Light", "Warm White · Node 1", "pastelCardAmber"},
        {"Bedroom Light", "Relax · Node 2", "pastelCardLavender"},
        {"Smart Fan", "Airflow · Node 3", "pastelCardPearl"},
        {"Air Conditioner", "Cooling · Node 4", "pastelCardMint"},
        {"Smart Door Lock", "Security · Node 5", "pastelCardPearl"}
    };

    for (int i = 0; i < 5; ++i) {
        auto *card = new QFrame(devicesContainer);
        card->setObjectName(deviceMeta[i].cardObj);
        deviceCards[i] = card;

        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(16, 14, 16, 14);
        cardLayout->setSpacing(10);

        auto *topRow = new QHBoxLayout();
        auto *iconLbl = new QLabel(card);
        iconLbl->setFixedSize(44, 44);
        iconLbl->setPixmap(createPastelDeviceIcon(i, false));
        deviceIconLabels[i] = iconLbl;

        auto *toggleCol = new QVBoxLayout();
        toggleCol->setSpacing(3);
        toggleCol->setAlignment(Qt::AlignRight | Qt::AlignTop);

        auto *toggle = new PillToggleSwitch(card);
        connect(toggle, &QAbstractButton::clicked, this, [this, i, toggle]() {
            updateDeviceStatus(i, toggle->isChecked());
        });
        deviceToggles[i] = toggle;

        auto *stateLbl = new QLabel("OFF", card);
        stateLbl->setObjectName("toggleStateOff");
        stateLbl->setAlignment(Qt::AlignCenter);
        deviceStateLabels[i] = stateLbl;

        toggleCol->addWidget(toggle);
        toggleCol->addWidget(stateLbl);

        topRow->addWidget(iconLbl);
        topRow->addStretch();
        topRow->addLayout(toggleCol);
        cardLayout->addLayout(topRow);

        cardLayout->addStretch();

        auto *nameLbl = new QLabel(deviceMeta[i].name, card);
        nameLbl->setObjectName("deviceTitle");
        auto *subLbl = new QLabel(deviceMeta[i].sub, card);
        subLbl->setObjectName("deviceSub");
        cardLayout->addWidget(nameLbl);
        cardLayout->addWidget(subLbl);

        devicesGrid->addWidget(card, i / 3, i % 3);
    }

    // 6th Card: Hub Assistant Status (balanced 3x2 grid!)
    auto *assistantCard = new QFrame(devicesContainer);
    assistantCard->setObjectName("pastelCardAssistant");
    auto *assLayout = new QVBoxLayout(assistantCard);
    assLayout->setContentsMargins(16, 14, 16, 14);
    assLayout->setSpacing(8);

    auto *assHeader = new QHBoxLayout();
    auto *assTag = new QLabel("HUB ASSISTANT", assistantCard);
    assTag->setObjectName("assistantTag");
    auto *assDot = new QLabel("● LIVE", assistantCard);
    assDot->setObjectName("liveDot");
    assHeader->addWidget(assTag);
    assHeader->addStretch();
    assHeader->addWidget(assDot);
    assLayout->addLayout(assHeader);

    incomingCommandLabel = new QLabel(
        "Ready for toggle switches or FIFO commands on rule_to_device.", assistantCard);
    incomingCommandLabel->setObjectName("assistantBody");
    incomingCommandLabel->setWordWrap(true);
    assLayout->addWidget(incomingCommandLabel, 1);

    devicesGrid->addWidget(assistantCard, 1, 2);
    devicesWrapLayout->addLayout(devicesGrid, 1);
    bodyLayout->addWidget(devicesContainer, 3);

    // Right Column: FCFS vs Priority Scheduling + Real-time Activity Feed
    auto *rightCol = new QVBoxLayout();
    rightCol->setSpacing(16);

    // Chart Card
    auto *chartCard = new QFrame(this);
    chartCard->setObjectName("glassContainer");
    auto *chartLayout = new QVBoxLayout(chartCard);
    chartLayout->setContentsMargins(18, 16, 18, 14);
    chartLayout->setSpacing(8);

    auto *chartHeader = new QHBoxLayout();
    auto *chartTitle = new QLabel("FCFS vs Priority Scheduling", chartCard);
    chartTitle->setObjectName("sectionTitle");
    policyComboBox = new QComboBox(chartCard);
    policyComboBox->addItem("Priority");
    policyComboBox->addItem("FCFS");
    connect(policyComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int idx) {
                pthread_mutex_lock(&queueMutex);
                activePolicy = (idx == 0) ? SchedulingPolicy::PRIORITY : SchedulingPolicy::FCFS;
                pthread_mutex_unlock(&queueMutex);
                schedulerSummaryValueLabel->setText(idx == 0 ? "Priority Mode" : "FCFS Mode");
                appendActivityLog(QString("Scheduler switched to %1.")
                                      .arg(idx == 0 ? "Priority (1 = Highest)" : "FCFS"));
            });

    chartHeader->addWidget(chartTitle, 1);
    chartHeader->addWidget(policyComboBox);
    chartLayout->addLayout(chartHeader);

    // Legend row
    auto *legendRow = new QHBoxLayout();
    auto *fcfsLegend = new QLabel("● FCFS", chartCard);
    fcfsLegend->setObjectName("legendTeal");
    auto *prioLegend = new QLabel("● Priority", chartCard);
    prioLegend->setObjectName("legendViolet");
    benchmarkButton = new QPushButton("Run Benchmark", chartCard);
    benchmarkButton->setObjectName("miniRefreshBtn");
    benchmarkButton->setCursor(Qt::PointingHandCursor);
    connect(benchmarkButton, &QPushButton::clicked, this, [this]() {
        runSchedulingBenchmarkUi();
    });

    legendRow->addWidget(fcfsLegend);
    legendRow->addSpacing(8);
    legendRow->addWidget(prioLegend);
    legendRow->addStretch();
    legendRow->addWidget(benchmarkButton);
    chartLayout->addLayout(legendRow);

    chartWidget = new SchedulingChartWidget(chartCard);
    chartLayout->addWidget(chartWidget, 1);

    auto *chartFooter = new QHBoxLayout();
    efficiencyBadgeLabel = new QLabel("Wait Reduced ~36.6%", chartCard);
    efficiencyBadgeLabel->setObjectName("efficiencyText");
    auto *xLabel = new QLabel("Tasks: 5 · 10 · 20 · 40 · 80", chartCard);
    xLabel->setObjectName("sectionSub");
    chartFooter->addWidget(efficiencyBadgeLabel);
    chartFooter->addStretch();
    chartFooter->addWidget(xLabel);
    chartLayout->addLayout(chartFooter);

    rightCol->addWidget(chartCard, 1);

    // Activity Feed Card
    auto *feedCard = new QFrame(this);
    feedCard->setObjectName("glassContainer");
    auto *feedLayout = new QVBoxLayout(feedCard);
    feedLayout->setContentsMargins(18, 14, 18, 16);
    feedLayout->setSpacing(8);

    auto *feedHeader = new QHBoxLayout();
    auto *feedTitle = new QLabel("Real-time Activity Feed", feedCard);
    feedTitle->setObjectName("sectionTitle");
    auto *clearBtn = new QPushButton("Clear", feedCard);
    clearBtn->setObjectName("linkBtn");
    clearBtn->setCursor(Qt::PointingHandCursor);
    connect(clearBtn, &QPushButton::clicked, this, [this]() {
        if (activityLogEdit) {
            activityLogEdit->clear();
        }
    });

    feedHeader->addWidget(feedTitle, 1);
    feedHeader->addWidget(clearBtn);
    feedLayout->addLayout(feedHeader);

    activityLogEdit = new QPlainTextEdit(feedCard);
    activityLogEdit->setObjectName("activityFeed");
    activityLogEdit->setReadOnly(true);
    activityLogEdit->setMaximumBlockCount(400);

    feedLayout->addWidget(activityLogEdit, 1);
    rightCol->addWidget(feedCard, 1);

    bodyLayout->addLayout(rightCol, 2);
    rootLayout->addLayout(bodyLayout, 1);
}

void DeviceManagerWidget::applyStyles()
{
    setStyleSheet(R"(
        QWidget#deviceManagerRoot {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 #f1f5f9, stop:0.5 #f5f3ff, stop:1 #ecfeff);
            color: #1e293b;
        }
        QFrame#welcomeBanner {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                        stop:0 #ffffff, stop:0.65 #f8fafc, stop:1 #f5f3ff);
            border: 1px solid #e2e8f0;
            border-radius: 16px;
        }
        QLabel#greetTitle {
            color: #0f172a;
            font-size: 19px;
            font-weight: 700;
        }
        QLabel#greetSub {
            color: #64748b;
            font-size: 12px;
        }
        QFrame#statCardNeutral {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 12px;
            min-width: 112px;
        }
        QFrame#statCardMint {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 #f0fdfa, stop:1 #ecfeff);
            border: 1px solid #99f6e4;
            border-radius: 12px;
            min-width: 112px;
        }
        QFrame#statCardLavender {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 #f5f3ff, stop:1 #eef2ff);
            border: 1px solid #ddd6fe;
            border-radius: 12px;
            min-width: 122px;
        }
        QLabel#bannerStatValue {
            color: #0f172a;
            font-size: 14px;
            font-weight: 700;
        }
        QLabel#bannerStatSub {
            color: #64748b;
            font-size: 11px;
        }
        QPushButton#tealPillBtn {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                        stop:0 #2dd4bf, stop:1 #14b8a6);
            color: #ffffff;
            border: none;
            border-radius: 10px;
            padding: 8px 14px;
            font-size: 12px;
            font-weight: 700;
        }
        QPushButton#tealPillBtn:hover {
            background-color: #0d9488;
        }
        QPushButton#lavenderPillBtn {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                        stop:0 #a78bfa, stop:1 #8b5cf6);
            color: #ffffff;
            border: none;
            border-radius: 10px;
            padding: 8px 14px;
            font-size: 12px;
            font-weight: 700;
        }
        QPushButton#lavenderPillBtn:hover {
            background-color: #7c3aed;
        }
        QFrame#glassContainer {
            background-color: rgba(255, 255, 255, 0.92);
            border: 1px solid #e2e8f0;
            border-radius: 16px;
        }
        QLabel#sectionTitle {
            color: #0f172a;
            font-size: 15px;
            font-weight: 700;
        }
        QLabel#sectionSub {
            color: #64748b;
            font-size: 11px;
        }
        QLabel#filterPill {
            background-color: #f8fafc;
            color: #475569;
            border: 1px solid #e2e8f0;
            border-radius: 9px;
            padding: 5px 10px;
            font-size: 11px;
            font-weight: 600;
        }
        QFrame#pastelCardAmber {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 #fffbeb, stop:1 #fef3c7);
            border: 1px solid #fde68a;
            border-radius: 14px;
        }
        QFrame#pastelCardLavender {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 #f5f3ff, stop:1 #ede9fe);
            border: 1px solid #ddd6fe;
            border-radius: 14px;
        }
        QFrame#pastelCardMint {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 #f0fdfa, stop:1 #ccfbf1);
            border: 1px solid #99f6e4;
            border-radius: 14px;
        }
        QFrame#pastelCardPearl {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 #ffffff, stop:1 #f8fafc);
            border: 1px solid #e2e8f0;
            border-radius: 14px;
        }
        QFrame#pastelCardAssistant {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                        stop:0 #eef2ff, stop:1 #f0fdfa);
            border: 1px solid #c7d2fe;
            border-radius: 14px;
        }
        QLabel#deviceTitle {
            color: #0f172a;
            font-size: 13px;
            font-weight: 700;
        }
        QLabel#deviceSub {
            color: #64748b;
            font-size: 11px;
        }
        QLabel#toggleStateOn {
            color: #0d9488;
            font-size: 10px;
            font-weight: 700;
        }
        QLabel#toggleStateOff {
            color: #94a3b8;
            font-size: 10px;
            font-weight: 700;
        }
        QLabel#assistantTag {
            color: #6d28d9;
            font-size: 10px;
            font-weight: 700;
            letter-spacing: 0.6px;
        }
        QLabel#liveDot {
            color: #0d9488;
            font-size: 10px;
            font-weight: 700;
        }
        QLabel#assistantBody {
            color: #334155;
            font-size: 12px;
            font-weight: 500;
        }
        QComboBox {
            background-color: #f8fafc;
            color: #0f172a;
            border: 1px solid #cbd5e1;
            border-radius: 8px;
            padding: 4px 10px;
            font-size: 12px;
            font-weight: 600;
        }
        QLabel#legendTeal {
            color: #0d9488;
            font-size: 11px;
            font-weight: 700;
        }
        QLabel#legendViolet {
            color: #7c3aed;
            font-size: 11px;
            font-weight: 700;
        }
        QPushButton#miniRefreshBtn {
            background-color: #f5f3ff;
            color: #6d28d9;
            border: 1px solid #ddd6fe;
            border-radius: 7px;
            padding: 4px 10px;
            font-size: 11px;
            font-weight: 600;
        }
        QPushButton#miniRefreshBtn:hover {
            background-color: #ede9fe;
        }
        QLabel#efficiencyText {
            color: #0d9488;
            font-size: 12px;
            font-weight: 700;
        }
        QPushButton#linkBtn {
            background: transparent;
            color: #64748b;
            border: none;
            font-size: 11px;
            font-weight: 600;
        }
        QPushButton#linkBtn:hover {
            color: #0f172a;
        }
        QPlainTextEdit#activityFeed {
            background-color: #f8fafc;
            color: #334155;
            border: 1px solid #e2e8f0;
            border-radius: 10px;
            font-size: 11px;
            padding: 8px;
        }
    )");
}

void DeviceManagerWidget::appendActivityLog(const QString &entry)
{
    if (!activityLogEdit) {
        return;
    }
    const QString ts = QDateTime::currentDateTime().toString("hh:mm AP");
    activityLogEdit->appendPlainText(QString("• %1  |  %2").arg(ts, entry));
}

void DeviceManagerWidget::updatePendingCountLabel(size_t count)
{
    if (pendingSummarySubLabel) {
        pendingSummarySubLabel->setText(QString("Queued: %1 tasks").arg(count));
    }
}

void DeviceManagerWidget::setAllDevices(bool turnOn)
{
    for (int i = 0; i < 5; ++i) {
        std::string deviceName = deviceManager.getDeviceName(i);
        QString action = turnOn ? "ON" : "OFF";
        QString command = QString("%1,%2,%3,%4")
                              .arg(i + 1)
                              .arg(QString::fromStdString(deviceName))
                              .arg(action)
                              .arg(1);
        runDeviceWorker(command);
        deviceManager.setDeviceStatus(i, turnOn);
    }
    updateActiveDevices();

    incomingCommandLabel->setText(
        turnOn ? "All 5 devices switched ON via DeviceWorker."
               : "Eco routine: all 5 devices switched OFF.");
    appendActivityLog(turnOn ? "Routine: All 5 devices turned ON"
                             : "Routine: All 5 devices turned OFF");
}

void DeviceManagerWidget::triggerEmergencyAction(bool active)
{
    if (active) {
        // Urgent emergency response: warning lights ON, ventilation ON, door unlocked
        const int urgentIndices[4] = {0, 1, 2, 4};
        for (int idx : urgentIndices) {
            std::string deviceName = deviceManager.getDeviceName(idx);
            QString command = QString("%1,%2,ON,1")
                                  .arg(idx + 1)
                                  .arg(QString::fromStdString(deviceName));
            runDeviceWorker(command);
            deviceManager.setDeviceStatus(idx, true);
        }
        updateActiveDevices();
        incomingCommandLabel->setText(
            "EMERGENCY MODE: Warning lights & ventilation ON, Door unlocked (Priority 1).");
        appendActivityLog("EMERGENCY: Urgent device actions applied (Lights/Fan ON, Door Unlocked)");
    } else {
        incomingCommandLabel->setText("Emergency Mode cleared. Returning to normal monitoring.");
        appendActivityLog("EMERGENCY: Emergency Mode deactivated");
    }
}

void DeviceManagerWidget::updateDeviceStatus(int index, bool status)
{
    std::string deviceName = deviceManager.getDeviceName(index);
    QString action = status ? "ON" : "OFF";

    QString command =
        QString("%1,%2,%3,%4")
            .arg(index + 1)
            .arg(QString::fromStdString(deviceName))
            .arg(action)
            .arg(2);

    runDeviceWorker(command);
    deviceManager.setDeviceStatus(index, status);
    updateActiveDevices();

    incomingCommandLabel->setText(
        QString("%1 switched %2 (DeviceWorker exited 0).")
            .arg(QString::fromStdString(deviceName), action));
    appendActivityLog(
        QString("%1 turned %2").arg(QString::fromStdString(deviceName), action));
}

void DeviceManagerWidget::updateActiveDevices()
{
    bool statuses[5] = {false};
    int activeCount = 0;
    deviceManager.getDeviceSnapshot(statuses, activeCount);

    totalDevicesValueLabel->setText("5 Devices");
    activeDevicesValueLabel->setText(QString("%1 Active").arg(activeCount));

    for (int i = 0; i < 5; ++i) {
        if (deviceIconLabels[i]) {
            deviceIconLabels[i]->setPixmap(createPastelDeviceIcon(i, statuses[i]));
        }
        if (deviceToggles[i]) {
            deviceToggles[i]->blockSignals(true);
            deviceToggles[i]->setChecked(statuses[i]);
            deviceToggles[i]->blockSignals(false);
        }
        if (deviceStateLabels[i]) {
            deviceStateLabels[i]->setText(statuses[i] ? (i == 4 ? "Unlocked" : "ON")
                                                      : (i == 4 ? "Locked" : "OFF"));
            deviceStateLabels[i]->setObjectName(statuses[i] ? "toggleStateOn" : "toggleStateOff");
            deviceStateLabels[i]->style()->unpolish(deviceStateLabels[i]);
            deviceStateLabels[i]->style()->polish(deviceStateLabels[i]);
        }
    }
}

void DeviceManagerWidget::runSchedulingBenchmarkUi()
{
    const std::vector<int> counts = {5, 10, 20, 40, 80};
    std::vector<double> fcfsWaits;
    std::vector<double> prioWaits;

    for (int n : counts) {
        std::vector<ScheduledTask> workload = TaskScheduler::generateWorkload(n);
        ScheduleMetrics fcfs = TaskScheduler::runFCFS(workload);
        ScheduleMetrics prio = TaskScheduler::runPriority(workload);
        fcfsWaits.push_back(fcfs.avgWaitingTimeMs);
        prioWaits.push_back(prio.avgWaitingTimeMs);
    }

    if (chartWidget) {
        chartWidget->setMetrics(counts, fcfsWaits, prioWaits);
    }

    const double pct = ((fcfsWaits.back() - prioWaits.back()) / fcfsWaits.back()) * 100.0;
    efficiencyBadgeLabel->setText(QString("Priority %1% Faster (80 tasks)").arg(pct, 0, 'f', 1));
    appendActivityLog(
        QString("Benchmark: 80 tasks -> FCFS %1 ms vs Priority %2 ms")
            .arg(fcfsWaits.back(), 0, 'f', 1)
            .arg(prioWaits.back(), 0, 'f', 1));
}

void DeviceManagerWidget::runDeviceWorker(const QString &command)
{
    QByteArray workerPath =
        (QCoreApplication::applicationDirPath() + "/DeviceWorker").toLocal8Bit();

    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("Pipe creation failed");
        return;
    }

    pid_t processId = fork();
    if (processId < 0) {
        perror("Fork failed");
        ::close(pipefd[0]);
        ::close(pipefd[1]);
        return;
    }

    if (processId == 0) {
        ::close(pipefd[1]);

        if (dup2(pipefd[0], STDIN_FILENO) == -1) {
            perror("dup2 failed");
            _exit(EXIT_FAILURE);
        }

        ::close(pipefd[0]);

        execl(workerPath.constData(),
              "DeviceWorker",
              (char*)nullptr);

        perror("Exec failed");
        _exit(EXIT_FAILURE);
    } else {
        ::close(pipefd[0]);

        QByteArray data = command.toLocal8Bit();
        data.append('\n');

        ssize_t totalWritten = 0;
        while (totalWritten < data.size()) {
            ssize_t bytesWritten = write(
                pipefd[1],
                data.constData() + totalWritten,
                data.size() - totalWritten);

            if (bytesWritten < 0) {
                if (errno == EINTR) {
                    continue;
                }
                perror("Pipe write failed");
                break;
            }
            if (bytesWritten == 0) {
                break;
            }
            totalWritten += bytesWritten;
        }

        ::close(pipefd[1]);

        int childStatus = 0;
        while (waitpid(processId, &childStatus, 0) == -1) {
            if (errno != EINTR) {
                perror("Waitpid failed");
                return;
            }
        }

        if (WIFEXITED(childStatus)) {
            printf("Device Worker exited with status: %d\n", WEXITSTATUS(childStatus));
            std::fflush(stdout);
        }
    }
}

QString DeviceManagerWidget::fifoRuleToDevicePath() const
{
    return QCoreApplication::applicationDirPath() + "/rule_to_device";
}

QString DeviceManagerWidget::fifoDeviceToRulePath() const
{
    return QCoreApplication::applicationDirPath() + "/device_to_rule";
}

void DeviceManagerWidget::ensureFifosExist()
{
    auto createFifo = [](const QString &path) {
        QByteArray pathBytes = path.toLocal8Bit();
        if (mkfifo(pathBytes.constData(), 0666) == -1 && errno != EEXIST) {
            perror("mkfifo failed");
        }
    };

    createFifo(fifoRuleToDevicePath());
    createFifo(fifoDeviceToRulePath());
}

void* DeviceManagerWidget::commandThreadEntry(void *arg)
{
    auto *self = static_cast<DeviceManagerWidget*>(arg);
    self->commandReceiverLoop();
    return nullptr;
}

void* DeviceManagerWidget::statusThreadEntry(void *arg)
{
    auto *self = static_cast<DeviceManagerWidget*>(arg);
    self->statusUpdateLoop();
    return nullptr;
}

void DeviceManagerWidget::startWorkerThreads()
{
    stopThreads = false;

    int rcCmd = pthread_create(&commandThread, nullptr, &DeviceManagerWidget::commandThreadEntry, this);
    if (rcCmd == 0) {
        commandThreadCreated = true;
        printf("[M4] Command receiver thread started (TID: %lu)\n",
               static_cast<unsigned long>(commandThread));
        appendActivityLog(QString("Command thread started (TID %1)")
                              .arg(static_cast<qulonglong>(commandThread)));
    } else {
        fprintf(stderr, "[M4] Failed to create command thread: %s\n", std::strerror(rcCmd));
    }

    pthread_attr_t statusAttr;
    pthread_attr_init(&statusAttr);
    const size_t desiredStackSize = 1024 * 1024; // 1 MB
    int rcAttr = pthread_attr_setstacksize(&statusAttr, desiredStackSize);
    if (rcAttr != 0) {
        fprintf(stderr, "[M4] pthread_attr_setstacksize failed: %s\n", std::strerror(rcAttr));
    }
    pthread_attr_setdetachstate(&statusAttr, PTHREAD_CREATE_JOINABLE);

    size_t configuredStackSize = 0;
    pthread_attr_getstacksize(&statusAttr, &configuredStackSize);
    printf("[M4] Status thread attribute configured: stack size = %zu bytes (1 MB)\n",
           configuredStackSize);

    int rcStatus = pthread_create(&statusThread, &statusAttr, &DeviceManagerWidget::statusThreadEntry, this);
    pthread_attr_destroy(&statusAttr);

    if (rcStatus == 0) {
        statusThreadCreated = true;
        printf("[M4] Status update thread started (TID: %lu)\n",
               static_cast<unsigned long>(statusThread));
        appendActivityLog(QString("Status thread started (TID %1, stack %2 KB)")
                              .arg(static_cast<qulonglong>(statusThread))
                              .arg(static_cast<qulonglong>(configuredStackSize / 1024)));
    } else {
        fprintf(stderr, "[M4] Failed to create status thread: %s\n", std::strerror(rcStatus));
    }

    std::fflush(stdout);
}

void DeviceManagerWidget::commandReceiverLoop()
{
    printf("[M4] Command receiver thread running (pthread_self: %lu)\n",
           static_cast<unsigned long>(pthread_self()));
    std::fflush(stdout);

    QString fifoPath = fifoRuleToDevicePath();
    QByteArray fifoData = fifoPath.toLocal8Bit();

    int fd = open(fifoData.constData(), O_RDWR | O_NONBLOCK);
    if (fd == -1) {
        perror("FIFO open failed");
        return;
    }

    QString pendingBuffer;

    while (!stopThreads && !g_shutdownRequested) {
        char buffer[256] = {0};
        ssize_t bytesRead = read(fd, buffer, sizeof(buffer) - 1);

        if (bytesRead > 0) {
            pendingBuffer += QString::fromLocal8Bit(buffer, bytesRead);

            int newlineIdx;
            while ((newlineIdx = pendingBuffer.indexOf('\n')) != -1) {
                QString command = pendingBuffer.left(newlineIdx).trimmed();
                pendingBuffer.remove(0, newlineIdx + 1);

                if (command.isEmpty()) {
                    continue;
                }

                QStringList parts = command.split(',');
                if (parts.size() == 4) {
                    bool validId = false;
                    int deviceId = parts[0].trimmed().toInt(&validId);

                    if (validId && deviceId >= 1 && deviceId <= 5) {
                        bool validPriority = false;
                        int priority = parts[3].trimmed().toInt(&validPriority);
                        if (!validPriority || priority < 1) {
                            priority = 2;
                        }

                        DeviceTask task;
                        task.deviceId = deviceId;
                        task.deviceName = parts[1].trimmed();
                        task.status = (parts[2].trimmed().toUpper() == "ON");
                        task.priority = priority;
                        task.rawCommand = command;

                        pthread_mutex_lock(&queueMutex);
                        pendingTasks.push_back(task);
                        size_t pendingCount = pendingTasks.size();
                        pthread_mutex_unlock(&queueMutex);

                        sem_post(&taskSem);

                        printf("[M5] Queued FIFO command: Device %d (%s) -> %s (priority %d). Pending: %zu\n",
                               task.deviceId,
                               task.deviceName.toLocal8Bit().constData(),
                               task.status ? "ON" : "OFF",
                               task.priority,
                               pendingCount);
                        std::fflush(stdout);

                        if (!stopThreads && !g_shutdownRequested) {
                            QMetaObject::invokeMethod(
                                this,
                                [this, task, pendingCount]() {
                                    updatePendingCountLabel(pendingCount);
                                    incomingCommandLabel->setText(
                                        QString("FIFO queued: %1 -> %2 (Priority %3)")
                                            .arg(task.deviceName,
                                                 task.status ? "ON" : "OFF")
                                            .arg(task.priority));
                                },
                                Qt::QueuedConnection);
                        }
                    }
                }
            }
        }

        usleep(100000);
    }

    ::close(fd);
    printf("[M3/M4] Command receiver thread stopped and FIFO descriptor closed.\n");
    std::fflush(stdout);
}

void DeviceManagerWidget::statusUpdateLoop()
{
    printf("[M4] Status update thread running (pthread_self: %lu)\n",
           static_cast<unsigned long>(pthread_self()));
    std::fflush(stdout);

    QString responsePath = fifoDeviceToRulePath();
    QByteArray responseFifoData = responsePath.toLocal8Bit();

    while (!stopThreads && !g_shutdownRequested) {
        if (sem_wait(&taskSem) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("sem_wait failed");
            break;
        }

        if (stopThreads || g_shutdownRequested) {
            break;
        }

        DeviceTask task{};
        bool hasTask = false;
        const char *policyLabel = "FCFS";
        size_t remainingCount = 0;

        pthread_mutex_lock(&queueMutex);
        if (!pendingTasks.empty()) {
            size_t chosenIdx = 0;
            if (activePolicy == SchedulingPolicy::PRIORITY) {
                policyLabel = "Priority";
                for (size_t i = 1; i < pendingTasks.size(); ++i) {
                    if (pendingTasks[i].priority < pendingTasks[chosenIdx].priority) {
                        chosenIdx = i;
                    }
                }
            }
            task = pendingTasks[chosenIdx];
            pendingTasks.erase(pendingTasks.begin() + static_cast<std::ptrdiff_t>(chosenIdx));
            remainingCount = pendingTasks.size();
            hasTask = true;
        }
        pthread_mutex_unlock(&queueMutex);

        if (!hasTask) {
            continue;
        }

        deviceManager.setDeviceStatus(task.deviceId - 1, task.status);

        printf("[M5/M6] Consumer (%s) processed Device %d (%s) -> %s (priority %d)\n",
               policyLabel,
               task.deviceId,
               task.deviceName.toLocal8Bit().constData(),
               task.status ? "ON" : "OFF",
               task.priority);
        std::fflush(stdout);

        QString policyStr = QString::fromLatin1(policyLabel);
        if (!stopThreads && !g_shutdownRequested) {
            QMetaObject::invokeMethod(
                this,
                [this, task, policyStr, remainingCount]() {
                    updateActiveDevices();
                    updatePendingCountLabel(remainingCount);
                    incomingCommandLabel->setText(
                        QString("FIFO (%1): %2 -> %3 (P%4)")
                            .arg(policyStr,
                                 task.deviceName,
                                 task.status ? "ON" : "OFF")
                            .arg(task.priority));
                    appendActivityLog(
                        QString("FIFO [%1]: %2 -> %3 (P%4)")
                            .arg(policyStr,
                                 task.deviceName,
                                 task.status ? "ON" : "OFF")
                            .arg(task.priority));
                },
                Qt::QueuedConnection);
        }

        QString response = task.rawCommand + "\n";
        QByteArray responseData = response.toLocal8Bit();

        int writeFd = open(responseFifoData.constData(), O_WRONLY | O_NONBLOCK);
        if (writeFd != -1) {
            write(writeFd, responseData.constData(), responseData.size());
            ::close(writeFd);
        }
    }

    printf("[M4] Status update thread stopped.\n");
    std::fflush(stdout);
}

void DeviceManagerWidget::performCleanShutdown()
{
    if (shutdownDone) {
        return;
    }
    shutdownDone = true;

    printf("[M3] Performing clean shutdown...\n");
    std::fflush(stdout);

    stopThreads = true;

    if (syncInitialized) {
        sem_post(&taskSem);
    }

    if (commandThreadCreated) {
        pthread_join(commandThread, nullptr);
        commandThreadCreated = false;
        printf("[M4] Command receiver thread joined.\n");
    }

    if (statusThreadCreated) {
        pthread_join(statusThread, nullptr);
        statusThreadCreated = false;
        printf("[M4] Status update thread joined.\n");
    }

    if (syncInitialized) {
        sem_destroy(&taskSem);
        pthread_mutex_destroy(&queueMutex);
        syncInitialized = false;
        printf("[M5] Queue mutex and semaphore destroyed.\n");
    }

    int status = 0;
    pid_t reapedPid;
    while ((reapedPid = waitpid(-1, &status, WNOHANG)) > 0) {
        printf("[M3] Reaped child process PID: %d\n", reapedPid);
    }

    auto removeFifo = [](const QString &path) {
        QByteArray pathBytes = path.toLocal8Bit();
        if (::unlink(pathBytes.constData()) == 0) {
            printf("[M3] Removed FIFO: %s\n", pathBytes.constData());
        } else if (errno != ENOENT) {
            perror("unlink FIFO failed");
        }
    };

    removeFifo(fifoRuleToDevicePath());
    removeFifo(fifoDeviceToRulePath());

    printf("[M3] Clean shutdown complete.\n");
    std::fflush(stdout);
}

DeviceManagerWidget::~DeviceManagerWidget()
{
    performCleanShutdown();
}
