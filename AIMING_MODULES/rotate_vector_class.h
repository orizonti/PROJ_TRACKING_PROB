#ifndef ROTATE_VECTOR_CLASS_H
#define ROTATE_VECTOR_CLASS_H
#include <QDebug>
#include <Eigen/Eigen>
#include <Eigen/Dense>
#include <Eigen/src/Core/Matrix.h>
#include <Eigen/src/Core/Matrix.h>
#include <interface_pass_coord.h>
#include <initializer_list>
#include <QFile>
#include "interface_pass_coord.h"
#include <iomanip>
#include <QTextStream>
#include <iostream>

//SIMPLE VECTOR ROTATION, CLASS IS NOT USED IN PROGRAM NOW, RAPLACED BY RotateVectorContainer
enum RotateAxisEnum { X_AXIS = 0, Y_AXIS= 1 , Z_AXIS = 2};

template<typename T = float>
class RotateVectorClass : public PassCoordClass<T>
{
public:
	RotateVectorClass(const RotateVectorClass& RotateObject);
    RotateVectorClass(std::initializer_list<std::pair<RotateAxisEnum,float>> RotationList) ;
	RotateVectorClass() 
	{
		RotateMatrix << 1, 0, 0,
					          0, 1, 0,
				            0, 0, 1;

		RotateMatrixInverse = RotateMatrix.inverse().eval();

		RotateMatrixPlane = RotateMatrix({0,1},{0,1});
		RotateMatrixPlaneInverse = RotateMatrixPlane.inverse().eval();
	};

	void AppendRotateOperation(std::pair<RotateAxisEnum, float> RotateOperation);
	bool isInverse = false;

	using TypeMatrix = Eigen::Matrix<float,3,3>;

	Eigen::Matrix< float, 3, 3 > RotateMatrix;
	Eigen::Matrix< float, 3, 3 > RotateMatrixInverse;

	Eigen::Matrix< float, 2, 2 > RotateMatrixPlane;
	Eigen::Matrix< float, 2, 2 > RotateMatrixPlaneInverse;


	Eigen::Matrix<float, 3, 1> VectorRotated{0,0,0};
	Eigen::Matrix<float, 3, 1> VectorInput  {0,0,0};
	Eigen::Matrix<float, 3, 1> VectorOutput;

    QPair<T,T> CoordInputOffset {0,0};
    QPair<T,T> CoordOutputOffset{0,0};
    
	T SystemScale = 1;

	std::vector<std::pair<RotateAxisEnum, float>> RotateOperations;

    void LoadRotationFromFile(QString Filename);

	void setInput(const QPair<T,T>& Coord) override;
	const QPair<T,T>& getOutput() override ;
  float RestoreZComponent(QPair<float,float> CoordInput);

	void SetScale(T Scale) { SystemScale = Scale;}

	std::string RotationToString(std::vector<std::pair<RotateAxisEnum,float>> Sequence);
	std::string MatrixToString(TypeMatrix matrix);

	RotateVectorClass& Inverse();
	void operator=(RotateVectorClass && Matrix);
	void operator=(const RotateVectorClass & Matrix);

	friend RotateVectorClass operator*(RotateVectorClass  Rotate1,RotateVectorClass  Rotate2);

    static void TestEigen();
};


template<typename T>
RotateVectorClass<T>::RotateVectorClass(const RotateVectorClass<T>& RotateObject)
{
       RotateMatrix = RotateObject.RotateMatrix;

	   VectorRotated = RotateObject.VectorRotated;
	   VectorOutput = RotateObject.VectorOutput;

	   RotateMatrixPlane = RotateObject.RotateMatrixPlane;
	   SystemScale = RotateObject.SystemScale;
}

