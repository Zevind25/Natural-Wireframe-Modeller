#include <map>
#include <glm/vec3.hpp>
#include <glm/vec2.hpp>
#include <algorithm>

//the half edge data struct
struct halfEdgeInfo {
    int vertID;
    int faceID;
    int nextHEID;
    int pairHEID = -1;

    //instead of having edge normals
    glm::vec3 normal;
};

struct vertexInfo {
    std::vector<int> heIDList;
    glm::vec3 coords;
    // glm::vec3 normal;
    glm::vec2 textureCoords;
};

struct faceInfo {
    int heID;
    glm::vec3 normal;
};

//i think this is super cringe, but cant think of another way to find pairs rn
struct edgeInfo {
    int initHEID;
    int v1ID;
    int v2ID;
    glm::vec3 normal;
};

int cantor(int a, int b);
int createUniqueVertID(int a, int b, int c);