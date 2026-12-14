#ifndef AIMING_RANGER_CLASS_H
#define AIMING_RANGER_CLASS_H
#include "interface_pass_coord.h"

class RangerProcessor: public PassCoordClass<float>
{
  public:

	void setInput(const QPair<float,float>& Coord) override
	{
    H_IMAGE  = Coord.first;
    H_OBJECT = Coord.second;

    LengthAim = LengthFocus*H_OBJECT/H_IMAGE;
    this->OutputCoord.first  = LengthAim;
    this->OutputCoord.second = LengthAim;
	}
  float LengthBase  = 125; //ALL VALUES IN METERS
  float LengthFocus = 125;
  float LengthAim   = 125;
  float H_IMAGE  = 20*2.9*10E-6; //PIX*PIX_SIZE_MKM 
  float H_OBJECT = 0.2;   

  void setInputCalibration(const QPair<float,float>& Coord)
  {
    H_IMAGE  = Coord.first;
    H_OBJECT = Coord.second;
    LengthFocus = LengthBase*H_IMAGE*H_OBJECT/std::pow((H_IMAGE+H_OBJECT),2);
  }
};


#endif
