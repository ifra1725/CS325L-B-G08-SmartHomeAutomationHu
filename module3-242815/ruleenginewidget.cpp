#include "ruleenginewidget.h"
#include <QtWidgets>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <signal.h>

namespace {
class FaultChart : public QWidget {
public:
    QVector<QPoint> values;
    FaultChart() {
        setMinimumSize(225,125);
        QFile f(QCoreApplication::applicationDirPath()+"/m6_results.csv");
        if (!f.open(QIODevice::ReadOnly)) return;
        f.readLine();
        while (!f.atEnd()) {
            auto row=f.readLine().trimmed().split(',');
            if (row.size()==3) values.append(QPoint(row[1].toInt(),row[2].toInt()));
        }
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        if(values.size()!=5) {p.drawText(rect(),Qt::AlignCenter,"M6 data unavailable");return;}
        int h=height()-30;
        for(int n=0;n<=5;n++){
            int y=h-n*h/5;
            p.setPen(QColor("#64748b"));p.drawText(0,y+5,QString::number(n*10));
            p.setPen(QColor("#e2e8f0"));p.drawLine(23,y,width(),y);
        }
        for(int series=0;series<2;series++){
            p.setPen(QPen(QColor(series?"#7c3aed":"#0d9488"),2));
            QPolygon line;
            for(int i=0;i<5;i++){
                int x=36+i*(width()-55)/4;
                int faults=series?values[i].y():values[i].x();
                QPoint pt(x,h-h*faults/50);
                line<<pt;
                p.drawEllipse(pt,3,3);
                if(!series) p.drawText(x-8,h+20,QString::number((i+1)*12));
            }
            p.drawPolyline(line);
        }
    }
};
}

