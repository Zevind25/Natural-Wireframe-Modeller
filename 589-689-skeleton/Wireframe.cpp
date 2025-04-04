#include "Wireframe.h"
#include <glm/ext/scalar_constants.hpp>
#include <fstream>
#include <filesystem>
#include <unordered_set>

//TODO: have to worry about frenet frame twisting shit when calculating all point info for wires
//implement the alg he taught in class
//add global wire thickness param
    //eventually add per wire thickness param

//function to calculate and add the wire portion given the section of a curve
void CreateWireSection(int roundness, float wireThickness, ModelInfo* wireframeModel, glm::vec3 outDir, glm::vec3 right, glm::vec3 startVert, glm::vec3 endVert) {

    //now i can place the points in the output model
        //go forward in the "out" direction by the wireThickness/2
    //place roundness # of points with even distribution
        //need to make 6 points per rect
    //2 triangles
    for (int i = 0; i < roundness; i++) {

        //creating vars here for easy to follow code
            //these are the points for the two triangles that need to be made here to display
        glm::vec3 pointV1;
        glm::vec3 pointV2;
        glm::vec3 trianglePoint1;

        glm::vec3 secondPointV1;
        glm::vec3 secondPointV2;

        //first triangle

        //calculating the point offset from the center
            //to make the points appear at corect intervals and distances around the original vertex
        float angle = (i / float(roundness)) * glm::pi<float>()*2.0f;
        glm::vec3 pointOffset = right * glm::cos(angle) + outDir * glm::sin(angle);

        pointV1 = startVert + pointOffset * (wireThickness / 2.0f);
        pointV2 = endVert + pointOffset * (wireThickness / 2.0f);
    
        //add the 2 edge adjacent point to the wireframe points list
        wireframeModel->cpuGeom.verts.push_back(pointV1);
        wireframeModel->cpuGeom.verts.push_back(pointV2);

        //add the point to actually make triangles out of everything
            //i + 1 point for v1. (unless i = roundness - 1, then i = 0'th point)
        if (i == roundness - 1) {
            trianglePoint1 = startVert + right * (wireThickness / 2.0f);

            wireframeModel->cpuGeom.verts.push_back(trianglePoint1);
        }else {

            angle = ((i+1) / float(roundness)) * glm::pi<float>()*2.0f;
            pointOffset = right * glm::cos(angle) + outDir * glm::sin(angle);
            trianglePoint1 = startVert + pointOffset * (wireThickness / 2.0f);

            wireframeModel->cpuGeom.verts.push_back(trianglePoint1);
        }

        //second triangle (yes i know i couldve collapsed this into the earlier if, this makes it easier for me to follow)

        //same boundary wrap around case as above
        if (i == roundness - 1) {

            //add the 2 edge adjacent point to the wireframe points list
            secondPointV1 = startVert + right * (wireThickness / 2.0f);
            secondPointV2 = endVert + right * (wireThickness / 2.0f);

            wireframeModel->cpuGeom.verts.push_back(secondPointV1);
            wireframeModel->cpuGeom.verts.push_back(secondPointV2);

            //add the point to actually make triangles out of everything
            wireframeModel->cpuGeom.verts.push_back(pointV2);

        }else {

            angle = ((i+1) / float(roundness)) * glm::pi<float>()*2.0f;
            pointOffset = right * glm::cos(angle) + outDir * glm::sin(angle);

            //add the 2 edge adjacent point to the wireframe points list
            secondPointV1 = startVert + pointOffset * (wireThickness / 2.0f);
            secondPointV2 = endVert + pointOffset * (wireThickness / 2.0f);

            wireframeModel->cpuGeom.verts.push_back(secondPointV1);
            wireframeModel->cpuGeom.verts.push_back(secondPointV2);

            //add the point to actually make triangles out of everything
            wireframeModel->cpuGeom.verts.push_back(pointV2);
        }

        //FIXME: testing adding some random normals
            //make this calc new vertex normals -> or face normals if i don't care enough
        wireframeModel->cpuGeom.normals.push_back(outDir);
        wireframeModel->cpuGeom.normals.push_back(outDir);
        wireframeModel->cpuGeom.normals.push_back(outDir);
        wireframeModel->cpuGeom.normals.push_back(outDir);
        wireframeModel->cpuGeom.normals.push_back(outDir);
        wireframeModel->cpuGeom.normals.push_back(outDir);
    }
}


//will go through the half edge data struct and use all edges to make wires
//the geometry will be a little cooked in the intersections i think
    //not sure how to fix it off the top rn tho
    //do edge detection with the edges created by the wires and place all new point such that they dont overlap, but intersect
        //could also do some funky shit with making all corners of wires connect

