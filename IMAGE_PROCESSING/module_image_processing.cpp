#include "interface_node_signal_adapter.h"
#include "interface_pass_coord.h"
#include <memory>
#include <opencv2/core.hpp>
#include <opencv2/core/types.hpp>
#include <opencv2/imgproc.hpp>
#include <qnamespace.h>
#include <QThread>
#include "module_image_processing.h"
#include <debug_output_filter.h>
#include "node_detector_track_loss.h"
#include "register_settings.h"

void ModuleImageProcessing::init()
{
RectsObject[0] = cv::Rect(SizeImage.first/2 - SizeROI/2, SizeImage.second/2 - SizeROI/2, SizeROI,SizeROI);
RectsObject[1] = cv::Rect(SizeImage.first/2 - SizeROI/2, SizeImage.second/2 - SizeROI/2, SizeROI,SizeROI);

CoordsObject[COORD_STABLE]  = QPair<float,float>(SizeImage.first/2,SizeImage.first/2); 
CoordsObject[COORD_PROCESS] = QPair<float,float>(SizeImage.first/2,SizeImage.first/2); 

         timerProcessImage.setInterval(SettingsRegister::GetValue("PERIOD3"));
connect(&timerProcessImage   , SIGNAL(timeout()), this, SLOT(slotProcessImage()));

QObject::connect(this,SIGNAL(signalStart()), this, SLOT(SlotStartProcessing()),Qt::QueuedConnection);
QObject::connect(this,SIGNAL(signalStop()) , this, SLOT(SlotStopProcessing()) ,Qt::QueuedConnection);
QObject::connect(this,SIGNAL(signalReset()), this, SLOT(SlotResetProcessing()),Qt::QueuedConnection);
QObject::connect(this,SIGNAL(signalToggleHalt()), this, SLOT(SlotToggleHalt()),Qt::QueuedConnection);

PassCoordClass<float>::PassBlocked = false; 
CoordsTrack.setContinousMode(true);
CoordsTrack.fill({SizeImage.first/2, SizeImage.first/2});

  PortInput.push_back(std::make_shared<PortAdapterParam<ModuleImageProcessing>>());
  PortInput.push_back(std::make_shared<PortAdapterParam<ModuleImageProcessing>>());
  PortInput.push_back(std::make_shared<PortAdapterParam<ModuleImageProcessing>>());

  PortOutput.push_back(std::make_shared<NodeParamSignalAdapter>());
  PortOutput.push_back(std::make_shared<NodeParamSignalAdapter>());
  PortOutput.push_back(std::make_shared<NodeParamSignalAdapter>());

  PortInput[0]->linkAdapter(this,&ModuleImageProcessing::setValue1, nullptr);
  PortInput[1]->linkAdapter(this,&ModuleImageProcessing::setValue2, nullptr);
  PortInput[2]->linkAdapter(this,&ModuleImageProcessing::setValue3, nullptr);

  PortOutputCoord.push_back(std::make_shared<NodeCoordSignalAdapter>());
  PortOutputCoord.push_back(std::make_shared<NodeCoordSignalAdapter>());
  PortOutputCoord.push_back(std::make_shared<NodeCoordSignalAdapter>());
};

ModuleImageProcessing::ModuleImageProcessing(QString name, QObject* parent) : QObject(parent), 
TAG_NAME(QString("[ %1 ] ").arg(name,16).toStdString())
{ init(); };


ModuleImageProcessing::ModuleImageProcessing(int width, int height, int size, QString name, QObject* parent) : 
  QObject(parent), 
  TAG_NAME(QString("[ %1 ] ").arg(name,16).toStdString())
{ SizeROI = size; SizeImage = {width,height}; init(); };

void ModuleImageProcessing::printInfo()
{
qDebug() << TAG_NAME.c_str() << "[ WAIT IMAGE ]" << SizeImage.first << SizeImage.second << "[ ROI ]" << SizeROI;
}

const std::vector<QPair<int,int>>& ModuleImageProcessing::getPoints()  
{

   if(CoordsImage.size() != CoordsObject.size()) CoordsImage.resize((CoordsObject.size()));

   auto Receiver = CoordsImage.begin()+1;
   for(auto& Coord: CoordsObject) { *Receiver = Coord; Receiver++; }

   return CoordsImage;
}

