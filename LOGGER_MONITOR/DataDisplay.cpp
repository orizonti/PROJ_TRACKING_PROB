#include "DataDisplay.h"
#include <ftxui/dom/elements.hpp>
#include <iostream>
#include <string>
using namespace ftxui;
#include <ftxui/dom/table.hpp>      // for Table, TableSelection
#include "ftxui/dom/node.hpp"  // for Render
#include "ftxui/screen/color.hpp"  // for Color, Color::Blue, Color::Cyan, Color::White, ftxui


DataDisplay::DataDisplay()
{
   for(auto& block: Blocks) block = text("BLOCK");

   Colors.push_back(color(Color::Red));
   Colors.push_back(color(Color::Green));
   Colors.push_back(color(Color::Orange1));
   Colors.push_back(color(Color::Blue));
   Colors.push_back(color(Color::Yellow));
   Colors.push_back(color(Color::Magenta));
   Colors.push_back(color(Color::Cyan));
   Colors.push_back(color(Color::White));
   Colors.push_back(color(Color::Magenta));

   Rows.push_back(ftxui::hbox({Blocks[0], Blocks[1], Blocks[2]}) | ftxui::flex);
   Rows.push_back(ftxui::hbox({Blocks[3], Blocks[4], Blocks[5]}) | ftxui::flex);
}

using BlockPorts = std::vector<std::function<void (std::pair<float,float> coord, bool reset)>>;

void DataDisplay::makePorts(int number_block, std::vector<std::pair<float,float>> coords, std::vector<float> values)
{
  float Limit = 20.0;
   NodeCoordAvaragePeriodic<float> NodeAvg{120};
      NodeCoordPassThinning<float> NodeThin{100};
            std::pair<float,float> Output{0,0};
                  NodeCoordGain<float> Gain{1};
        std::vector<PortInput> Ports; 
        //=================================================================================
        RecordsTable.push_back(record_string_group());
        RecordsTable.back().push_back(record_string({text("NAME")})); 
        int number_input = 0;
        for(auto coord: coords)
        {
        number_input++;
        RecordsTable.back().push_back(record_string({text(std::string("PARAM") +std::to_string(number_input) ),text(""),text("")})); 
        }
        //=================================================================================

        //=================================================================================
        //PORT COORD PUSH TO TABLE WIDGET
            number_input = 0;
        for(auto It = RecordsTable.back().begin()+1; It != RecordsTable.back().end(); It++)
        {
            number_input++; auto& Input = *It;
            Ports.push_back([&Input,NodeAvg, NodeThin, Output, number_block, number_input, this] (std::pair<float,float> Coord) mutable 
            {
                  mutex_input.lock(); Coord >> NodeThin  >> Output;
                                      Input[1] = ftxui::text(fmt::format("{:.3f}",Output.first));
                                      Input[2] = ftxui::text(fmt::format("{:.3f}",Output.second)); 
                  mutex_input.unlock(); }); 
        }
        PortsInput[0].push_back(Ports);
        //=================================================================================

        //=================================================================================
        Levels.push_back(std::vector<ftxui::Element>()); LevelsValues.push_back(std::vector<float>());
        Levels.back().resize(values.size(),0);           LevelsValues.back().resize(values.size(),0);

        //PORT VALUE PUSH TO GAUGE WIDGET
        Ports.clear();
        for(auto& Input: LevelsValues.back())
        {
          Ports.push_back([&Input,Limit, NodeAvg,NodeThin, Gain, Output, this] (std::pair<float,float> Coord) mutable 
          {
            mutex_input.lock(); Coord >> NodeThin(20) >> Output; Input = Output.first/Limit; 
            mutex_input.unlock(); 
          });
        }
        PortsInput[1].push_back(Ports);
        //=================================================================================

    qDebug() << "==============================";
    qDebug() << "[ADD PORT GROUP]"<< number_block << PortsInput[0].size() << PortsInput[0][0].size() << "[COORD]";
    qDebug() << "[ADD PORT GROUP]"<< number_block << PortsInput[1].size() << PortsInput[1][0].size() << "[VALUE]";
    //qDebug() << "[RECORDS TABLE ]"<< number_block << RecordsTable.size()  << RecordsTable.back().size();

                   if(GraphMapping[number_block].empty()) return;
        for(auto input: GraphMapping[number_block][0]) PortsInput[0][number_block][input] = linkToGraph(std::pair<float,float>(0,0));
        for(auto input: GraphMapping[number_block][1]) PortsInput[1][number_block][input] = linkToGraph(float(0));

        for(auto input: GraphMapping[number_block][0]) qDebug() << "[LINK BLOCK]" << number_block << "[COORD INPUT]" << input << "[TO GRAPH]";
        for(auto input: GraphMapping[number_block][1]) qDebug() << "[LINK BLOCK]" << number_block << "[VALUE INPUT]" << input << "[TO GRAPH]";
}