template<typename T>
void RotateVectorClass<T>::AppendRotateOperation(std::pair<RotateAxisEnum, float> RotateOperation)
{
	Eigen::Matrix< float, 3, 3 > NewOperationMatrix ;
	RotateOperations.push_back(RotateOperation);

	NewOperationMatrix << 1, 0 ,0,
						  0, 1 ,0,
						  0, 0, 1;

	if (RotateOperation.first == X_AXIS)
	{
		NewOperationMatrix(1, 1) = cos(RotateOperation.second*M_PI/180.0);
		NewOperationMatrix(1, 2) = -sin(RotateOperation.second*M_PI/180.0);
		NewOperationMatrix(2, 1) = sin(RotateOperation.second*M_PI/180.0);
		NewOperationMatrix(2, 2) = cos(RotateOperation.second*M_PI/180.0);
	}

	if (RotateOperation.first == Y_AXIS)
	{
		NewOperationMatrix(0, 0) = cos(RotateOperation.second*M_PI / 180.0);
		NewOperationMatrix(2, 0) = sin(RotateOperation.second*M_PI / 180.0);
		NewOperationMatrix(0, 2) = -sin(RotateOperation.second*M_PI / 180.0);
		NewOperationMatrix(2, 2) = cos(RotateOperation.second*M_PI / 180.0);
	}

	if (RotateOperation.first == Z_AXIS)
	{
		NewOperationMatrix(0, 0) = cos(RotateOperation.second*M_PI / 180.0);
		NewOperationMatrix(0, 1) = -sin(RotateOperation.second*M_PI / 180.0);
		NewOperationMatrix(1, 0) = sin(RotateOperation.second*M_PI / 180.0);
		NewOperationMatrix(1, 1) = cos(RotateOperation.second*M_PI / 180.0);
	}

	this->RotateMatrix = NewOperationMatrix*RotateMatrix;

 	 RotateMatrixInverse = RotateMatrix.inverse().eval();
	   RotateMatrixPlane = RotateMatrix({0,1},{0,1});
RotateMatrixPlaneInverse = RotateMatrixPlane.inverse().eval();
}




template<typename T>
RotateVectorClass<T>& RotateVectorClass<T>::Inverse()
{
    auto Coord = CoordInputOffset;
                 CoordInputOffset = CoordOutputOffset;
	CoordOutputOffset = Coord;
	SystemScale = 1/SystemScale;

	auto Matrix = RotateMatrix;
	RotateMatrix = RotateMatrixInverse;
	RotateMatrixInverse = Matrix;

	RotateMatrixPlane        = RotateMatrix({0,1},{0,1});
    RotateMatrixPlaneInverse = RotateMatrixInverse({0,1},{0,1});
	isInverse = !isInverse;

	qDebug() << "[GET INVERSE ROTATION]";
	qDebug() << "===================================================";
	qDebug() << "[SCALE      ]" << SystemScale;
	qDebug() << "[NULL_INPUT ]" << (int)CoordInputOffset.first  << (int)CoordInputOffset.second;
	qDebug() << "[NULL_OUTPUT]" << (int)CoordOutputOffset.first << (int)CoordOutputOffset.second;
	qDebug() << "[MATRIX     ]" << Qt::endl << this->MatrixToString(RotateMatrix).c_str();
	qDebug() << "[MATRIX_INV ]" << Qt::endl << this->MatrixToString(RotateMatrixInverse).c_str();
	qDebug() << "[MATRIX_TEST]" << Qt::endl << this->MatrixToString(RotateMatrixInverse*RotateMatrix).c_str();
	qDebug() << "===================================================";


	return *this;
}

template<typename T>
void RotateVectorClass<T>::setInput(const QPair<T,T>& Coord)
{
  VectorInput(0) = Coord.first  - CoordInputOffset.first;
  VectorInput(1) = Coord.second - CoordInputOffset.second;
  VectorInput(2) = 0;
  if(isInverse) VectorInput(2) = RestoreZComponent(Coord);

  VectorOutput = SystemScale * RotateMatrix * VectorInput;
}

template<typename T>
const QPair<T, T>& RotateVectorClass<T>::getOutput() 
{ 
	PassCoordClass<T>::OutputCoord.first  = this->VectorOutput(0, 0) + CoordOutputOffset.first; 
	PassCoordClass<T>::OutputCoord.second = this->VectorOutput(1, 0) + CoordOutputOffset.second; 

	return PassCoordClass<T>::OutputCoord;
}


