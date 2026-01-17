#ifndef INTERFACE_H
#define INTERFACE_H

#include <QString>
#include "chartspage.h"
#include "historypage.h"


bool sendMsg(const QString & msg);
void setSendAddr(const QString& ip, uint16_t port);
void setChart(ChartsPage *chart);
void setHistory(HistoryPage* history);
void UpdateChartDir();
void EndSaveChart();
void UpdateHistoryPage();
void InitUdpFunction();
void InitUdpSocket(uint16_t port);
void DeInitUdpSocket();

#endif // INTERFACE_H
