#ifndef UDPFUNCTION_H
#define UDPFUNCTION_H

#include <QtNetwork>
#include <functional>

using UDPProcess = std::function<void(const QString& msg)>;

class UDPFunction : public QObject
{
    Q_OBJECT

public:
    UDPFunction(QObject *parent = nullptr);

    void setProcess(UDPProcess func);

    bool SendMsg(const QString& msg,const QString& ip,uint16_t port);

public slots:
    void processPendingDatagrams();

private:
    QUdpSocket *m_udpSocket;
    UDPProcess m_func;
};


#endif // UDPFUNCTION_H
