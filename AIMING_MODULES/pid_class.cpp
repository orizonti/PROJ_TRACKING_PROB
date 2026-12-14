#include "pid_class.h"

#define TAG "[PID_CONTROL]" 


void PIDClass::reset()
{
	  this->SummInput     = QPair<float,float>(0, 0);
    this->OutputCoord   = QPair<float,float>(0, 0);
    this->LastCoord     = QPair<float,float>(0, 0);
    this->CoordInput    = QPair<float,float>(0, 0);
	  this->VelocityInput = QPair<float,float>(0, 0);

  GainList[0] = MinList[0]; 
  GainList[1] = MinList[1];
  GainList[2] = MinList[2];
  GainList[3] = MinList[3];
  GainList[4] = MinList[4];
}

void PIDClass::setGainList(float gain1, float gain2, float gain3, float gain4,float gain5)
{
  GainList[0] = gain1; MinList[0] = gain1; 
  GainList[1] = gain2; MinList[1] = gain2;
  GainList[2] = gain3; MinList[2] = gain3; 
  GainList[3] = gain4; MinList[3] = gain4; 
  GainList[4] = gain5; MinList[4] = gain5; 
}

void PIDClass::setMaxList(float gain1, float gain2, float gain3, float gain4,float gain5)
{
  MaxList[0] = gain1; 
  MaxList[1] = gain2;
  MaxList[2] = gain3; 
  MaxList[3] = gain4; 
  MaxList[4] = gain5; 
}

void PIDClass::setIncList(float gain1, float gain2, float gain3, float gain4,float gain5)
{
  IncrementList[0] = gain1; 
  IncrementList[1] = gain2;
  IncrementList[2] = gain3; 
  IncrementList[3] = gain4; 
  IncrementList[4] = gain5; 
}

void PIDClass::increment()
{
  GainList[0] += IncrementList[0]; GainList[0] = std::clamp(GainList[0],MinList[0], MaxList[0]); 
  GainList[1] += IncrementList[1]; GainList[1] = std::clamp(GainList[1],MinList[1], MaxList[1]);
  GainList[2] += IncrementList[2]; GainList[2] = std::clamp(GainList[2],MinList[2], MaxList[2]); 
  GainList[3] += IncrementList[3]; GainList[3] = std::clamp(GainList[3],MinList[3], MaxList[3]); 
  GainList[4] += IncrementList[4]; GainList[4] = std::clamp(GainList[4],MinList[4], MaxList[4]); 
}
void PIDClass::decrement()
{
  GainList[0] -= IncrementList[0]; GainList[0] = std::clamp(GainList[0],MinList[0], MaxList[0]); 
  GainList[1] -= IncrementList[1]; GainList[1] = std::clamp(GainList[1],MinList[1], MaxList[1]);
  GainList[2] -= IncrementList[2]; GainList[2] = std::clamp(GainList[2],MinList[2], MaxList[2]); 
  GainList[3] -= IncrementList[3]; GainList[3] = std::clamp(GainList[3],MinList[3], MaxList[3]); 
  GainList[4] -= IncrementList[4]; GainList[4] = std::clamp(GainList[4],MinList[4], MaxList[4]); 
}

void PIDClass::setGain(float gain, int number)
{
  if(number >= GainList.size()) return;

  MaxList[number] = gain; qDebug() << "[PID SET]" << gain << "[NUMBER]" << number;
  GainList[number] = gain; 
}


void PIDClass::setInput(const QPair<float,float>& Coord)
{

                    MeasurePeriod++;
      PeriodInput = MeasurePeriod.getSeconds();
	if (PeriodInput > PeriodThreshold || PeriodInput == 0) return;

	SummInput.first  = SummInput.first  + Coord.first *PeriodInput;
	SummInput.second = SummInput.second + Coord.second*PeriodInput;

  if(abs(SummInput.first ) > LimitIntegrator) SummInput.first  = SummInputLast.first;
  if(abs(SummInput.second) > LimitIntegrator) SummInput.second = SummInputLast.second;

	VelocityInput.first  = (Coord.first  - LastCoord.first)  / PeriodInput;
	VelocityInput.second = (Coord.second - LastCoord.second) / PeriodInput;

  if(abs(VelocityInput.first ) > LimitVelocity) VelocityInput.first  = VelocityInputLast.first;
  if(abs(VelocityInput.second) > LimitVelocity) VelocityInput.second = VelocityInputLast.second;

	this->OutputCoord.first  =     Coord.first     *GainList[0]*GainList[3] + 
                                 SummInput.first *GainList[1]*GainList[3] + 
                             VelocityInput.first *GainList[2]*GainList[3];

	this->OutputCoord.second  =        Coord.second*GainList[0]*GainList[4] + 
                                 SummInput.second*GainList[1]*GainList[4] + 
                             VelocityInput.second*GainList[2]*GainList[4];
	
	//--------------------------------------------------------->
	this->LastCoord = Coord;
}


void PIDClass::operator=(PIDClass& Copy) 
{
  this->SummInput     = Copy.SummInput;
  this->VelocityInput = Copy.VelocityInput;
  this->LastCoord     = Copy.LastCoord;
  this->OutputCoord   = Copy.OutputCoord;
}


