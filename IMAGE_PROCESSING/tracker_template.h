#ifndef TEMPLATE_TRACKER_H
#define TEMPLATE_TRACKER_H

#include "./TRACKER_ROBUST/Tracker.h"
#include "module_image_processing.h"
#include "thread_operation_nodes.h"
#include "register_settings.h"
#include <atomic>

class ImageTrackerTemplate : public ModuleImageProcessing
{
    Q_OBJECT
public:
  explicit ImageTrackerTemplate(QObject* parent = 0): ModuleImageProcessing("[TRACKER TEMPLATE]") 
  { 
    SizeROI = SettingsRegister::GetValue("PROCESSING_ROI1");
    appendParameter(0.010 ,{0.010 ,0.5, 0.5/0.010});
    appendParameter(0.001 ,{0.001 ,1.0, 5.0/0.001});
    appendParameter(0.100 ,{0.100 ,5.0, 5.0/0.100});
    appendParameter(0.100 ,{0.100 ,5.0, 5.0/0.100});
  };

  explicit ImageTrackerTemplate(int width, int height, int size ,QObject* parent = 0): 
           ModuleImageProcessing(width, height, size, "[TRACKER TEMPLATE]") { };
  ~ImageTrackerTemplate() {};

   MeasurePeriodNode FrameMeasureInput;
   MeasurePeriodNode FrameMeasureProcess;
        TrackerFirst NodeTracker;

   bool isTrackHold() override {return  NodeTracker.isTrackHold(); } 
   bool isTrackMiss() override {return !NodeTracker.isTrackHold(); } 

   void setInput(const QPair<float,float>& Coord) override; 
   void resetState() override;

   bool isImageDisplayAvailable() override      { return false; } 

public  slots:
   void SlotSelectObject(std::pair<float,float> PointRelative) override;

private:
   void ProcessInput();

private  slots:
   void slotProcessImage() override;
};
#endif 