RuleEngineWidget::RuleEngineWidget(QWidget *parent): QWidget(parent),
    engine(new QProcess(this)),feedback(new QTimer(this)) {
    setObjectName("ruleRoot");
    setAttribute(Qt::WA_StyledBackground);
    setStyleSheet(R"(
    QWidget#ruleRoot {background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #f1f5f9,stop:0.5 #f5f3ff,stop:1 #ecfeff);}
    QLabel {color:#0f172a;background:transparent;font-size:12px;}
    QLabel#title {font-size:19px;font-weight:bold;}
    QLabel#heading {font-size:15px;font-weight:bold;}
    QLabel#hint {color:#64748b;}
    QFrame#panel,QPlainTextEdit {background:white;border:1px solid #e2e8f0;border-radius:16px;color:#334155;}
    QCheckBox {color:#334155;font-weight:bold;}
    QCheckBox::indicator {width:32px;height:16px;border-radius:8px;background:#cbd5e1;}
    QCheckBox::indicator:checked {background:#0d9488;}
    QSpinBox {background:white;color:#0f172a;border:1px solid #cbd5e1;border-radius:6px;padding:4px;}
    )");
    auto label=[](QString text,QString name="hint"){
        auto *l=new QLabel(text);l->setObjectName(name);l->setWordWrap(true);return l;
    };
    auto panel=[](){
        auto *f=new QFrame;f->setObjectName("panel");return f;
    };
    auto *root=new QVBoxLayout(this);
    root->setContentsMargins(20,16,20,18);root->setSpacing(16);
    auto *top=panel();root->addWidget(top);
    auto *banner=new QHBoxLayout(top);
    banner->setContentsMargins(20,14,20,14);
    auto *greeting=new QVBoxLayout;
    greeting->addWidget(label("Welcome back, Rao!","title"));
    greeting->addWidget(label("Manage your smart home automation rules."));
    banner->addLayout(greeting,2);
    auto *active=label("","heading");
    auto *state=label("Starting","heading");
    active->setStyleSheet("QLabel#heading{background:#ecfeff;color:#0f766e;padding:12px;border-radius:12px;}");
    state->setStyleSheet("QLabel#heading{background:#f5f3ff;color:#6d28d9;padding:12px;border-radius:12px;}");
    banner->addWidget(active);banner->addWidget(state);
    auto *body=new QHBoxLayout;root->addLayout(body,1);body->setSpacing(16);
    auto *left=panel();body->addWidget(left,3);
    auto *rules=new QVBoxLayout(left);
    rules->setContentsMargins(18,16,18,18);rules->setSpacing(10);
    rules->addWidget(label("Automation Rules","heading"));
    rules->addWidget(label("Sensor input  ·  sensor_to_rule"));
    auto *right=new QVBoxLayout;body->addLayout(right,2);
    auto *chart=panel();right->addWidget(chart,1);
    auto *plot=new QVBoxLayout(chart);
    plot->addWidget(label("FIFO vs LRU Page Faults","heading"));
    plot->addWidget(label("<font color='#0d9488'>● FIFO</font> &nbsp; <font color='#7c3aed'>● LRU</font>"));
    plot->addWidget(new FaultChart,1);
    plot->addWidget(label("Page references  ·  3 frames"));
    right->addWidget(label("Real-time Activity Feed","heading"));
    auto *feed=new QPlainTextEdit;feed->setReadOnly(true);feed->setMaximumBlockCount(150);
    right->addWidget(feed,1);
    auto log=[feed](QString message){
        feed->appendPlainText(QTime::currentTime().toString("HH:mm:ss  ")+message);
    };
    const QString dir=QCoreApplication::applicationDirPath();
    const QStringList types={"LIGHT","TEMPERATURE","MOTION"};
    const QStringList commands={"1,Living Room Light,ON,2","3,Smart Fan,ON,2","2,Bedroom Light,ON,2"};
    const QStringList names={"Living Room Light","Smart Fan","Bedroom Light"};
    const QStringList tests={"Light below (lux)","Temperature above (°C)","Condition"};
    const QStringList colors={"#fffbeb","#ecfeff","#f5f3ff"};
    QVector<QCheckBox*> switches;
    QVector<QSpinBox*> limits;
    for(int i=0;i<3;i++){
        auto *card=panel();rules->addWidget(card,1);
        card->setStyleSheet(QString("QFrame#panel{background:%1;border-radius:14px;border:1px solid #e2e8f0;}").arg(colors[i]));
        auto *grid=new QGridLayout(card);
        grid->addWidget(label(names[i]+" ON","heading"),0,0);
        auto *toggle=new QCheckBox;toggle->setChecked(i==0);
        switches.append(toggle);grid->addWidget(toggle,0,1);
        grid->addWidget(label(tests[i]),1,0);
        auto *limit=new QSpinBox;
        if (i == 0) limit->setRange(0, 1000);
        else if (i == 1) limit->setRange(-50, 100);
        else limit->setRange(0, 0);
        limit->setValue(i==2?0:30);limit->setEnabled(i!=2);

        limits.append(limit);
        if (i == 2) {
            limit->hide();
            grid->addWidget(label("Motion detected (1)"),1,1);
        } else {
            grid->addWidget(limit,1,1);
        }

    }
    auto *ack=label("Waiting for device feedback");
    ack->setTextFormat(Qt::PlainText);
    rules->addWidget(label("Device feedback","heading"));rules->addWidget(ack);
    auto save=[=](){
        QSaveFile f(dir+"/rule-settings.txt");
        if(!f.open(QIODevice::WriteOnly)){log(f.errorString());return false;}
        int count=0;
        for(int i=0;i<3;i++){
            bool on=switches[i]->isChecked();count+=on;
            switches[i]->setText(on?"ON":"OFF");
            QByteArray row=QString("%1 %2 %3 %4\n").arg(int(on)).arg(types[i]).arg(limits[i]->value()).arg(commands[i]).toUtf8();
            if(f.write(row)!=row.size()){log(f.errorString());return false;}
        }
        if(!f.commit()){log(f.errorString());return false;}
        active->setText(QString("%1 / 3 active").arg(count));return true;
    };
    if(!save()){state->setText("Settings error");return;}
    auto apply=[=](){if(!save()){state->setText("Unsaved");}else log("Rules saved");};
    for(auto *box:switches) connect(box,&QCheckBox::toggled,this,apply);
    for(auto *box:limits) connect(box,&QSpinBox::editingFinished,this,apply);

    QByteArray path=QFile::encodeName(dir+"/device_to_rule");
    ::mkfifo(path.constData(),0600);
    struct stat info{};
    if(::lstat(path.constData(),&info)==0 && S_ISFIFO(info.st_mode))
        ackFd=::open(path.constData(),O_RDONLY|O_NONBLOCK|O_CLOEXEC|O_NOFOLLOW);
    if(ackFd<0) ack->setText("Feedback FIFO unavailable");
    else {
        connect(feedback,&QTimer::timeout,this,[this,ack,log,pending=QByteArray()]() mutable {
            char buf[2048];
            auto n=::read(ackFd,buf,sizeof(buf));
            if(n<=0)return;
            pending.append(buf,int(n));
            int end;
            while((end=pending.indexOf('\n'))>=0){
                auto fields=pending.left(end).trimmed().split(',');
                pending.remove(0,end+1);
                if(fields.size()!=3 && fields.size()!=4)continue;
                QString msg=QString::fromUtf8(fields[1])+"  ·  "+QString::fromUtf8(fields[2]);
                ack->setText(msg);log("ACK  "+msg);
            }
            if(pending.size()>4096)pending.clear();
        });
        feedback->start(100);
    }
    engine->setWorkingDirectory(dir);
    engine->setProcessChannelMode(QProcess::MergedChannels);
    connect(engine,&QProcess::readyReadStandardOutput,this,[=](){
        while(engine->canReadLine()){
            QString line=QString::fromUtf8(engine->readLine()).trimmed();
            if(line.startsWith("Emergency detected:") ||
               line.startsWith("Sensor:") || line.startsWith("Command sent:") ||
               line.startsWith("Events processed:") || line.contains("unavailable") ||
               line.contains("Invalid") || line.contains("failed"))log(line);
        }
    });
    connect(engine,&QProcess::started,this,[state](){state->setText("Running");});
    connect(engine,&QProcess::errorOccurred,this,[=](){state->setText("Error");log(engine->errorString());});
    connect(engine,QOverload<int,QProcess::ExitStatus>::of(&QProcess::finished),this,
        [state](int,QProcess::ExitStatus){state->setText("Stopped");});
    engine->start(dir+"/RuleEngine",QStringList{});
}
void RuleEngineWidget::performCleanShutdown(){
    if(stopped)return;
    stopped=true;
    feedback->stop();
    if(ackFd>=0)::close(ackFd);
    if(engine->state()==QProcess::Starting)engine->waitForStarted(1000);
    if(engine->state()==QProcess::Running && engine->processId()>0){
        ::kill(pid_t(engine->processId()),SIGINT);
        if(!engine->waitForFinished(2500)){engine->kill();engine->waitForFinished(500);}
    }
}
RuleEngineWidget::~RuleEngineWidget(){performCleanShutdown();}
