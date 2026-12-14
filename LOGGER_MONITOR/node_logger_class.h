#ifndef NODE_LOGGER_CLASS_H
#define NODE_LOGGER_CLASS_H

#include <spdlog/spdlog.h>
#include <spdlog/logger.h>
#include <SinkLoggerFTXUI.h>

class LoggerNodeClass
{
    public:
    std::string TAG_NAME;
    explicit LoggerNodeClass(std::string NAME, std::shared_ptr<SinkLoggerFTXUI> sink): TAG_NAME(NAME)
    {

            m_logger = spdlog::get(TAG_NAME);
        if(!m_logger)
        {
            m_logger = std::make_shared<spdlog::logger>(TAG_NAME, spdlog::sinks_init_list{});
            m_logger->set_pattern("[%H:%M:%S %z] [%^%L%$] [thread %t] %v");
            spdlog::register_logger(m_logger);
        }

        linkToSink(sink);
    }

    std::shared_ptr<spdlog::logger> m_logger = nullptr;
    void linkToSink(std::shared_ptr<SinkLoggerFTXUI> sink) { m_logger->sinks().push_back(sink); }
    void slotSendMessage(const std::string& message)
    { if(m_logger->sinks().empty()) return; m_logger->log(spdlog::level::info, message); }

    LoggerNodeClass& operator<<(const std::string& message)
    { if(m_logger->sinks().empty()) return *this; m_logger->log(spdlog::level::info, message); return *this; }
};

//std::shared_ptr<LoggerNodeClass>& operator<<(std::shared_ptr<LoggerNodeClass>& node, const std::string& message); 
//std::shared_ptr<LoggerNodeClass>& operator<<(std::shared_ptr<LoggerNodeClass>& node, const std::string& message) 
//{node->slotSendMessage(message); return node;}

#endif
