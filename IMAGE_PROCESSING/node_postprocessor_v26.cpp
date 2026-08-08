#include "node_postprocessor_v26.h"
#include "interface_rockchip_neural.h"
#include "debug_output_filter.h"

void NodePostprocessor::processOutputs( const std::vector<float*>& raw_outputs, int input_width, 
                                                                               int input_height) 
{

Detections.clear();

FrameMeasureProcess++;

for (int scale_idx = 0; scale_idx < 3; ++scale_idx) 
{

TensorMap<Tensor<float, 4, RowMajor>> box_tensor( raw_outputs[scale_idx * 2], 
                                                  1, 
                                                  BOX_CHANNELS, 
                                                  GRID_SIZES[scale_idx], 
                                                  GRID_SIZES[scale_idx]); 
    
TensorMap<Tensor<float, 4, RowMajor>> class_tensor( raw_outputs[scale_idx * 2 + 1], 
                                                    1, 
                                                    NUM_CLASSES,
                                                    GRID_SIZES[scale_idx], 
                                                    GRID_SIZES[scale_idx] 
                                                    ); 
    
processTensors(box_tensor, class_tensor, strides[scale_idx], input_width, input_height);

FrameMeasureProcess++;
//qDebug() << OutputFilter::Filter(20) << TAG_NAME.c_str() << "[PERIOD PROCESS]" << FrameMeasureProcess.getMilliseconds();
    
}
    
applyNMS(Detections); if(Detections.empty()) return;

this->OutputCoord.first  = (Detections[0].x1 + Detections[0].x2)/2;
this->OutputCoord.second = (Detections[0].y1 + Detections[0].y2)/2;
}


void NodePostprocessor::processTensors( Eigen::TensorRef<TypeTensor> box_tensor,
                                       Eigen::TensorRef<TypeTensor> class_tensor,
                                       float stride, int input_width, int input_height)
{
    //std::cout << "[PROCESS BOX   TENSOR ]" << box_tensor.dimensions() << std::endl;
    //std::cout << "[PROCESS CLASS TENSOR ]" << class_tensor.dimensions() << std::endl;
    //std::cout << "==================================" << std::endl;

    auto box_dims   = box_tensor.dimensions();
    auto class_dims = class_tensor.dimensions();
    
    float max_class_score = 0.0f;
      int max_class_id = 0;
    float class_score  = 0;
    float bx1 = 0;  float by1 = 0; float bx2 = 0;  float by2 = 0;  

    for (int y = 0; y < box_dims[2]; ++y) 
    {
        for (int x = 0; x < box_dims[3]; ++x) 
        {
            
            bx1 = box_tensor(0, 0, y, x) + 0.5;  
            by1 = box_tensor(0, 1, y, x) + 0.5; 
            bx2 = box_tensor(0, 2, y, x) + 0.5;  
            by2 = box_tensor(0, 3, y, x) + 0.5;  max_class_score = 0.0f; 
            
            for (int num_class = 0; num_class < NUM_CLASSES; ++num_class) 
            {
                float class_score = class_tensor(0,num_class, y, x);
                if (class_score > max_class_score) 
                {
                    max_class_score = class_score;
                    max_class_id = num_class;
                }
            }
            
                max_class_score = sigmoid(max_class_score);
            if (max_class_score >= conf_threshold) 
            {
                Detection det;
                det.x1 = clamp( (x - bx1)*stride , 0.0f, static_cast<float>(input_width));
                det.y1 = clamp( (y - by1)*stride , 0.0f, static_cast<float>(input_height));
                det.x2 = clamp( (x + bx2)*stride , 0.0f, static_cast<float>(input_width));
                det.y2 = clamp( (y + by2)*stride , 0.0f, static_cast<float>(input_height));
                det.confidence  = max_class_score;
                det.class_id    = max_class_id;
                det.class_score = max_class_score;
                
                Detections.push_back(det);
                //std::cout << " [FOUND CLASS] " << max_class_id << " " << max_class_score << std::endl;
            }
        }
    }

}

void NodePostprocessor::applyNMS(std::vector<Detection>& detections) 
{
    std::sort(detections.begin(), detections.end(),
              [](const Detection& a, const Detection& b) { return a.confidence > b.confidence; });
    
    std::vector<Detection> final_detections;
    std::vector<bool> suppressed(detections.size(), false);
    
    for (size_t i = 0; i < detections.size(); ++i) 
    {
        if (suppressed[i]) continue;
        
        final_detections.push_back(detections[i]);
        
        for (size_t j = i + 1; j < detections.size(); ++j) 
        {
            if (suppressed[j]) continue;
            
            if (detections[i].class_id == detections[j].class_id) 
            {
                float iou = calculateIOU(detections[i], detections[j]);
                if (iou > iou_threshold) { suppressed[j] = true; }
            }
        }
    }
    Detections = final_detections;
}

float NodePostprocessor::calculateIOU(const Detection& a, const Detection& b) 
{
    float x1 = std::max(a.x1, b.x1);
    float y1 = std::max(a.y1, b.y1);
    float x2 = std::min(a.x2, b.x2);
    float y2 = std::min(a.y2, b.y2);
    
    float intersection = std::max(0.0f, x2 - x1) * std::max(0.0f, y2 - y1);
    float area_a = (a.x2 - a.x1) * (a.y2 - a.y1);
    float area_b = (b.x2 - b.x1) * (b.y2 - b.y1);
    float union_area = area_a + area_b - intersection;
    
    return union_area > 0 ? intersection / union_area : 0.0f;
}

NodePostprocessor& operator>>(InterfaceRockchipNeural& node_src, NodePostprocessor& node_input)
{
  node_input.processOutputs(node_src.getOutput(), node_src.SizeInput.first, node_src.SizeInput.second);
  return node_input;
}

float NodePostprocessor::sigmoid(float x) 
{
float clipped = std::clamp(x, -80.0f, 80.0f);
return 1.0f / (1.0f + std::exp(-clipped));
};

float NodePostprocessor::clamp(float value, float min_val, float max_val) 
{ return std::max(min_val, std::min(max_val, value)); };