template<typename T>
RotateVectorClass<T> operator*(RotateVectorClass<T>  Rotate1, RotateVectorClass<T>  Rotate2)
{
Rotate1.RotateMatrix = Rotate1.RotateMatrix*Rotate2.RotateMatrix;
Rotate1.RotateVector = Rotate1.RotateVector + Rotate2.RotateVector;
return Rotate1;
}

template<typename T>
void RotateVectorClass<T>::operator=(const RotateVectorClass<T> & RotateObject)
{
       RotateMatrix = RotateObject.RotateMatrix;
	   VectorOutput = RotateObject.VectorOutput;
	   RotateMatrixPlane = RotateObject.RotateMatrixPlane;
	   SystemScale = RotateObject.SystemScale;
}

template<typename T>
void RotateVectorClass<T>::operator=(RotateVectorClass<T> && RotateObject)
{
       RotateMatrix = RotateObject.RotateMatrix;
	   VectorOutput = RotateObject.VectorOutput;
	   RotateMatrixPlane = RotateObject.RotateMatrixPlane;
	   SystemScale = RotateObject.SystemScale;
}

template<typename T>
RotateVectorClass<T>::RotateVectorClass(std::initializer_list<std::pair<RotateAxisEnum,float>> RotationList) 
{
	RotateMatrix << 1, 0, 0,
					0, 1, 0,
					0, 0, 1;

	for(auto& Rotation : RotationList) this->AppendRotateOperation(Rotation);

};

template<typename T>
void RotateVectorClass<T>::LoadRotationFromFile(QString Filename)
{

qDebug() << "[ROTATE_VECTOR] [TRY LOAD ROTATION FROM FILE] " << Filename;

                 QFile data(Filename); data.open(QFile::ReadOnly); if(!data.isOpen()) return;
QTextStream in_stream(&data);

RotateOperations.clear();

//=================================================================

QString axis_string;  RotateAxisEnum axis = X_AXIS; float angle_degree = 0;
QString header;

in_stream.readLine(); in_stream >> header;
for(int n = 0; n < 3 ; n++)
{
in_stream >> axis_string; in_stream >> angle_degree;

                          axis = X_AXIS; 
 if(axis_string == "[Y]"){axis = Y_AXIS;}; 
 if(axis_string == "[Z]"){axis = Z_AXIS;}; 
 
 //AppendRotateOperation(std::make_pair(axis,angle_degree));
}
in_stream.skipWhiteSpace(); in_stream.readLine(); 

	 //=====================================
     std::vector<float> ME; ME.resize(9);
	 for(auto& value: ME) in_stream >> value; 
	 RotateMatrix << ME[0], ME[1], ME[2],
					 ME[3], ME[4], ME[5],
					 ME[6], ME[7], ME[8];
in_stream.skipWhiteSpace(); in_stream.readLine(); 
	 //=====================================

in_stream.skipWhiteSpace(); in_stream.readLine(); 
in_stream >> header >> this->SystemScale;  

in_stream.skipWhiteSpace(); in_stream.readLine(); 
in_stream >> header >> CoordInputOffset.first >> CoordInputOffset.second; 
          in_stream >> CoordOutputOffset.first >> CoordOutputOffset.second; 


 	 RotateMatrixInverse = RotateMatrix.inverse().eval();
	   RotateMatrixPlane = RotateMatrix({0,1},{0,1});
RotateMatrixPlaneInverse = RotateMatrixPlane.inverse().eval();

qDebug() << "===================================================";
qDebug() << "[ROTATION   ]" << RotationToString(RotateOperations).c_str(); 
qDebug() << "[SCALE      ]" << SystemScale;
qDebug() << "[NULL_INPUT ]" << (int)CoordInputOffset.first  << (int)CoordInputOffset.second;
qDebug() << "[NULL_OUTPUT]" << (int)CoordOutputOffset.first << (int)CoordOutputOffset.second;
qDebug() << "[MATRIX     ]" << Qt::endl << this->MatrixToString(RotateMatrix).c_str();
qDebug() << "[MATRIX_INV ]" << Qt::endl << this->MatrixToString(RotateMatrixInverse).c_str();
qDebug() << "[MATRIX_ONE ]" << Qt::endl << this->MatrixToString(RotateMatrixInverse*RotateMatrix).c_str();
qDebug() << "===================================================";
}


