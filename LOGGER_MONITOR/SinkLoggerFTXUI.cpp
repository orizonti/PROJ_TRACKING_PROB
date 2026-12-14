#include "SinkLoggerFTXUI.h"
#include <spdlog/pattern_formatter.h>
#include <iostream>
int SinkLoggerFTXUI::CounterSink = 0;

void SinkLoggerFTXUI::sink_it_(const spdlog::details::log_msg& msg)
{
    //std::cout << "LOG SIZE: " << log_output.size();
    //std::lock_guard<std::mutex> lock(mutex_);

    //std::lock_guard<std::mutex> lock(mutex_log);
    spdlog::memory_buf_t buf;
    spdlog::pattern_formatter formatter("%v");
    formatter.format(msg, buf);
    std::string formatted = fmt::to_string(buf);

   log_list.push_back(formatted);
if(log_list.size() > 10) log_list.pop_front();
}


void SinkLoggerFTXUI::flush_() { }

std::vector<ftxui::Element>& SinkLoggerFTXUI::getLogElements() 
{
    //std::lock_guard<std::mutex> lock(mutex_log);
    log_output.clear();

    for (const auto& str : log_list) 
    log_output.push_back(ftxui::text(str) | ftxui::color(ftxui::Color::White));

    return log_output;
}

ftxui::Color SinkLoggerFTXUI::levelToColor(spdlog::level::level_enum level)
{
    switch (level) {
        case spdlog::level::trace:    return ftxui::Color::GrayDark;
        case spdlog::level::debug:    return ftxui::Color::Blue;
        case spdlog::level::info:     return ftxui::Color::White;
        case spdlog::level::warn:     return ftxui::Color::Yellow;
        case spdlog::level::err:      return ftxui::Color::Red;
        case spdlog::level::critical: return ftxui::Color::Magenta;
        default:                      return ftxui::Color::White;
    }
}

std::string SinkLoggerFTXUI::levelToString(spdlog::level::level_enum level)
{
    switch (level) {
        case spdlog::level::trace:    return "TRACE";
        case spdlog::level::debug:    return "DEBUG";
        case spdlog::level::info:     return "INFO";
        case spdlog::level::warn:     return "WARN";
        case spdlog::level::err:      return "ERROR";
        case spdlog::level::critical: return "CRITICAL";
        default:                      return "UNKNOWN";
    }
}
