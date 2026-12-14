#include "DeviceWatcherGeneric.h"
#include "DataDisplay.h"
#include <spdlog/spdlog.h>
#include <spdlog/logger.h>
#include "device_generic_setting.h"
#include <QTimer>
#include <QThread>

DeviceWatcherGeneric::DeviceWatcherGeneric(DataDisplay* display, QObject* parent)
    : QObject(parent)
    , Display(display)
    , m_timer(new QTimer(this))
{

    this->linkDisplay(display);
    // 30Hz => ~33ms interval
    m_timer->setInterval(5);
    connect(m_timer, &QTimer::timeout, this, &DeviceWatcherGeneric::onWatchTick);
}

DeviceWatcherGeneric::~DeviceWatcherGeneric() { stopWatching(); }

void DeviceWatcherGeneric::linkDevice(std::shared_ptr<DeviceGenericSetting> device)
{
    device->linkSink(Display->SinkLogger->addSink(device->TAG_NAME));

    Display->makePorts(Devices.size(),device->getCoordDisplay(), device->getParamDisplay());
    if (device) { Devices.push_back(device); }
}

void DeviceWatcherGeneric::linkDisplay(DataDisplay* display)
{
    Display = display;
}

void DeviceWatcherGeneric::startWatching() { m_timer->start(); }

void DeviceWatcherGeneric::stopWatching() { m_timer->stop(); }

void DeviceWatcherGeneric::onWatchTick()
{
    if (!Display) return;

    for (int i = 0; i < static_cast<int>(Devices.size()); ++i) 
    {
        auto& device = Devices[i];
        if (device) 
        {
            Display->displayCoords(i, device->getCoordDisplay());
            Display->displayValues(i, device->getParamDisplay());
        }
    }
}

void DeviceWatcherGeneric::moveToThread(QThread* thread)
{
    QObject::moveToThread(thread);
    m_timer->moveToThread(thread);
    QObject::connect(thread,&QThread::started,this,&DeviceWatcherGeneric::startWatching);
}