template<typename T>
std::string RotateVectorClass<T>::MatrixToString(TypeMatrix matrix)
{
    std::ostringstream out; out.precision(5); out << matrix;
	return out.str();
}


template<typename T>
std::string RotateVectorClass<T>::RotationToString(std::vector<std::pair<RotateAxisEnum,float>> Sequence)
{
    std::ostringstream out; out.precision(4);
	for(auto Rotation: Sequence)
	{
	  if(Rotation.first == X_AXIS)	out << " [ X_AXIS ]";
	  if(Rotation.first == Y_AXIS)	out << " [ Y_AXIS ]";
	  if(Rotation.first == Z_AXIS)	out << " [ Z_AXIS ]";

	  out <<std::setw(5)<< Rotation.second;
	}
	return out.str();
}

template<typename T>
float RotateVectorClass<T>::RestoreZComponent(QPair<float,float> CoordInput)
{
	VectorInput(0) = CoordInput.first - CoordInputOffset.first;
	VectorInput(1) = CoordInput.second - CoordInputOffset.second;

	VectorRotated = {0,0,0};   
	VectorRotated({0,1}) = RotateMatrixPlane * VectorInput({0,1});
	VectorRotated = RotateMatrixInverse*VectorRotated;
    
	//qDebug() << "[INPUT]" << CoordInput.first << CoordInput.second << "[RESTORED Z]" << VectorRotated(2);
	return VectorRotated(2);
}

template<typename T>
void RotateVectorClass<T>::TestEigen()
{
  qDebug() << "============================================";
  qDebug() << "[TEST EIGEN]";

       Eigen::Matrix<float,3,3> RotateMatrix = Eigen::MatrixXf::Random(3, 3);
  std::cout << "[MATRIX] \n" << RotateMatrix << "\n\n";
  qDebug() << "============================================";

  RotateMatrix(1,1) = 2.1; //ACCESS ELEMENT
  std::cout << "[0 0] " << RotateMatrix(0,0) << "\n";
  std::cout << "[1 1] " << RotateMatrix(1,1) << "\n";
  std::cout << "[2 2] " << RotateMatrix(2,2) << "\n";

  qDebug() << "============================================";

  RotateMatrix(1,1) = 2.1; //SLICING MATRIX
  std::vector<int> ind {0, 1, 2};
  std::vector<int> ind2{0, 1, 2};
  std::cout << "(all,ind)\n" << RotateMatrix(Eigen::placeholders::all, ind) << "\n";

  ind  = {0, 1};
  ind2 = {0, 1};

  std::cout << "(0 1, 0 1)\n" << RotateMatrix(ind, ind2) << "\n";

  qDebug() << "============================================";

  Eigen::Matrix< float, 2, 1 > Vector {1.2, 1.3}; //VECTOR COLUMN
  Eigen::Matrix< float, 1, 2 > Vector2{1.2, 1.3};//VECTOR ROW
  Eigen::Matrix< float, 3, 1 > Vector3{2, 3, 4 }; //VECTOR COLUMN

  Vector(1) = 2.3;
  Vector2(1) = 3.3;
  Vector3({0,1}) = Vector2.transpose();


  std::cout << "[VECTOR ] " << Vector  << "\n";
  std::cout << "[VECTOR2] " << Vector2 << "\n";
  std::cout << "[VECTOR3] " << Vector3 << "\n";

  RotateMatrix(0,{0,1}) = Vector2; //WRITE ROW 0 ELEMENTS 0 1

  std::cout << "[MATRIX] \n" << RotateMatrix(ind, ind2) << "\n";
  qDebug() << "============================================";

}



#endif 
