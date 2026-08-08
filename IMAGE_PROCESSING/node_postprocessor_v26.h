#ifndef POST_PROCESSOR_V26
#define POST_PROCESSOR_V26

#include <unsupported/Eigen/CXX11/Tensor>
#include <Eigen/Eigen>
#include <Eigen/Core>
#include "interface_pass_coord.h"
#include "module_period_measure.h"

class InterfaceRockchipNeural;

using Eigen::Tensor;
using Eigen::TensorMap;
using Eigen::RowMajor;

struct Detection 
{
    float x1, y1, x2, y2;  
    float confidence ;      
      int class_id   ;          
    float class_score;     
};

class NodePostprocessor : public PassCoordClass<float>
{
  using TypeTensor = const Eigen::Tensor<float, 4, Eigen::RowMajor>;
private:
    static constexpr int NUM_OUTPUTS = 6;  
    static constexpr int NUM_CLASSES = 1;
    static constexpr std::array<int,3> GRID_SIZES = {80,40,20};
    static constexpr int BOX_CHANNELS = 4;
    std::string TAG_NAME{"[POSTPROCESSOR]"};
    
    std::array<float, 3> strides = {8.0f, 16.0f, 32.0f};  // YOLO strides
    float conf_threshold;
    float iou_threshold;
    
    MeasurePeriodNode FrameMeasureProcess;
public:
    NodePostprocessor(float conf_thresh = 0.75f, 
                      float iou_thresh = 0.35f) : conf_threshold(conf_thresh), 
                                                  iou_threshold(iou_thresh) {}
    
  void processOutputs( const std::vector<float*>& raw_outputs, int input_width, int input_height);
friend NodePostprocessor& operator>>(InterfaceRockchipNeural& node_src, NodePostprocessor& node_input);

std::vector<Detection> Detections;

bool isDetectionsAvailable() { return !Detections.empty(); }

private:

void processTensors ( Eigen::TensorRef<TypeTensor> box_tensor,
                      Eigen::TensorRef<TypeTensor> class_tensor,
                      float stride, int input_width, int input_height);
    
 void applyNMS(std::vector<Detection>& detections);

float calculateIOU(const Detection& a, const Detection& b) ;
float sigmoid(float x) ;
float clamp  (float value, float min_val, float max_val);
};

#endif
