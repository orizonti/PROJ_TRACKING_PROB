#include "SinkLoggerGroupFTXUI.h"
#include <ftxui/dom/elements.hpp>
#include <QDebug>
#include "SinkLoggerFTXUI.h"

SinkLoggerGroupFTXUI::SinkLoggerGroupFTXUI()
{
}

ftxui::Element SinkLoggerGroupFTXUI::Render()
{
    std::vector<ftxui::Elements> gridRows;

    for (int i = 0; i < Sinks.size(); i++) 
    {
        std::string header = "Device" + std::to_string(i);
        outputStrings[i].clear();
        outputStrings[i].push_back(ftxui::text(header) | ftxui::bold | ftxui::color(ftxui::Color::Cyan));

                     auto logElements = Sinks[i]->getLogElements();
                      if (logElements.empty()) break;
        for (auto& elem : logElements) outputStrings[i].push_back(elem);


        outputBlocks[i] = ftxui::vbox(outputStrings[i]) | 
                          ftxui::size(ftxui::WIDTH, ftxui::GREATER_THAN, 60) | 
                          ftxui::border | ftxui::flex;
    }

auto document =  ftxui::gridbox({ { getBlock(0), getBlock(1), getBlock(2), },
                                  { getBlock(3), getBlock(4), getBlock(5), }, });

return document;
}

ftxui::Element SinkLoggerGroupFTXUI::getBlock(int num)
{
    if(num < outputBlocks.size()) return outputBlocks[num];
                                  return ftxui::text("");

}


std::shared_ptr<SinkLoggerFTXUI> SinkLoggerGroupFTXUI::addSink(std::string name = "Device")
{
    Sinks.push_back(std::make_shared<SinkLoggerFTXUI>(name)); 

    outputStrings.push_back(ftxui::Elements());
     outputBlocks.push_back(ftxui::Element());
     qDebug() << "[ SINK LOGGER GROUP ]" << "[ADD SINK]" << Sinks.size() << "[NAME]" << name;

    return Sinks.back();
}

std::shared_ptr<SinkLoggerFTXUI> SinkLoggerGroupFTXUI::getSink(int index)
{
    if (index < 0 || index >= Sinks.size()) { return nullptr; } return Sinks[index];
}
