#ifndef ROCKCHIP_NEURAL_INTERFACE
#define ROCKCHIP_NEURAL_INTERFACE

#include <opencv2/opencv.hpp>
#include "rknn_api.h"   //RKNPU2 runtime
#include <thread> 
#include <atomic>
#include <vector>
#include <stdexcept>
#include <condition_variable>
                        

class InterfaceRockchipNeural 
{
  public:
     //InterfaceRockchipNeural() {}
     InterfaceRockchipNeural(std::string model, int number_core): model_path(model), npu_core(number_core)
     { init(); }
    ~InterfaceRockchipNeural(){ rknn_destroy(ctx); rknn_outputs_release(ctx, 6, outputs.data()); }

  static constexpr std::array<rknn_core_mask, 3> core_masks { RKNN_NPU_CORE_0, RKNN_NPU_CORE_1, RKNN_NPU_CORE_2};
  static constexpr std::array<int, 3> strides{8, 16, 32};

  int npu_core = 0;

  std::string TAG_NAME{"[INTERFACE_NPU]"};

  void init();
  void setInput(cv::Mat& image);
  friend InterfaceRockchipNeural& operator>>(cv::Mat& img, InterfaceRockchipNeural& node)
  {if(img.empty()) return node; node.setInput(img); return node; };


  std::string model_path{""};

  std::pair<int,int> SizeInput{640,640};
  std::array<rknn_tensor_attr, 6> output_attrs{};
             rknn_tensor_attr     input_attr;              

  std::array<rknn_output, 6> outputs{};
  rknn_input input; 
  rknn_input_output_num model_io_num;

  private:
  rknn_context ctx;
  void print(std::string Error, int code);
  int Error = 0;
};


struct Detection 
{
    cv::Rect2f box;
    float score = 0.0F;
    int class_id = 0;
};

//struct Detection 
//{
//    std::pair<float,float> Coord;
//    float score = 0.0F;
//      int class_id = 0;
//};

template<typename TYPE_ELEMENT> class RingBuffer;

class DetectorNeural 
{
public:
    DetectorNeural(const std::string& model, float conf_value = 0.02F, float iou_value = 0.30F, int npu_core = 0) : 
      NPU(model, npu_core),
      confidence(conf_value),
      nms_iou(iou_value) 

    {
        thread_process = new std::jthread([this] () { processInput(); });
        thread_process->detach();
    };

    ~DetectorNeural() 
    { 
      {
      std::unique_lock<std::mutex> locker(input_mutex);
      flag_work_available = true; 
      flag_end_process = true; 
      }

      signal_work_available.notify_one();
    };

    std::string TAG_NAME{"[DETECTOR NEURAL]"};
    std::jthread* thread_process = nullptr;

    friend InterfaceRockchipNeural& operator>>(cv::Mat& img, DetectorNeural& node) { node.setInput(img); }

    void operator|(std::shared_ptr<RingBuffer<Detection>> buffer) { buffer_output = buffer;        }

    std::mutex input_mutex;
    std::condition_variable signal_work_available;
                      float flag_work_available = false;
    std::atomic<bool> flag_end_process = false;
    std::atomic<bool> flag_idle_state = true;

    bool isIdle() { return flag_idle_state.load(); } 
    std::shared_ptr<RingBuffer<Detection>> buffer_output = nullptr;

    cv::Mat image_input; 
    
    DetectorNeural(const DetectorNeural&) = delete;
    DetectorNeural& operator=(const DetectorNeural&) = delete;
    InterfaceRockchipNeural NPU;

    void setInput(cv::Mat& image);
    void processInput();
    void stopProcessing() { flag_end_process = true; }

    float confidence;
    float nms_iou;

    std::vector<Detection> detections;
    std::vector<Detection> decode(const std::array<rknn_output, 6>& outputs) const;

    float iou(const cv::Rect2f& left, const cv::Rect2f& right) const;
    float dequantized(const void* buffer, const rknn_tensor_attr& attr, int channel, int y, int x) const;
    float sigmoid(float value) const; 
};


//template<typename TYPE_ELEMENT>
//class RingBuffer 
//{
//private:
//    std::vector<TYPE_ELEMENT> buffer;
//    size_t head {0};  // index of the oldest element
//    size_t tail {0};  // index where the next element will be written
//    size_t count{0};  // current number of stored elements
//    size_t size_buffer;
//    std::mutex lock_buffer;
//
//public:
//    explicit RingBuffer(size_t capacity) : buffer(capacity), size_buffer(capacity) {} 
//
//    RingBuffer(const RingBuffer&) = delete;
//    RingBuffer& operator=(const RingBuffer&) = delete;
//
//    void push(TYPE_ELEMENT value) 
//    {
//        std::lock_guard<std::mutex> locker(lock_buffer);
//
//        buffer[head] = value;
//               head  = (head + 1) % size_buffer;
//
//        if (count == size_buffer) tail = (tail + 1) % buffer.size(); else ++count;
//    }
//
//    TYPE_ELEMENT& pop() 
//    {
//        std::lock_guard<std::mutex> locker(lock_buffer);
//
//        if (empty()) throw std::out_of_range("[RING_BUFFER IS EMPTY]");
//
//        TYPE_ELEMENT& value = buffer[tail];
//                             tail = (tail + 1) % buffer.size(); --count;
//        return value;
//    }
//
//
//    TYPE_ELEMENT& front() const  
//    {
//        if (empty()) throw std::out_of_range("[RING_BUFFER IS EMPTY]");
//
//        return buffer[head];
//    }
//
//    TYPE_ELEMENT& back() 
//    {
//        if (empty()) throw std::out_of_range("[RING_BUFFER IS EMPTY]");
//
//        return buffer[tail];
//    }
//
//    size_t available()const { return count; }
//    size_t capacity() const { return buffer.size(); }
//      bool empty()    const { return count == 0; }
//      bool full()     const { return count == buffer.size(); }
//
//    void clear() 
//    {
//        head = tail = 0;
//        count = 0;
//    }
//
//};


#endif
