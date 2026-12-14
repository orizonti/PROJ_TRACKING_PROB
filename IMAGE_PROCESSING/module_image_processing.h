#ifndef IMAGE_PROC_NODE_H
#define IMAGE_PROC_NODE_H


#include "interface_pass_coord.h"
#include "interface_image_source.h"
#include "interface_image_source.h"
#include <debug_output_filter.h>
#include "interface_node_signal_adapter.h"
#include "register_settings.h"
#include "thread_operation_nodes.h"

#include "device_generic_interface.h"
#include "device_generic_setting.h"

class NodeRectToCoord: public PassCoordClass<float>
{
  public:
    friend PassCoordClass<float>& operator>>(cv::Rect& rect, NodeRectToCoord& Node)
    {
      Node.OutputCoord.first  = rect.x + rect.width/2;
      Node.OutputCoord.second = rect.y + rect.height/2;
      return Node;
    }
    static std::pair<float,float> Convert(cv::Rect& rect)
    {
      return std::make_pair(rect.x + rect.width/2, rect.y + rect.height/2);
    }

};


#include "storage_ring_buffer.h"
#include <expected>
template<>
class RingBuffer<cv::Mat> 
{
private:
    std::vector<cv::Mat> buffer;
    size_t head {0};  // index of the oldest element
    size_t tail {0};  // index where the next element will be written
    size_t count{0};  // current number of stored elements
    size_t size_buffer;
    std::mutex lock_buffer;
       int last{-1};

public:
    explicit RingBuffer(size_t capacity) : buffer(capacity), size_buffer(capacity) {} 

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;
    cv::Mat element_empty;

    void push_copy(const cv::Mat& value);
    void push(const cv::Mat& value); 
    cv::Mat& pop();
    auto try_pop() -> std::expected<std::reference_wrapper<cv::Mat>,bool>;
    auto try_front() -> std::expected<std::reference_wrapper<cv::Mat>, bool>;
    auto try_back() -> std::expected<cv::Mat, bool>;
    cv::Mat& front();  
    cv::Mat& back(); 


    size_t available()const { return count; }
    size_t capacity() const { return buffer.size(); }
      bool empty()    const { return count == 0; }
      bool full()     const { return count == buffer.size(); }

    void clear() 
    {
        head = tail = 0;
        count = 0;
    }

};