//only need to make points at both vertexes as they are straight lines
//can then connect them with quads or triangles, whichever i can figure out
ModelInfo ConvertModelToWireframe(int roundness, float wireThickness, ModelInfo* model) {

    //TODO: THIS DOES NOT DEAL WITH THE "FACES" OF THE WIRES
        //SO THERE WILL BE HOLES CAUSE MY MATH DOESNT ACCOUNT FOR THE DEGREE OF THE VERTICES

    ModelInfo wireframeModel = ModelInfo();

    // //go through all the edges in the edge dict
    // for (auto entry : model->cpuGeom.edgeDict) {

    //     //vars to make code cleaner
    //     edgeInfo* edge = &entry.second;
    //     vertexInfo* v1 = &model->cpuGeom.vertexDict[edge->v1ID];
    //     vertexInfo* v2 = &model->cpuGeom.vertexDict[edge->v2ID];

    //     //get the edge vector
    //         //from this we can find the direction that is "out" locally to draw the wire
    //     glm::vec3 edgeVec = (v2->coords - v1->coords);

    //     //find the "out" direction
    //         //can just find any orthogonal vector to this and it will work
    //             //if i want to make the wires flow smoothly, need RMF to deal with connected edges i think
    //     glm::vec3 outDir = glm::normalize(glm::cross(edgeVec, entry.second.normal));

    //     //finding the other orthogonal vec to make the correct plane to plot the points
    //     glm::vec3 right = glm::normalize(glm::cross(outDir, edgeVec));

    //     CreateWireSection(roundness, wireThickness, &wireframeModel, outDir, right, v1->coords, v2->coords);

    // }

    //half edge traverse version:
        //this is being really cringe. i am also not sure its better
    std::unordered_set<halfEdgeInfo*> visitedHalfEdges;

    //half edge traverse
    halfEdgeInfo* he;

    //clean code vars
    glm::vec3 v1;
    glm::vec3 v2;
    glm::vec3 edgeVec;
    glm::vec3 outDir;
    glm::vec3 right;

    //for each half edge
    for (auto elem : model->cpuGeom.halfEdgeDict) {

        //getting the actual half edge
        he = &model->cpuGeom.halfEdgeDict[elem.first];

        //if we have already been to this EDGE
        if (visitedHalfEdges.find(he) != visitedHalfEdges.end()) {

            continue;
        }

        //get the two edge vertex coordinates
        v1 = model->cpuGeom.vertexDict[he->vertID].coords;
        v2 = model->cpuGeom.vertexDict[model->cpuGeom.halfEdgeDict[he->nextHEID].vertID].coords;

        //get the edge vector
            //from this we can find the direction that is "out" locally to draw the wire
        edgeVec = v2 - v1;

        //find the "out" direction
            //can just find any orthogonal vector to this and it will work
                //if i want to make the wires flow smoothly, need RMF to deal with connected edges i think
        outDir = glm::normalize(glm::cross(edgeVec, he->normal));

        //finding the other orthogonal vec to make the correct plane to plot the points
        right = glm::normalize(glm::cross(outDir, edgeVec));

        CreateWireSection(roundness, wireThickness, &wireframeModel, outDir, right, v1, v2);

        //adding the pair of the visited half edge to the unordered set
            //can only add the pair, because we will never get back to this specific he
        visitedHalfEdges.emplace(&model->cpuGeom.halfEdgeDict[he->pairHEID]);
    }

    //prep the gpu geometry here
    wireframeModel.prepGPUGeom();
    
    return wireframeModel;
}

//will go through the half edge data struct and pick points that are along a chain of edges
//with a random number of points (within a range) for each curve to make wireframe
    //between some parameters either i choose, or expose to the user
//once again the geometry at intersections will be a little cooked

//will have to have more regular points along the curve to make it look nice
    //user defined smoothness -> already have vars for it
    //i think it will be best to draw the points along the curve in "straight lines" rather than "circles"
        //im thinking about rendering geometry but i dont actually know what will be best
            //maybe draw it in quads???? cause i somehow need to define faces for the eventual export .obj
ModelInfo ConvertModelToNaturalWireframe(int roundness, float wireIncrement, float wireThickness, ModelInfo* model) {

    ModelInfo wireframeModel = ModelInfo();

    //bspline related vars
    int maxSplineLength = 4;
    int k = 3;
    int m = 1 + std::rand() % maxSplineLength;

    //vars to make code cleaner
    edgeInfo* edge;
    glm::vec3 v1, v2, edgeVec, outDir, right;

    //TODO:
    //need to go through the edge list
        //find a random spline length
        //find the spline
            //will probably have to swap to a different kind of loop (half edge traverse?)
                //because i have to make sure i dont use the same edge multiple times
                //could dupe the edge dict and remove elements
        //create the control point vector
        //go through the control point vector drawing triangles
        //figure out connections at the end of each spline

    //half edge traverse version:
    //this is being really cringe. i am also not sure its better
    std::unordered_set<halfEdgeInfo*> visitedHalfEdges;

    //half edge traverse
    halfEdgeInfo* he;

    //for each half edge
    for (auto elem : model->cpuGeom.halfEdgeDict) {

        //getting the actual half edge
        he = &model->cpuGeom.halfEdgeDict[elem.first];

        //if we have already been to this EDGE
        if (visitedHalfEdges.find(he) != visitedHalfEdges.end()) {

            continue;
        }

        //get the two edge vertex coordinates
        v1 = model->cpuGeom.vertexDict[he->vertID].coords;
        v2 = model->cpuGeom.vertexDict[model->cpuGeom.halfEdgeDict[he->nextHEID].vertID].coords;

        //get the edge vector
            //from this we can find the direction that is "out" locally to draw the wire
        edgeVec = v2 - v1;

        //find the "out" direction
            //can just find any orthogonal vector to this and it will work
                //if i want to make the wires flow smoothly, need RMF to deal with connected edges i think
        outDir = glm::normalize(glm::cross(edgeVec, he->normal));

        //finding the other orthogonal vec to make the correct plane to plot the points
        right = glm::normalize(glm::cross(outDir, edgeVec));

        CreateWireSection(roundness, wireThickness, &wireframeModel, outDir, right, v1, v2);

        //adding the pair of the visited half edge to the unordered set
            //can only add the pair, because we will never get back to this specific he
        visitedHalfEdges.emplace(&model->cpuGeom.halfEdgeDict[he->pairHEID]);
    }

    //prep the gpu geometry here
    wireframeModel.prepGPUGeom();
    
    return wireframeModel;
}


