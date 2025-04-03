#include "ModelInfo.h"

ModelInfo ConvertModelToWireframe(int roundness, float wireThickness, ModelInfo* model);

ModelInfo ConvertModelToNaturalWireframe(float wireIncrement, float wireThickness, ModelInfo* model);

void RandomizeWireframe(bool isNaturalWireframe, float wireIncrement, ModelInfo* model);

void ConvertWireframeToOBJ(ModelInfo* model, std::string fileLocation);