class ModuleImageProcessing : public QObject, 
                              public SourceImageInterface, 
                              public SourceImageDisplayInterface, 
                              public PassCoordClass<float>,
                              public DeviceGenericHandleControl,
                              public DeviceGenericSetting
{

Q_OBJECT
public:
          enum class ModesModule  { Master = 0, SlaveActive = 1, SlavePassive = 2};
          enum class ModesProcessing  {ModeProcess1 = 0, ModeProcess2 = 1, ModeProcess3 = 2};
          enum class StatesModule { Disabled = 0, Idle = 1, WorkTrack = 2, WaitJump = 3};


          std::atomic<bool> BlockInput{false};

ModuleImageProcessing(QString name = "TRACKER", QObject* parent = 0); 
ModuleImageProcessing(int width, int height, int size,QString name = "TRACKER" , QObject* parent = 0); 

~ModuleImageProcessing() { } 

    //==================================================
                   QTimer timerProcessImage;

    virtual void printInfo();
    void init();

    RingBuffer<cv::Mat> BufferInput {20};
    RingBuffer<cv::Mat> BufferOutput{20};

    public slots:
    virtual void slotProcessImage(const cv::Mat& Image) {};
    virtual void slotProcessImage() = 0;
    friend ModuleImageProcessing& operator>>(const cv::Mat& Image, ModuleImageProcessing& Module);
    friend std::shared_ptr<ModuleImageProcessing> operator>>(const cv::Mat& Image, std::shared_ptr<ModuleImageProcessing> Module);
    
    public:
    ModesProcessing ModeProcessingState = ModesProcessing::ModeProcess1;
    void setModeProcessing(ModesProcessing Mode) { ModeProcessingState = Mode; 
                                                   qDebug() << TAG_NAME.c_str() << "[MODE]" << (int)Mode; }

    NodeCoordPassNop<float> NopNode;
    PassCoordClass<float>& operator>>(PassCoordClass<float>& Receiver) override 
    { 
    if(PassCoordClass<float>::PassBlocked) return NopNode; 
              ListCoord[0] >> Receiver; return Receiver; }

    MeasurePeriodNode FrameMeasureInput;
    MeasurePeriodNode FrameMeasureProcess;
    void moveToThread(QThread* thread);
    //==================================================
    //
    //SourceImageInterface
    virtual void skipFrames() override {};

    cv::Mat& getImageToProcess()                  override;
        void getImageToProcess(cv::Mat& ImageDst) override;
    std::pair<int,int> getSizeImage()             override { return std::make_pair(ImageProcessing.cols, 
                                                                                   ImageProcessing.rows); }
    //===================================================
    //SourceImageDisplayInterface
        bool isSourceActive() override { return isEnabled(0); }
        void getImageToDisplay(QImage& ImageDst)   override;
        bool isTrackAvailable() override { return true; }

               NodeCoordStorage<float>* getTrack() override { return &CoordsTrack; };  
    const std::vector<QPair<int,int>>& getPoints() override;  
    const std::vector<QRect>&           getRects() override;  
    const std::string&                   getInfo() override;  
                                 QString getName() override { return "[PROCESSING NODE]"; };
            std::pair<float,float> getTickPeriod() override ;
    //===================================================
                      std::shared_ptr<SourceImageInterface  > SourceImage    = nullptr;
    
    void linkToModule(std::shared_ptr<SourceImageInterface > ImageSource);
    void linkToModule(std::shared_ptr<ModuleImageProcessing> ImageSource);
    void printLinks();

    friend std::shared_ptr<ModuleImageProcessing> operator|(std::shared_ptr<SourceImageInterface > Source, 
                                                            std::shared_ptr<ModuleImageProcessing> Rec);

    friend std::shared_ptr<ModuleImageProcessing> operator|(std::shared_ptr<ModuleImageProcessing> Source, 
                                                            std::shared_ptr<ModuleImageProcessing> Dst);

    bool isLinkedSource() { return SourceImage != nullptr;}

    std::vector<std::shared_ptr<ModuleImageProcessing>> Links;
    //===================================================================================
                          void setInput(const QPair<float,float>& Coord) override;
    const QPair<float,float>& getOutput()           override  { return ListCoord[COORD_STABLE]; }
    
    void SetSlaveMode(ModesModule Mode)   { ModeProcessing  = Mode; StateProcessing = StatesModule::Idle; }

    void SetStateWork    ();
    void SetStateReset    ();
    void SetStateDisabled(); 

    void SetBlockOutput(bool OnOff) { this->PassBlocked = OnOff; } ;
    void SetBlockInput (bool OnOff) 
    { 
      qDebug() << TAG_NAME.c_str() << "[BLOCK INPUT]" << OnOff;
      this->BlockInput  = OnOff; 
    } ;

    void SetBlockInput (bool OnOff, int Delay) 
    { 
      qDebug() << TAG_NAME.c_str() << "[BLOCK INPUT]" << OnOff << "[DELAY]" << Delay;
                                        BlockInput = true;
      QTimer::singleShot(Delay,[this](){BlockInput = false; });
    } ;


    void activateTracking() { StateProcessing = StatesModule::WorkTrack; SetBlockOutput(false);};

    bool isDisabled()  { return StateProcessing == StatesModule::Disabled; } 
    bool isIdle()      { return StateProcessing == StatesModule::Idle;     } 
    virtual bool isTrackMiss() { return StateProcessing != StatesModule::WorkTrack;}
    virtual bool isTrackHold() { return StateProcessing == StatesModule::WorkTrack;}

    bool isModuleMaster()  { return ModeProcessing == ModesModule::Master;      };
    bool isModuleSlave()   { return ModeProcessing == ModesModule::SlaveActive; };
    bool isModulePassive() { return ModeProcessing == ModesModule::SlavePassive;};
    //===================================================================================
    virtual void resetState();
    public slots:
            void SlotSetInput(const QPair<float,float>& Coord) { setInput(Coord); };

            void SlotSetJumpMode(){ resetState(); StateProcessing = StatesModule::WaitJump; }
            void SlotResetState() { resetState(); }
    virtual void SlotResetProcessing();
    virtual void SlotStopProcessing ();
    virtual void SlotStartProcessing();

    virtual void SlotSelectObject(std::pair<float,float> PointRelative) {};

    virtual int getNumberChannelsWait() { return 1; };
    //===================================================================================
    public:
    void resetOutput();
    virtual void setToNull() {};

            void SetPeriodProcess(int period) { timerProcessImage.setInterval(period); };
    virtual void SetThreshold(float Value)    { ListParam[0] = Value/100; } ;
    //===================================================
    //DeviceGenericHandleControl
	  void setParam (uint16_t CommandID, float    CommandParam) override;
	  void setValue (float Value) override { SetThreshold(Value); };
	  void setEnable(bool OnOff, uint16_t Number = 0) override;
    bool isEnabled(int channel)  override { return !isDisabled(); } 
    bool isActive() override { return true; } 

    NodeSignalAdapter NodeSignalEnable{this,0};
    NodeSignalAdapter NodeSignalReset {this,1};
    NodeSignalAdapter NodeSignalJump  {this,4};

    std::vector<std::shared_ptr<PortAdapterParam<ModuleImageProcessing>>> PortInput;
    std::vector<std::shared_ptr<NodeParamSignalAdapter                 >> PortOutput;
    std::vector<std::shared_ptr<NodeCoordSignalAdapter                 >> PortOutputCoord;

    NodeValueThinning<float> ThinningValue;
    NodeCoordPassThinning<float> ThinningCoord;

    virtual void setValue1(float Value){ qDebug() << TAG_NAME.c_str() << "[SET VALUE]" << Value; };
    virtual void setValue2(float Value){ qDebug() << TAG_NAME.c_str() << "[SET VALUE]" << Value; };
    virtual void setValue3(float Value){ qDebug() << TAG_NAME.c_str() << "[SET VALUE]" << Value; };

    virtual void setInput1(const QPair<float,float>& Coord){ ListCoord[10] = Coord; };
    virtual void setInput2(const QPair<float,float>& Coord){ ListCoord[9] = Coord; };
    virtual void setInput3(const QPair<float,float>& Coord){ ListCoord[8] = Coord; };
    //===================================================
    protected:
    std::mutex MutexInput;

    std::atomic<bool> isOutputAvailable = false;

    cv::Mat  ImageTemp1;
    cv::Mat  ImageTemp2;
    cv::Mat  ImageTemp3;
    cv::Mat  ImageProcessing;
    cv::Mat  ImageProcessingROI;
    cv::Mat  ImageProcessingROI2;
    cv::Mat  ImageProcessingROIBinary;
    cv::Mat  ImageToDisplay;
     QImage  ImageToDisplayGray;

    //==================================================
            bool IsROIValid(cv::Rect& ROI);
            void CheckCorrectROI(cv::Rect& ROI);
    //===================================================
    public:
    //PROCESSING DATA

  enum RECORDS_TEMP  { TEMP0 = 10, TEMP1 = 9, TEMP2 = 8, TEMP3 = 7};

  enum IMAGE_FEATURES { SUM=0, SUM_X=1, SUM_Y=2, WIDTH_X=3, WIDTH_Y=4 }; 
  enum RECORDS_RECT{ RECT_STABLE=0 , RECT_PROCESS=1 , RECT_SUB=2}; 
  enum RECORDS_COORD  { COORD_STABLE=0, COORD_PROCESS=1, COORD_AUXIL=2, COORD_ROI=3, COORD_FILTER=4, COORD_DIFF=5, 
                        SIZE_IMAGE= 6, CENTER_IMAGE=7}; 

  enum RECORDS_PARAM { PERIOD_INPUT = 0, PERIOD_PROCESS = 1, PERIOD_SENSOR = 2,
                       FREQ_INPUT = 3, FREQ_PROCESS = 4, FREQ_SENSOR = 5, PERIOD_RATIO = 6, 
                       GAIN0 = 7 , GAIN1 = 8 , GAIN2 = 9 , 
                       GAIN3 = 10, GAIN4 = 11, GAIN5 = 12,
                       GAIN6 = 13, GAIN7 = 14 };

  enum RECORDS_PROC  { ERROR0 = 0, ERROR1 = 1, PERIOD_DELAY = 2};

             //================================================
                                int SizeROI  = SettingsRegister::GetValue("PROCESSING_ROI1");

                 QPair<float,float> SizeImage{SettingsRegister::GetPair("CAMERA_SIZE_ACTIVE")};
                 QPair<float,float> CenterImage{SizeImage.first/2,SizeImage.second/2};

            NodeCoordStorage<float> CoordsTrack{60};

                        cv::Rect RectCurrent;
             std::vector<cv::Rect > RectsObject  {2};
             std::vector<cv::Point> PointsProcess{2};

               StatesModule StateProcessing { StatesModule::Disabled }; 
                ModesModule ModeProcessing  { ModesModule::Master    }; 

//    std::vector<std::tuple<float,float,int>> ListRanges{{0.01,1.0,100}};
//    void appendParameter(float Value, std::tuple<float,float,int> Range)
//    { ListParam.push_back(Value); 
//      ListRanges.push_back(Range); }
//    std::vector<float> getListParam() { return ListParam ; }
//    std::vector<std::tuple<float,float,int>> getListRanges() { return ListRanges; } 
    //=======================================================================================
    public:
    //DISPLAY DATA
    std::string TAG_NAME = "[ TRACKER ]";
    std::string INFO     = "[ NO DATA ]";
    std::vector<QPair<int,int>> CoordsImage{100};
    std::vector<QRect>          RectsImage {2};
    std::vector<double>         ValuesImage{0,0,0,0,0,0,0,0,0,0,0};
    //=======================================================================================
    signals:
    void signalStart();
    void signalStop();
    void signalReset();
    void signalJump();
};


template<typename T> 
cv::Rect& operator*(T Scale, cv::Rect& rect)
{
return rect*Scale;
}

template<typename T> 
cv::Rect& operator*(cv::Rect& rect, T Scale)
{
	rect.x -= (rect.width*Scale - rect.width)/2;
	rect.y -= (rect.height*Scale - rect.height)/2;
	rect.width *= Scale;
	rect.height *= Scale;
	return rect;
}

#endif 

