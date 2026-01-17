#include "udpfunction.h"

UDPFunction::UDPFunction(QObject *parent) : QObject(parent),m_func(nullptr)
{
    m_udpSocket = new QUdpSocket(this);
    m_udpSocket->bind(QHostAddress::LocalHost,3000);
    connect(m_udpSocket, SIGNAL(readyRead()), this, SLOT(processPendingDatagrams()));
}

void UDPFunction::setProcess(UDPProcess func){
    m_func = func;
}

void UDPFunction::processPendingDatagrams()
{
    while (m_udpSocket->hasPendingDatagrams())
    {
        QByteArray datagram;
        datagram.resize(m_udpSocket->pendingDatagramSize());
        QHostAddress sender;
        quint16 senderPort;

        m_udpSocket->readDatagram(datagram.data(), datagram.size(), &sender, &senderPort);
        QString msg = QString::fromUtf8(datagram);
        if(m_func)
            m_func(msg);
        qDebug() << msg;
    }
}

bool UDPFunction::SendMsg(const QString& msg,const QString& ip,uint16_t port){

    QByteArray datagram = msg.toUtf8();
    qint64 sentBytes = m_udpSocket->writeDatagram(datagram,QHostAddress(ip),port);
    if(sentBytes < 0)
        return false;
    else
        return true;
}