const std::vector<QRect>& ModuleImageProcessing::getRects()  
{
   RectsImage[0].setRect(RectsObject[0].x, 
                         RectsObject[0].y, RectsObject[0].width, 
                                           RectsObject[0].height);
   RectsImage[1].setRect(CoordsObject[0].first-40 , 
                         CoordsObject[0].second-40, 80, 80);
   return RectsImage;
}

const std::string& ModuleImageProcessing::getInfo()  { return INFO; }

    void ModuleImageProcessing::getImageToProcess(cv::Mat& ImageDst) { ImageDst = BufferOutput.pop(); }
cv::Mat& ModuleImageProcessing::getImageToProcess()                  {     return BufferOutput.pop(); }

void ModuleImageProcessing::getImageToDisplay(QImage& ImageDst)
{
  if(!isOutputAvailable) return; isOutputAvailable = false; FrameMeasureProcess++;

     ImageToDisplay = BufferOutput.front().clone();
  if(ImageToDisplay.channels() == 1)
  {            ImageToDisplayGray = QImage(ImageToDisplay.data,ImageToDisplay.cols,ImageToDisplay.rows,QImage::Format_Grayscale8); 
    ImageDst = ImageToDisplayGray.convertToFormat(QImage::Format_RGB888); }

  if(ImageToDisplay.channels() == 3){ ImageDst = QImage(ImageToDisplay.data,ImageToDisplay.cols,ImageToDisplay.rows,QImage::Format_RGB888); }

                                                            FrameMeasureProcess++;

  //qDebug() << TAG_NAME.c_str() << "[GET IMAGE TO DISPLAY]" << FrameMeasureProcess.getMilliseconds();
}

void ModuleImageProcessing::linkToModule(std::shared_ptr<ModuleImageProcessing> Dst)
{
   qDebug() << TAG_NAME.c_str() << "[ LINK TO ]" << Dst->TAG_NAME.c_str();

   auto Src = static_cast<PassCoordClass<float>*>(this);
   *Src | *Dst; Links.push_back(Dst);
}

void ModuleImageProcessing::printLinks()
{
  for(auto Link: Links)
  qDebug() << TAG_NAME.c_str() << "[CONNECTED TO]" << Link->TAG_NAME.c_str();
}

void ModuleImageProcessing::toggleHalt() 
{ 
  isHalted = !isHalted; qDebug() << TAG_NAME.c_str() << "[HALT]" << isHalted;
}

std::shared_ptr<ModuleImageProcessing> operator|(std::shared_ptr<ModuleImageProcessing > Source, std::shared_ptr<ModuleImageProcessing> Dst)
{
  Source->linkToModule(Dst); return Dst; 
}

//=======================================================================================
void ModuleImageProcessing::linkToModule(std::shared_ptr<SourceImageInterface> Source)
{
   if(isLinkedSource()) return; SourceImage = Source; 
}

std::shared_ptr<ModuleImageProcessing> operator|(std::shared_ptr<SourceImageInterface> Source, std::shared_ptr<ModuleImageProcessing> Rec)
{
    if(Rec->getNumberChannelsWait() == 1)
    Rec->linkToModule(Source->getImageSourceChannel(1)); 

    if(Rec->getNumberChannelsWait() == 3)
    Rec->linkToModule(Source->getImageSourceChannel(3)); 

    return Rec;
}
//=======================================================================================


bool ModuleImageProcessing::IsROIValid(cv::Rect& ROI)
{
const int& ImageWidth  = ImageProcessing.cols;
const int& ImageHeight = ImageProcessing.rows;

  if((ROI.x + ROI.width  + 2) > ImageWidth  || 
     (ROI.y + ROI.height + 2) > ImageHeight ||
                                 ROI.x <= 0 || 
                                 ROI.y <= 0) return false;
  return true ;
}

