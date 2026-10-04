#include "interface_rockchip_neural.h"
#include <QDebug>
#include <qserialport.h>
#include "storage_ring_buffer.h"


void InterfaceRockchipNeural::init()
{
  std::cout << TAG_NAME.c_str() << " [MODEL] " << model_path.c_str() << std::endl;

  memset(&input_attr  ,0,sizeof(input_attr));

  auto ret = rknn_init(&ctx, (void*)model_path.c_str(), 0, 0, nullptr); 
             rknn_set_core_mask(ctx, core_masks[npu_core]);

       ret = rknn_query(ctx, RKNN_QUERY_IN_OUT_NUM, 
                             &model_io_num , 
                             sizeof(model_io_num)); 

       ret = rknn_query(ctx, RKNN_QUERY_INPUT_ATTR, &input_attr, sizeof(input_attr));


  for (std::size_t index = 0; index < output_attrs.size(); ++index) 
  {
      output_attrs[index].index = static_cast<std::uint32_t>(index);
      rknn_query(ctx, RKNN_QUERY_OUTPUT_ATTR, &output_attrs[index], sizeof(output_attrs[index]));
  }

  memset(&input, 0, sizeof(rknn_input));

          input.index = 0;            
          input.type  = RKNN_TENSOR_UINT8;
          input.size  = 640 * 640 * 3 * sizeof(uint8_t);
          input.buf = nullptr;       
          input.fmt = RKNN_TENSOR_NHWC;


     std::cout << TAG_NAME.c_str() << " [MODEL INPUTS] " << model_io_num.n_input 
                                   << " [OUTPUTS] " << model_io_num.n_output << std::endl;

    for (std::size_t index = 0; index < outputs.size(); ++index) 
    {
        outputs[index].index = static_cast<std::uint32_t>(index);
        outputs[index].want_float = 0;
        outputs[index].is_prealloc = 0;
    }
}


void InterfaceRockchipNeural::setInput(cv::Mat& image)
{
    //std::cout << TAG_NAME.c_str() << " [SET INPUT] " << image.cols << " " 
    //                                                 << image.rows << " " 
    //                                                 << image.channels() << std::endl;
    SizeInput.first  = image.cols;
    SizeInput.second = image.rows;
    input.buf = image.data;       
    Error = rknn_inputs_set(ctx,model_io_num.n_input, &input); if(Error<0){ print("[RKNN_INPUTS]", Error); return ; }
    Error = rknn_run(ctx, nullptr);                            if(Error<0){ print("[RKNN_RUN   ]", Error); return ; }
    Error = rknn_outputs_get(ctx, 6, outputs.data(), nullptr); if(Error<0){ print("[RKNN_OUTPUTS]",Error); return ;}
}

void InterfaceRockchipNeural::print(std::string Error, int code) 
{ std::cout << "[RKNN] [ERROR]" << Error << code << std::endl; }


void DetectorNeural::setInput(cv::Mat& image)
{
  //qDebug() << TAG_NAME.c_str() << "[INPUT]";

  {
  std::lock_guard<std::mutex> locker(input_mutex);
  image_input = image; flag_work_available = true; 
  }
                       signal_work_available.notify_one();

}

void DetectorNeural::processInput()
{
  qDebug() << TAG_NAME.c_str() << "[START PROCESS]";
  while(true)
  {
    std::unique_lock<std::mutex> locker(input_mutex);
      signal_work_available.wait(locker, [this]{ return flag_work_available; });
                                                        flag_work_available = false;

      if(flag_end_process) continue; 
         flag_idle_state = false;
                                          
      NPU.setInput(image_input); detections = decode(NPU.outputs);

         flag_idle_state = true;
      if(detections.empty()) continue;

      //for(auto& Detection: detections)
      //  qDebug() << TAG_NAME.c_str() << "[GOT DETECTION]" << Detection.score << Detection.class_id 
      //                               << "[BOX]" << Detection.box.x << Detection.box.y; 

      try 
      {
      if(buffer_output) buffer_output->push(detections.front()); 
      } 
      catch (...) { qDebug() << TAG_NAME.c_str() << "[RING BUFFER EXCEPTION]"; }

  }
  qDebug() << TAG_NAME.c_str() << "[STOP PROCESS]";
}

