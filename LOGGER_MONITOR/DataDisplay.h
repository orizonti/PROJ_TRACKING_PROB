#ifndef DATA_DISPLAY_H
#define DATA_DISPLAY_H

#include <string>
#include <vector>
#include <cmath>

#include "SinkLoggerGroupFTXUI.h"

#include <ftxui/dom/table.hpp>      // for Table, TableSelection
#include "ftxui/dom/node.hpp"  // for Render
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include "ftxui/component/component_base.hpp"  // for ComponentBase

#include <fmt/format.h>
#include <functional>
#include "thread_operation_nodes.h"


class NodeGraph : public PassValueClass<float>

{
 public:
  NodeGraph(int width_graph): CoordStorage{width_graph} { width = width_graph; }

  std::vector<int>& operator()(int width, int height) 
  {
    height_level = height;
    return CoordStorage.getValuesRounded();
  }

  float height_level = 50;
  float height_scale = 1;
    int width = 100;

  NodeDequeValueStorage<float> CoordStorage;
          NodeValueGain<float> Gain{1};

  void setValue(float Value) 
  { 
    //qDebug() << "[NODE GRAPH SET VALUE]" << Value << CoordStorage.getValuesRounded().size();
                  height_scale = height_level/Value; if(height_scale > 1) height_scale = 1; 
    Value >> Gain(height_scale) >> CoordStorage;
  }
};
 
using namespace std::chrono_literals;

class DataDisplay : public ftxui::ComponentBase 
{
private:
    std::mutex mutex_input;


          using record_string = std::vector<ftxui::Element>;
    using record_string_group = std::vector<record_string>;

                              ftxui::Element Page; //WHOLE INTERFACE
                 std::vector<ftxui::Element> Rows; //ROWS OF BLOCKS
                 std::vector<ftxui::Element> Blocks{6}; 
                 std::vector<ftxui::Table  > Tables{6}; //TABLES ELEMENTS IN BLOCKS
                 std::vector<ftxui::Element> BlocksLevels{6}; 
    std::vector<std::vector<ftxui::Element>> Levels;    //LEVELS ELEMENTS IN BLOCKS

             std::vector<std::vector<float>> LevelsValues; //VALUES OF EACH LEVELS
            std::vector<record_string_group> RecordsTable; //ROWS OF EACH TABLE

     std::vector<std::shared_ptr<NodeGraph>> NodesGraph;

     std::vector<std::vector<std::vector<int>>> GraphMapping 
     {
      {            },
      { {0, 1} ,{} },
      {            },
      {            },
      {            },
      {            },
     };
    //=============================================================================================
    using PortInput   = std::function<void (std::pair<float,float> coord)>;

          using PortsGroup = std::vector<std::vector<PortInput>>; 
    std::vector<PortsGroup> PortsInput{2};

            std::vector<ftxui::Decorator> Colors;
    std::vector<std::vector<std::string>> Names
    { {"Param1", "Coord2", "Coord3", "Coord4", "Value1", "Value2", "Value3", "Value4"},
      {"Param1", "Coord2", "Coord3", "Coord4", "Value1", "Value2", "Value3", "Value4"},
      {"Param1", "Coord2", "Coord3", "Coord4", "Value1", "Value2", "Value3", "Value4"},
      {"Param1", "Coord2", "Coord3", "Coord4", "Value1", "Value2", "Value3", "Value4"},
      {"Param1", "Coord2", "Coord3", "Coord4", "Value1", "Value2", "Value3", "Value4"},
      {"Param1", "Coord2", "Coord3", "Coord4", "Value1", "Value2", "Value3", "Value4"}, };

   ftxui::ButtonOption Style() 
   {

     auto option = ftxui::ButtonOption::Animated();
     option.transform = [](const ftxui::EntryState& s) 
     {
         auto element = ftxui::text(s.label); if (s.focused) { element |= ftxui::bold; }
       return element | ftxui::center | ftxui::borderEmpty;
     };
     return option;
   }

   enum class ModesDisplay { ModeData = 0, ModeText = 1}; 
   ModesDisplay ModeDisplay{ModesDisplay::ModeData}; 
   ftxui::Component ButtonMode = ftxui::Button("MODE", [this] { toggleMode(); }, Style());

   void toggleMode()
   {
         if(ModeDisplay == ModesDisplay::ModeData) 
            ModeDisplay = ModesDisplay::ModeText; 
         else
            ModeDisplay = ModesDisplay::ModeData; 
   }

   bool OnEvent(ftxui::Event event) override 
   { 
    if(event == ftxui::Event::F1) { toggleMode(); return true; }
    return false; 
   }

public:
    DataDisplay();

    std::shared_ptr<SinkLoggerGroupFTXUI> SinkLogger = std::make_shared<SinkLoggerGroupFTXUI>();
    void displayCoords(int numBlock, const std::vector<std::pair<float,float>>& coords);
    void displayValues(int numBlock, const std::vector<float>& values);


  //virtual Element OnRender();
           ftxui::Element OnRender() override;
    const ftxui::Element& RenderData();
    const ftxui::Element& RenderText();
    ftxui::Component getRenderer();

    void makePorts(int number_block, std::vector<std::pair<float,float>> coords, std::vector<float> values);
    PortInput linkToGraph(float value);
    PortInput linkToGraph(std::pair<float,float> coord);
};

#endif // DATA_DISPLAY_H
