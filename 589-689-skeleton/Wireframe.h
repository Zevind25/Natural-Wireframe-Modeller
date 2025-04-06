#include "ModelInfo.h"
#include <optional>

std::vector<glm::vec3> CreateWireSection(int roundness, float wireThickness, ModelInfo* wireframeModel, glm::vec3 outDir, glm::vec3 right, glm::vec3 startVert, std::vector<glm::vec3> initVerts, glm::vec3 endVert, float cornerWireThickness);

int CalcDelta(float u, int k, int controlPointSize, std::vector<int>* knots);

void GenerateBSpline(float wireIncrement, int order, int m, std::vector<glm::vec3>* controlPoints, std::vector<glm::vec3>& curvePoints);


ModelInfo ConvertModelToWireframe(int roundness, float wireThickness, ModelInfo* model);

ModelInfo ConvertModelToNaturalWireframe(int roundness, float wireIncrement, float wireThickness, ModelInfo* model, std::vector<int>* densityReductionVec, int order, int maxSplineLength);


void RandomizeWireframe(bool isNaturalWireframe, float wireIncrement, ModelInfo* model);

void ConvertWireframeToOBJ(ModelInfo* model, std::string fileLocation);