void ModuleImageProcessing::CheckCorrectROI(cv::Rect& ROI)
{
const int ImageWidth  = ImageProcessing.cols;
const int ImageHeight = ImageProcessing.rows;
if(ROI.width  > ImageWidth /2) ROI.width  = ImageWidth /2;
if(ROI.height > ImageHeight/2) ROI.height = ImageHeight/2;

auto OFFSET_X = (ROI.x + ROI.width ) - ImageWidth;  if(OFFSET_X < 0) OFFSET_X = 0;
auto OFFSET_Y = (ROI.y + ROI.height) - ImageHeight; if(OFFSET_Y < 0) OFFSET_Y = 0;

   ROI.x -= OFFSET_X;
   ROI.y -= OFFSET_Y;

if(ROI.x <= 0 ) ROI.x = 1;
if(ROI.y <= 0 ) ROI.y = 1;
//qDebug() << "OUTPUT ROI: " << ROI.x << ROI.y << ROI.width << ROI.height << "IMAGE: " << ImageInput.cols << ImageInput.rows;

}

//==================================================================================

std::pair<float,float> ModuleImageProcessing::getTickPeriod() { return std::pair<float,float>(FrameMeasureInput.TickPeriod, 
                                                                                              FrameMeasureProcess.TickPeriod);};



ModuleImageProcessing& operator>>(const cv::Mat& Image, ModuleImageProcessing& Module)
{
  Module.slotProcessImage(Image);
  return Module;
}

std::shared_ptr<ModuleImageProcessing> operator>>(const cv::Mat& Image, std::shared_ptr<ModuleImageProcessing> Module)
{
  Module->slotProcessImage(Image);
  return Module;
}

void ModuleImageProcessing::setParam (uint16_t CommandID, float    CommandParam) 
{
  qDebug() << TAG_NAME.c_str() << "[SET PARAM]" << CommandID << CommandParam;
  ListParameters[CommandID] = CommandParam;
}

void ModuleImageProcessing::setEnable(bool OnOff, uint16_t Number)
{
  //qDebug() << TAG_NAME.c_str() << "[SET ENABLE]" << OnOff << Number;
  switch(Number)
  {
    case 0: emit signalStop();  break;                                   //FAULT SIGNAL
    case 1: if(OnOff) emit signalStart(); else emit signalStop(); break; //ENABLE SIGNAL
    case 2: emit signalReset(); break;                                   
    case 3: setModeProcessing(ModesProcessing::ModeProcess1); break;                                   
    case 4: setModeProcessing(ModesProcessing::ModeProcess2); break;                                   
    case 5: emit signalToggleHalt(); break;                                   

    //case 5: qDebug() << TAG_NAME.c_str() << "[GOT SIGNAL STEP]"; break;                                   
  }
}


void ModuleImageProcessing::moveToThread(QThread* thread)
{

          QObject::moveToThread(thread);
 timerProcessImage.moveToThread(thread);
   NodeSignalFault.moveToThread(thread);
  NodeSignalEnable.moveToThread(thread);

  for(auto Node: PortInput) Node->moveToThread(thread);
  for(auto Node: PortOutput) Node->moveToThread(thread);

  qDebug() << TAG_NAME.c_str() << "[ MOVE TO THREAD ]" << this->thread();
}

void ModuleImageProcessing::setInput(const QPair<float,float>& Coord)
{
                                            if( BlockInput || isDisabled()) return;   

  std::lock_guard<std::mutex> guard(MutexInput);
  CoordsObject[COORD_AUXIL] = Coord;           if(isTrackHold() && isModuleMaster()) return;

  CoordsObject[COORD_STABLE] = Coord;
  RectsObject[0] = cv::Rect(CoordsObject[COORD_AUXIL].first  - SizeROI/2, 
                            CoordsObject[COORD_AUXIL].second - SizeROI/2 , SizeROI, SizeROI);

  StateProcessing = StatesModule::WorkTrack; SetBlockOutput(false);

  qDebug() << OutputFilter::Filter(15) << TAG_NAME.c_str() << "[SET INPUT]" << Coord.first << Coord.second << "[STATE]" << (int)StateProcessing;
};




void ModuleImageProcessing::resetState() { StateProcessing = StatesModule::Idle; SetBlockOutput(true); }

