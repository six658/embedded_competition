/********************************************************************************
** Form generated from reading UI file 'iotui.ui'
**
** Created by: Qt User Interface Compiler version 5.12.12
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_IOTUI_H
#define UI_IOTUI_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_IotUI
{
public:
    QFrame *frame;
    QWidget *verticalLayoutWidget;
    QVBoxLayout *verticalLayout;
    QWidget *widget;
    QHBoxLayout *horizontalLayout_2;
    QPushButton *pushButton_2;
    QPushButton *pushButton_3;
    QPushButton *pushButton_4;
    QPushButton *pushButton_5;
    QPushButton *pushButton;

    void setupUi(QWidget *IotUI)
    {
        if (IotUI->objectName().isEmpty())
            IotUI->setObjectName(QString::fromUtf8("IotUI"));
        IotUI->resize(1220, 1020);
        IotUI->setStyleSheet(QString::fromUtf8("*{\n"
"background:rgb(255, 255, 255);\n"
"font-size:15px;\n"
"font-style:MingLiU-ExtB;\n"
"}\n"
"QWidget{\n"
"border:sold 10px rgba(0,0,0);\n"
"background:transparent;\n"
"}\n"
"#frame{\n"
"border-radius:30;\n"
"border:sold 10px rgba(0,0,0);\n"
"background-color: 	#696969;\n"
"}"));
        frame = new QFrame(IotUI);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setGeometry(QRect(10, 10, 1200, 1000));
        frame->setFrameShape(QFrame::StyledPanel);
        frame->setFrameShadow(QFrame::Raised);
        verticalLayoutWidget = new QWidget(frame);
        verticalLayoutWidget->setObjectName(QString::fromUtf8("verticalLayoutWidget"));
        verticalLayoutWidget->setGeometry(QRect(20, 50, 1161, 931));
        verticalLayout = new QVBoxLayout(verticalLayoutWidget);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        widget = new QWidget(verticalLayoutWidget);
        widget->setObjectName(QString::fromUtf8("widget"));
        widget->setMinimumSize(QSize(660, 780));

        verticalLayout->addWidget(widget);

        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setSpacing(100);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        horizontalLayout_2->setContentsMargins(50, -1, 50, -1);
        pushButton_2 = new QPushButton(verticalLayoutWidget);
        pushButton_2->setObjectName(QString::fromUtf8("pushButton_2"));
        QSizePolicy sizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(pushButton_2->sizePolicy().hasHeightForWidth());
        pushButton_2->setSizePolicy(sizePolicy);
        pushButton_2->setMinimumSize(QSize(0, 40));
        pushButton_2->setMaximumSize(QSize(40, 40));
        pushButton_2->setStyleSheet(QString::fromUtf8("QPushButton {\n"
"	border-image: url(:/Image/Img/ad.png);\n"
"}\n"
"\n"
"QPushButton:checked {\n"
"	border-image: url(:/Image/Img/ad_checked.png);\n"
"}"));

        horizontalLayout_2->addWidget(pushButton_2);

        pushButton_3 = new QPushButton(verticalLayoutWidget);
        pushButton_3->setObjectName(QString::fromUtf8("pushButton_3"));
        sizePolicy.setHeightForWidth(pushButton_3->sizePolicy().hasHeightForWidth());
        pushButton_3->setSizePolicy(sizePolicy);
        pushButton_3->setMaximumSize(QSize(40, 40));
        pushButton_3->setStyleSheet(QString::fromUtf8("QPushButton {\n"
"	border-image: url(:/Image/Img/keshihua.png);\n"
"}\n"
"\n"
"QPushButton:checked {\n"
"	border-image: url(:/Image/Img/keshihua_checked.png);\n"
"}"));

        horizontalLayout_2->addWidget(pushButton_3);

        pushButton_4 = new QPushButton(verticalLayoutWidget);
        pushButton_4->setObjectName(QString::fromUtf8("pushButton_4"));
        sizePolicy.setHeightForWidth(pushButton_4->sizePolicy().hasHeightForWidth());
        pushButton_4->setSizePolicy(sizePolicy);
        pushButton_4->setMaximumSize(QSize(40, 40));
        pushButton_4->setStyleSheet(QString::fromUtf8("QPushButton {\n"
"	border-image: url(:/Image/Img/lishijilu.png);\n"
"}\n"
"\n"
"QPushButton:checked {\n"
"	border-image: url(:/Image/Img/lishijilu_checked.png);\n"
"}"));

        horizontalLayout_2->addWidget(pushButton_4);

        pushButton_5 = new QPushButton(verticalLayoutWidget);
        pushButton_5->setObjectName(QString::fromUtf8("pushButton_5"));
        pushButton_5->setMaximumSize(QSize(40, 40));
        pushButton_5->setStyleSheet(QString::fromUtf8("QPushButton {\n"
"	border-image: url(:/Image/Img/shezhi.png);\n"
"}\n"
"\n"
"QPushButton:checked {\n"
"	border-image: url(:/Image/Img/shezhi_checked.png);\n"
"}"));

        horizontalLayout_2->addWidget(pushButton_5);


        verticalLayout->addLayout(horizontalLayout_2);

        pushButton = new QPushButton(frame);
        pushButton->setObjectName(QString::fromUtf8("pushButton"));
        pushButton->setGeometry(QRect(20, 10, 35, 35));
        pushButton->setStyleSheet(QString::fromUtf8("border-image: url(:/Image/Img/exit.png);"));

        retranslateUi(IotUI);

        QMetaObject::connectSlotsByName(IotUI);
    } // setupUi

    void retranslateUi(QWidget *IotUI)
    {
        IotUI->setWindowTitle(QApplication::translate("IotUI", "IotUI", nullptr));
        pushButton_2->setText(QString());
        pushButton_3->setText(QString());
        pushButton_4->setText(QString());
        pushButton_5->setText(QString());
        pushButton->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class IotUI: public Ui_IotUI {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_IOTUI_H
