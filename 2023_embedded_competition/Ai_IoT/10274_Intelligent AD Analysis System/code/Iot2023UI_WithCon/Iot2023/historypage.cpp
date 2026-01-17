#include "historypage.h"
#include <QDir>
#include <QCoreApplication>
#include <QDebug>
#include <QLabel>
#include "listchart.h"

HistoryPage::HistoryPage(QWidget *parent)
    : QWidget{parent},m_vlay(new QVBoxLayout(this)),m_hlay(new QHBoxLayout()),m_listView(new QListView()),m_model()
{
    this->setLayout(m_vlay);

    m_vlay->setSpacing(40);
    QHBoxLayout *title_lay = new QHBoxLayout();
    title_lay->setAlignment(Qt::AlignHCenter);
    QLabel *title = new QLabel("History Interface");
    title_lay->addWidget(title);


    m_vlay->addLayout(title_lay);

    m_hlay->setAlignment(Qt::AlignHCenter);
    // m_hlay->setContentsMargins(210,10,10,0);
    m_hlay->addWidget(m_listView);
    m_vlay->addLayout(m_hlay);

    // 设置item的对齐方式为居中对齐
    m_listView->setModel(&m_model);
    m_listView->setItemDelegate(new CenteredItemDelegate(m_listView));
    m_listView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_listView->setSpacing(10);
    m_listView->setContentsMargins(50,10,10,50);

    UpdateList();

    // 处理点击事件的槽函数
    QObject::connect(m_listView, &QListView::clicked, [this](const QModelIndex& index)
    {
           auto dir = this->m_model.data(index).toString();
           auto item = new ListChart(nullptr,dir);
           item->setGeometry(200,300,this->width(),this->height());
           item->setWindowTitle(dir);
           item->show();
    });

    InitStyle();
}


void HistoryPage::UpdateList() {
    QString pre_dir = QCoreApplication::applicationDirPath() + "/../../saveData/";
    QStringList subfolders = getSubfolders(pre_dir);
    m_model.clear();
    for (const QString& subfolder : subfolders)
    {
        QStandardItem* item = new QStandardItem(subfolder);
        m_model.appendRow(item);
    }
}

QStringList HistoryPage::getSubfolders(const QString& folderPath)
{
    QDir folder(folderPath);
    QStringList subfolders;

    QFileInfoList folderList = folder.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QFileInfo& folderInfo : folderList)
    {
        subfolders.append(folderInfo.fileName());
    }

    return subfolders;
}

void HistoryPage::InitStyle(){
    this->setStyleSheet(
                        "QLabel{"
                        // "background:rgba(85,170,255,0);"
                        "color:white;"
                        "font-style:MingLiU-ExtB;"
                        "font-size:35px;"
                        "}"
                        );

    m_listView->setStyleSheet(
                        "QListView{"
                            "color:#DCDCDC;"
                            "font-style:MingLiU-ExtB;"
                            "font-size:25px;"
                            // "border-top: 1px solid  #C0C0C0;"
                            "text-align: center;"
                        "}"
                        "QListView::item{"
                            "border-top: 2px solid  #A9A9A9;"
//                            "border-bottom: 2px solid  #C0C0C0;"
                        "}"
                        );
}