void ModuleImageProcessing::SlotResetProcessing() 
{ 
    //qDebug() << TAG_NAME.c_str() << "[RESET PROCESSING]"; 

    if(isIdle()) return; 
    for(auto& Link: Links) if(Link->isModuleSlave()) Link->SetStateIdle();

    SlotStopProcessing(); QThread::msleep(20); SlotStartProcessing(); 
}

void ModuleImageProcessing::SlotStartProcessing() 
{ 
   //qDebug() << TAG_NAME.c_str() << "[START PROCESSING]" << "[IDLE]"; 

    StateProcessing = StatesModule::Idle; SetBlockInput(false); //TRACKER WAIT INPUT FROM OTHER SOURCES
  if(ModeProcessing == ModesModule::SlavePassive) return;

  //if(SourceImage) SourceImage->skipFrames();
  if(!timerProcessImage.isActive()) timerProcessImage.start(); 
  SetBlockOutput(true); //BLOCK OUTPUT UNTIL TRACK ESTABLISHED FOR ACTIVE MODULES
}

void ModuleImageProcessing::SlotStopProcessing() 
{ 
    qDebug() << TAG_NAME.c_str() << "[STOP PROCESSING]" << "[DISABLED]"; 

    resetState(); StateProcessing = StatesModule::Disabled; SetBlockInput(true);
    if(timerProcessImage.isActive()) timerProcessImage.stop(); 
}


void ModuleImageProcessing::resetOutput()
{
  for(int n = 0; n < CoordsObject.size(); n++) CoordsObject[n] = QPair<float,float>(0,0);
}

void ModuleImageProcessing::SetStateWork    (){ emit signalStart(); };
void ModuleImageProcessing::SetStateDisabled(){ emit signalStop (); }; 
void ModuleImageProcessing::SetStateIdle  ()  { emit signalReset();}


void RingBuffer<cv::Mat>::push_copy(const cv::Mat& value) 
{
    std::lock_guard<std::mutex> locker(lock_buffer);
    buffer[head] = value.clone();
            head  = (head + 1) % size_buffer;
            last  = (last + 1) % size_buffer;

    if (count == size_buffer) tail = (tail + 1) % buffer.size(); else ++count;
}

void RingBuffer<cv::Mat>::push(const cv::Mat& value) 
{
    std::lock_guard<std::mutex> locker(lock_buffer);
    buffer[head] = value;
           head  = (head + 1) % size_buffer;
           last  = (last + 1) % size_buffer;

    if (count == size_buffer) tail = (tail + 1) % buffer.size(); else ++count;
}

cv::Mat& RingBuffer<cv::Mat>::pop() 
{
    std::lock_guard<std::mutex> locker(lock_buffer);
    //if(empty()) qDebug() << "[ RING BUFFER RETURN EMPTY ]";
    if(empty()) return element_empty;
    
    cv::Mat& element = buffer[tail];
                              tail=(tail+1)%buffer.size(); --count;
      return element;
}

auto RingBuffer<cv::Mat>::try_pop() -> std::expected<std::reference_wrapper<cv::Mat>,bool> 
{
    std::lock_guard<std::mutex> locker(lock_buffer);

    if (empty()) return std::unexpected(false);

    cv::Mat& value = buffer[tail];
                            tail=(tail+1)%buffer.size(); --count;
    return value;
}

auto RingBuffer<cv::Mat>::try_front() -> std::expected<std::reference_wrapper<cv::Mat>, bool>
{
    lock_buffer.lock(); if (empty()) return std::unexpected(false);
                        auto& element = buffer[last]; 
    lock_buffer.unlock();
    return element;
}

auto RingBuffer<cv::Mat>::try_back() -> std::expected<cv::Mat, bool>
{
    lock_buffer.lock(); if (empty()) return std::unexpected(false);
                        auto& element = buffer[tail]; 
    lock_buffer.unlock();
    return element;
}

cv::Mat& RingBuffer<cv::Mat>::front()  
{
    lock_buffer.lock(); auto& element = buffer[last]; lock_buffer.unlock();
    return element;
}

cv::Mat& RingBuffer<cv::Mat>::back() 
{
    lock_buffer.lock(); auto& element = buffer[tail]; lock_buffer.unlock();
    return buffer[tail];
}