void DataDisplay::displayCoords(int num_block, const std::vector<std::pair<float,float>>& coords)
{
                         auto Port = PortsInput[0][num_block].begin(); 
                         auto PortEnd = PortsInput[0][num_block].begin(); 
  for(auto coord: coords) { (*Port)(coord); Port++; if(Port==PortEnd) return; }
}

void DataDisplay::displayValues(int num_block, const std::vector<float>& values) 
{
                         auto Port = PortsInput[1][num_block].begin(); 
                         auto PortEnd = PortsInput[1][num_block].end(); 
  for(auto value: values) { (*Port)({value,0}); Port++; if(Port == PortEnd) return; }
}


using PortInput   = std::function<void (std::pair<float,float> coord)>;
PortInput DataDisplay::linkToGraph(float value)
{
        std::shared_ptr<NodeGraph> Node = std::make_shared<NodeGraph>(100);
        NodesGraph.push_back(Node); 

        PortInput Port = [Node, this] (std::pair<float,float> Coord) mutable 
        { mutex_input.lock(); Coord.first  >> *Node; mutex_input.unlock(); };

        return Port;
}

PortInput DataDisplay::linkToGraph(std::pair<float,float> coord)
{
        std::vector<std::shared_ptr<NodeGraph>> Nodes;

        NodesGraph.push_back(std::make_shared<NodeGraph>(100)); Nodes.push_back(NodesGraph.back());
        NodesGraph.push_back(std::make_shared<NodeGraph>(100)); Nodes.push_back(NodesGraph.back());

        PortInput Port = [Nodes, this] (std::pair<float,float> Coord) mutable 
        { mutex_input.lock(); Coord.first/2  >> *Nodes[0]; Coord.second/2 >> *Nodes[1]; mutex_input.unlock(); };

        return Port;
}


ftxui::Element DataDisplay::OnRender()
{
  if(ModeDisplay == ModesDisplay::ModeData) return RenderData();
  return RenderText();
}


const ftxui::Element& DataDisplay::RenderText()
{
         Page = SinkLogger->Render() | flex;
  return Page;
}


