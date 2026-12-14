#ifndef SINK_LOGGER_GROUP_FTXUI_H
#define SINK_LOGGER_GROUP_FTXUI_H

#include "SinkLoggerFTXUI.h"
#include <memory>
#include <vector>

class SinkLoggerGroupFTXUI
{
public:
    SinkLoggerGroupFTXUI();
    ~SinkLoggerGroupFTXUI() = default;

    ftxui::Element Render();

    std::vector<ftxui::Elements> outputStrings;
    std::vector<ftxui::Element>  outputBlocks;

    std::shared_ptr<SinkLoggerFTXUI> addSink(std::string name);
    std::shared_ptr<SinkLoggerFTXUI> getSink(int index);
    void linkToSink(std::shared_ptr<SinkLoggerFTXUI> sink) { Sinks.push_back(std::move(sink)); }

    ftxui::Element getBlock(int num);

private:
    std::vector<std::shared_ptr<SinkLoggerFTXUI>> Sinks;
};

#endif // SINK_LOGGER_GROUP_FTXUI_H
