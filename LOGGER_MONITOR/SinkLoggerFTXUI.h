#ifndef SINK_LOGGER_FTXUI_H
#define SINK_LOGGER_FTXUI_H

#include <spdlog/common.h>
#include <spdlog/details/log_msg.h>
#include <spdlog/sinks/base_sink.h>


#include <ftxui/dom/elements.hpp>
#include <mutex>
#include <vector>
#include <string>
#include <queue>
#include <list>

class SinkLoggerFTXUI : public spdlog::sinks::base_sink<std::mutex>
{
public:
    SinkLoggerFTXUI(std::string name): m_name(name) 
    {
     Number = CounterSink; CounterSink++; 
     log_list.resize(10,"----------------------");
    }
    int Number = 0;
    static constexpr int SizeLog{10};
    static int CounterSink;

    ~SinkLoggerFTXUI() override = default;

    std::vector<ftxui::Element>& getLogElements();
    const std::string& getName() const { return m_name; }
    void setName(const std::string& name) { m_name = name; }

protected:
    void sink_it_(const spdlog::details::log_msg& msg) override;
    void flush_() override;

private:
    static ftxui::Color levelToColor(spdlog::level::level_enum level);
    static std::string levelToString(spdlog::level::level_enum level);

    std::string m_name;
    std::mutex mutex_log;

         std::list<std::string> log_list;
public:
    std::vector<ftxui::Element> log_output{SizeLog, ftxui::text("")};
};

#endif // SINK_LOGGER_FTXUI_H
