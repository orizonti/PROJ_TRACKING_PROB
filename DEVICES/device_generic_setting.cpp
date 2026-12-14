#include "device_generic_setting.h"
#include "node_logger_class.h"

void DeviceGenericSetting::linkSink(std::shared_ptr<SinkLoggerFTXUI> sink) 
{ 
    qDebug() << "[DEVICE GENERIC LINK TO LOGGER]" << sink->getName();
    NumberLogger = sink->Number;
    node_logger = std::make_shared<LoggerNodeClass>(TAG_NAME,sink); 
};