const ftxui::Element& DataDisplay::RenderData()
{
   std::lock_guard<std::mutex> locker(mutex_input);
//
   for(int n = 0; n < 6; n++)
   {
     Tables[n] = Table(RecordsTable[n]);
     Tables[n].SelectRow(1).DecorateCells(color(Color::Orange1));
     Tables[n].SelectRow(2).DecorateCells(color(Color::Orange1));
     Tables[n].SelectRow(3).DecorateCells(color(Color::Orange1));
     Tables[n].SelectAll().Border(LIGHT);
     Tables[n].SelectRow(0).Border(LIGHT);
     Tables[n].SelectRow(0).DecorateCells(color(Color::Blue));
     Tables[n].SelectRow(1).DecorateCells(size(WIDTH, EQUAL, 8));
     auto content = Tables[n].SelectRows(1, -1);
          content.SeparatorVertical(LIGHT);

          
    for(int m = 0; m < Levels[n].size(); m++)
    { Levels[n][m] = hbox(text("Level1"), gauge(LevelsValues[n][m]) | Colors[m], text("0.0")); if(m > Colors.size()) break; }

                                          BlocksLevels[n] = border(vbox(Levels[n])) | flex;
     Blocks[n] = vbox(Tables[n].Render(), BlocksLevels[n]);
   }

   std::vector<ftxui::Element> graphs;
   for(auto node: NodesGraph)
   {
     graphs.push_back(graph(*node.get())   | size(WIDTH, LESS_THAN, 100) | color(Color::RedLight));  
     graphs.back() = border(graphs.back()) | size(WIDTH, LESS_THAN, 100) | flex;
   }
   auto graph_box = vbox(hbox(graphs[0], graphs[1]) | flex ,hbox(graphs[2], graphs[3]) | flex); 

   graph_box = graph_box | size(WIDTH, LESS_THAN, 100) | flex;

   Rows[0] = ftxui::hbox({Blocks[0], Blocks[1], Blocks[2]}) | ftxui::flex;
   Rows[1] = ftxui::hbox({Blocks[3], Blocks[4], Blocks[5]}) | ftxui::flex;
  
   std::vector<ftxui::Element> LabelsDevices;
   LabelsDevices.push_back(border(ftxui::text("DEVICE1") | color(Color::RedLight))    | color(Color::RedLight));
   LabelsDevices.push_back(border(ftxui::text("DEVICE1") | color(Color::GreenLight))  | color(Color::GreenLight));
   LabelsDevices.push_back(border(ftxui::text("DEVICE1") | color(Color::GreenLight))  | color(Color::GreenLight));
   LabelsDevices.push_back(border(ftxui::text("DEVICE1") | color(Color::GreenLight))  | color(Color::GreenLight));
   LabelsDevices.push_back(border(ftxui::text("DEVICE1") | color(Color::RedLight))    | color(Color::RedLight));
   LabelsDevices.push_back(border(ftxui::text("DEVICE1") | color(Color::RedLight))    | color(Color::RedLight));


auto devices_grid =  ftxui::vbox({ LabelsDevices[0], LabelsDevices[1],
                                   LabelsDevices[2], LabelsDevices[3],
                                   LabelsDevices[4], LabelsDevices[5]});
 

       Page = ftxui::hbox(vbox(Rows), graph_box,devices_grid);
     //Page = ftxui::hbox(vbox(Rows), graph_box);
     //Page = ftxui::hbox(vbox(Rows));

   return Page;
}





//InputPort.push_back( [ValuesIt1,Begin1,End1](float value) mutable {std::cout << "[PUT VALUE TO TABLE]" << std::endl; });
//InputPort.push_back( [ValuesIt2,Begin2,End2](float value) mutable {std::cout << "[PUT VALUE TO GAUGE]" << std::endl; });
//InputPort.push_back( [ValuesIt3,Begin3,End3](float value) mutable {std::cout << "[PUT VALUE TO GRAPH]" << std::endl; });

//    lines.clear();
//    blocks.clear();
//    rows.clear();
//
//    for (int i = 0; i < 6; ++i) {
//        lines.push_back(std::vector<ftxui::Element>());
//        lines.back().push_back(ftxui::text("Block " + std::to_string(i + 1)) | ftxui::bold | ftxui::center);
//        lines.back().push_back(ftxui::separator());
//
//        for (int j = 0; j < 4; ++j) {
//            std::string lineText = data_[i][j].name + ": " + formatFloat(data_[i][j].value);
//            lines.back().push_back(ftxui::text(lineText));
//        }
//        lines.back().push_back(hbox( { text("name"), gauge(0.50) | color(ftxui::Color::LightGoldenrod1)}));
//        lines.back().push_back(hbox( { text("name"), gauge(0.70) | color(ftxui::Color::LightYellow3)   }));
//
//        auto block = ftxui::vbox(lines.back()) | ftxui::border | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 20);
//        blocks.push_back(block);
//    }
//

    //rows.push_back(ftxui::vbox({ ftxui::gauge(0.25) | ftxui::color(ftxui::Color::Red),
    //                             ftxui::gauge(0.50) | ftxui::color(ftxui::Color::White),
    //                             ftxui::gauge(0.75) | ftxui::color(ftxui::Color::Blue), }) | ftxui::flex);


//    std::thread thread_graph(
//    [this]() { 
//               while(true) 
//               { //
//
//               for(auto& graph: NodesGraph) graph->shift++;
//               const auto sleep_time = 0.08s;
//               std::this_thread::sleep_for(sleep_time); 
//               }
//            });
//    thread_graph.detach();
