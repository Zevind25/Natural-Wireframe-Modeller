#include "ModelInfo.h"

ModelInfo ConvertModelToWireframe(int roundness, float wireThickness, ModelInfo* model);

void CreateWireSection(int roundness, float wireThickness, ModelInfo* wireframeModel, glm::vec3 outDir, glm::vec3 right, glm::vec3 startVert, glm::vec3 endVert);

ModelInfo ConvertModelToNaturalWireframe(int roundness, float wireIncrement, float wireThickness, ModelInfo* model);

void RandomizeWireframe(bool isNaturalWireframe, float wireIncrement, ModelInfo* model);

void ConvertWireframeToOBJ(ModelInfo* model, std::string fileLocation);