float DetectorNeural::sigmoid(float value) const 
{ value = std::clamp(value, -80.0F, 80.0F); return 1.0F / (1.0F + std::exp(-value)); }

std::vector<Detection> DetectorNeural::decode(const std::array<rknn_output, 6>& outputs) const
{
    constexpr std::array<int, 3> strides{8, 16, 32};
    std::vector<Detection> proposals;
    proposals.reserve(256);

    for (std::size_t level = 0; level < strides.size(); ++level) 
    {
        const auto& box_attr   = NPU.output_attrs[level * 2];
        const auto& class_attr = NPU.output_attrs[level * 2 + 1];
        const   int height     = static_cast<int>  (box_attr.dims[2]);
        const   int width      = static_cast<int>  (box_attr.dims[3]);
        const float stride     = static_cast<float>(strides[level]  );

        for (int y = 0; y < height; ++y) 
        {
            for (int x = 0; x < width; ++x) 
            {
                const float score = sigmoid(dequantized( outputs[level * 2 + 1].buf, class_attr, 0, y, x));

                if (score < confidence) { continue; }

                const float left   = dequantized(outputs[level * 2].buf, box_attr, 0, y, x);
                const float top    = dequantized(outputs[level * 2].buf, box_attr, 1, y, x);
                const float right  = dequantized(outputs[level * 2].buf, box_attr, 2, y, x);
                const float bottom = dequantized(outputs[level * 2].buf, box_attr, 3, y, x);
                const float anchor_x = static_cast<float>(x) + 0.5F;
                const float anchor_y = static_cast<float>(y) + 0.5F;
                const float x1 = std::clamp((anchor_x - left  ) * stride, 0.0F, static_cast<float>(NPU.SizeInput.first));
                const float y1 = std::clamp((anchor_y - top   ) * stride, 0.0F, static_cast<float>(NPU.SizeInput.first));
                const float x2 = std::clamp((anchor_x + right ) * stride, 0.0F, static_cast<float>(NPU.SizeInput.first));
                const float y2 = std::clamp((anchor_y + bottom) * stride, 0.0F, static_cast<float>(NPU.SizeInput.first));

                if (x2 > x1 && y2 > y1) { proposals.push_back({cv::Rect2f(x1, y1, x2 - x1, y2 - y1), score, 0}); }
            }
        }
    }

    std::sort(proposals.begin(), proposals.end(), [] (const Detection& left, const Detection& right) 
                                                     { return left.score > right.score; });

    std::vector<Detection> selected;
    selected.reserve(std::min<std::size_t>(100, proposals.size()));
    for (const Detection& proposal : proposals) 
    {
        bool suppressed = false;
        for (const Detection& existing : selected) 
        {
            if (iou(proposal.box, existing.box) > nms_iou) { suppressed = true; break; }
        }

        if (!suppressed) { selected.push_back(proposal); if (selected.size() == 100) { break; } }
    }
    return selected;
}


float DetectorNeural::iou(const cv::Rect2f& left, const cv::Rect2f& right) const
{
    const float x1 = std::max(left.x, right.x);
    const float y1 = std::max(left.y, right.y);
    const float x2 = std::min(left.x + left.width, right.x + right.width);
    const float y2 = std::min(left.y + left.height, right.y + right.height);
    const float intersection = std::max(0.0F, x2 - x1) * std::max(0.0F, y2 - y1);
    const float total = left.area() + right.area() - intersection;
    return total > 0.0F ? intersection / total : 0.0F;
}


float DetectorNeural::dequantized(const void* buffer, const rknn_tensor_attr& attr, int channel, int y, int x) const
{
    const int height = static_cast<int>(attr.dims[2]);
    const int  width = static_cast<int>(attr.dims[3]);
    const std::size_t index = (static_cast<std::size_t>(channel) * height + y) * width + x;

    const auto raw = static_cast<const std::int8_t*>(buffer)[index];
    return (static_cast<int>(raw) - attr.zp) * attr.scale;
}


//    if (bgr_640.empty() || bgr_640.type() != CV_8UC3 || bgr_640.cols != kInputSize || bgr_640.rows != kInputSize) 
//    {
//        throw std::runtime_error("DetectorNeural::infer expects a 640x640 CV_8UC3 frame");
//    }
