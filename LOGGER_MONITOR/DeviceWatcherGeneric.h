#ifndef DEVICE_WATCHER_GENERIC_H
#define DEVICE_WATCHER_GENERIC_H

#include <vector>
#include <memory>
#include <QObject>

class DataDisplay;
class DeviceGenericSetting;

class QTimer;
class DeviceWatcherGeneric : public QObject
{
    Q_OBJECT

public:
    DeviceWatcherGeneric(DataDisplay* display, QObject* parent = nullptr);
    ~DeviceWatcherGeneric();

    void linkDisplay(DataDisplay* display);
    void linkDevice(std::shared_ptr<DeviceGenericSetting> device);

    void moveToThread(QThread* thread);


public slots:
    void stopWatching();
    void startWatching();

private slots:
    void onWatchTick();

private:
    std::vector<std::shared_ptr<DeviceGenericSetting>> Devices;
    DataDisplay* Display;
    QTimer* m_timer;
};

#endif 