//randomizes the wireframe model
void RandomizeWireframe(bool isNaturalWireframe, float wireIncrement, ModelInfo* model) {

    //TODO: very easy to add undo states to this. simply record the current wireframe in a list before regenerating

    if (isNaturalWireframe) {

        //go through the half edge data struct and pick random edges to remove. go through edge list and add random half edges
            //with extra spice, but this general idea
    }else {

        //this will store the original wireframe and simply go through random edges and delete their associated wires
            //will store the original bc every time its clicked, the regenerated will be overwritten
    }

}

//function to write the wireframe mesh into a .obj file
void ConvertWireframeToOBJ(ModelInfo* model, std::string fileLocation) {

    std::string lineToWrite;
    std::string uvs;
    std::string normals;
    std::string faces;

    //file io
    std::fstream file;
    // file.open(fileLocation + "/wireframe.obj");
    file.open("..\\models\\testExport.obj", std::ios::out);

    file << "o testExport\n";

    //read the cpugeom and he to create the file
    //now technically, my output obj will be suboptimal because i dont enforce unique vertices, texture coords, and normals
    
    //s 1 -> isnt necessary so i skip it

    //go through te vertex list, and every add it to the file one face at a time
        //TODO: deal with duplicate vertices to optimize file (important for when reading back in that file)
    for (int i = 0; i < model->cpuGeom.verts.size(); i+=3) {

        auto& vert = model->cpuGeom.verts[i];

        //add the vertex to the file
        lineToWrite = "v " + std::to_string(vert.x) + " " + std::to_string(vert.y) + " " + std::to_string(vert.z) + "\n";
        vert = model->cpuGeom.verts[i+1];
        lineToWrite += "v " + std::to_string(vert.x) + " " + std::to_string(vert.y) + " " + std::to_string(vert.z) + "\n";
        vert = model->cpuGeom.verts[i+2];
        lineToWrite += "v " + std::to_string(vert.x) + " " + std::to_string(vert.y) + " " + std::to_string(vert.z) + "\n";

        //writing the vertices to the file
        file.write(lineToWrite.c_str(), lineToWrite.size());

        //texture coords (if applicable)
        if (model->cpuGeom.uvs.size() > 0) {
            auto& uv = model->cpuGeom.uvs[i];
            uvs += "vt " + std::to_string(uv.x) + " " + std::to_string(uv.y) + "\n";
            uv = model->cpuGeom.uvs[i+1];
            uvs += "vt " + std::to_string(uv.x) + " " + std::to_string(uv.y) + "\n";
            uv = model->cpuGeom.uvs[i+1];
            uvs += "vt " + std::to_string(uv.x) + " " + std::to_string(uv.y) + "\n";
        }

        //normals
        auto& normal = model->cpuGeom.normals[i];
        normals += "vn " + std::to_string(normal.x) + " " + std::to_string(normal.y) + " " + std::to_string(normal.z) + "\n";
        normal = model->cpuGeom.normals[i+1];
        normals += "vn " + std::to_string(normal.x) + " " + std::to_string(normal.y) + " " + std::to_string(normal.z) + "\n";
        normal = model->cpuGeom.normals[i+2];
        normals += "vn " + std::to_string(normal.x) + " " + std::to_string(normal.y) + " " + std::to_string(normal.z) + "\n";

        //faces
        faces += "f " + std::to_string(i+1) + "/" + (model->cpuGeom.uvs.size() > 0 ? std::to_string(i+1) : "") + "/" + std::to_string(i+1) + " ";
        faces += std::to_string(i+2) + "/" + (model->cpuGeom.uvs.size() > 0 ? std::to_string(i+2) : "") + "/" + std::to_string(i+2) + " ";
        faces += std::to_string(i+3) + "/" + (model->cpuGeom.uvs.size() > 0 ? std::to_string(i+3) : "") + "/" + std::to_string(i+3) + "\n";
    }

    file.write(uvs.c_str(), uvs.size());
    file.write(normals.c_str(), normals.size());
    file << "s 1\n";
    file.write(faces.c_str(), faces.size());

    file.close();

    printf("Model exported to obj\n");

}