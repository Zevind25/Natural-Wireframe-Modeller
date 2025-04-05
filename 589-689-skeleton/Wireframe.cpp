#include "Wireframe.h"
#include <glm/ext/scalar_constants.hpp>
#include <glm/gtx/rotate_vector.hpp>
#include <fstream>
#include <filesystem>
#include <unordered_set>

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

//binary search!
int calcDelta(float u, int k, int m, std::vector<int>* knots) {
    int left = 0, right = m + k - 1;
    
    while (left < right) {
        int mid = left + (right - left) / 2;
        
        if ((*knots)[mid] <= u && u < (*knots)[mid + 1]) {
            return mid;
        } else if (u < (*knots)[mid]) {
            right = mid;
        } else {
            left = mid + 1;
        }
    }
    
    return -1;
}

//function to add all the bspline discretized points to the curve points vector
//pretty much copied over from A2
void GenerateBSpline(float bSplineStepSize, int order, int controlPointSize, std::vector<glm::vec3>* controlPoints, std::vector<glm::vec3>* curvePoints) {

    std::vector<int> knots;

    //FILL KNOTS

    //the first k are 0
	for (int i = 0; i < order; i++) {
		knots.push_back(0);
	}

	//the middle knots are uniformly distributed (depends on number of control points)
	for (int i = order; i < controlPointSize; i++) {
		knots.push_back(i-order+1);
	}

	//last k knots are the same
	for (int i = 0; i < order; i++) {
		knots.push_back(controlPointSize - order + 1);
	}

    int delta = 0;

	//go through all u-values and calculate the function at that point
	for (float u = knots[order-1]; u < knots[controlPointSize+1]; u += bSplineStepSize) {

		//creating the coefficient vector. 2D points
		std::vector<glm::vec3> coeff;

		//finds delta
		delta = calcDelta(u, order, controlPointSize, &knots);

		//setting up nonzero coefficient values based on the control points (based on delta)
		for (int i = 0; i <= order-1; i++) {
			coeff.push_back((*controlPoints)[delta-i]);
		}

		int i;

		for (int r = order; r >= 2; r--) {

			i = delta;

			float omega;

			for (int s = 0; s <= r-2; s++) {

				omega = (u-knots[i])/(knots[i+r-1]-knots[i]);

				//updating the coeff value
				coeff[s] = omega * coeff[s] + (1-omega) * coeff[s+1];

				i--;
			}
		}

		//saving the result
        curvePoints->push_back(coeff[0]);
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
    std::unordered_set<halfEdgeInfo*> outerVisitedHalfEdges;

    //half edge traverse
    halfEdgeInfo* he;

    //clean code vars
    glm::vec3 v1;
    glm::vec3 v2;
    glm::vec3 edgeVec;
    glm::vec3 outDir;

    //for each half edge
    for (auto elem : model->cpuGeom.halfEdgeDict) {

        //getting the actual half edge
        he = &model->cpuGeom.halfEdgeDict[elem.first];

        //if we have already been to this EDGE
        if (outerVisitedHalfEdges.find(he) != outerVisitedHalfEdges.end()) {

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
        //makes a plane for the points to be plotted on
        outDir = glm::normalize(glm::cross(edgeVec, he->normal));

        CreateWireSection(roundness, wireThickness, &wireframeModel, outDir, he->normal, v1, v2);

        //adding the pair of the visited half edge to the unordered set
            //can only add the pair, because we will never get back to this specific he
        outerVisitedHalfEdges.emplace(&model->cpuGeom.halfEdgeDict[he->pairHEID]);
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
ModelInfo ConvertModelToNaturalWireframe(int roundness, float bSplineStepSize, float wireThickness, ModelInfo* model) {

    ModelInfo wireframeModel = ModelInfo();

    //bspline related vars
    int order = 3;
    int maxSplineLength = 6;
    int minSplineLength = order;
    int numSegmentsInCurve;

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
            //same issue as the regular wireframe (holes)

    //vars to make code cleaner/more efficient
    glm::vec3 v1, v2, edgeVec, outDir, vertNormal, rotAxis;
    std::vector<glm::vec3> controlPoints;
    vertexInfo* currentVert;
    std::vector<glm::vec3> curvePoints;
    float rotAngle;

    //list of visited half edges
    std::unordered_set<halfEdgeInfo*> outerVisitedHalfEdges, innerVisitedHalfEdges;

    //current half edge
    halfEdgeInfo* currentHE;

    //for each half edge
    //FIXME: THERE IS A CASE WHERE I HAVE NOT ENOUGH EDGES TO MAKE ANOTHER CURVE OF GIVEN DEGREE
        //either leave them blank or make it regular wires/reduce degree
        //or could let the control points act on it, but not draw the geometry for overlapping half edges
    for (auto elem : model->cpuGeom.halfEdgeDict) {

        //getting the actual half edge
        currentHE = &model->cpuGeom.halfEdgeDict[elem.first];

        //if we have already been to this EDGE
            //in the outer loop one
        if (outerVisitedHalfEdges.find(currentHE) != outerVisitedHalfEdges.end()) {
            continue;
        }

        //means we have not been to this edge, so mark it down
        outerVisitedHalfEdges.emplace(currentHE);
        //FIXME: im not sure i actually want this behaviour
            //the odds of making the same curve are low
            //this only affects the density of the resulting wireframe
        outerVisitedHalfEdges.emplace(&model->cpuGeom.halfEdgeDict[currentHE->pairHEID]);

        //get the length of the bspline to create
        numSegmentsInCurve = minSplineLength + std::rand() % maxSplineLength;

        //making sure the control point list is reset
        controlPoints.clear();

        //get a chain of half edges of numSegmentsInCurve length
            //get their control points for the b spline curve
            //add the half edges to the visited list
            //FIXME: BRUTE FORCED 4 INSTEAD OF numSegmentsInCurve
        for (int i = 0; i < 4; i++) {

            //if we have already been to this EDGE
                //in the inner loop one
            if (innerVisitedHalfEdges.find(currentHE) != innerVisitedHalfEdges.end()) {
                continue;
            }

            //adds the current half edge and its pair to the visited list (to prevent duplicate geom)
            innerVisitedHalfEdges.emplace(currentHE);
            innerVisitedHalfEdges.emplace(&model->cpuGeom.halfEdgeDict[currentHE->pairHEID]);

            //find the vertex that starts the current half edge
            currentVert = &model->cpuGeom.vertexDict[currentHE->vertID];

            //adds the coords to the control point list
            controlPoints.emplace_back(currentVert->coords);

            //gets the next half edge
            //TODO: randomly choosing between one of the possible half edges
                //make sure that i dont accidentally take the pair
            currentHE = &model->cpuGeom.halfEdgeDict[currentHE->nextHEID];
        }

        //making sure the curve point list is reset
        curvePoints.clear();

        //makes the bspline given relevant params and places the points in the curve points vector
        //inc, k, m, control points, vec to write to
            //TODO: to fix the above problem, could add param here that says, use the control points, but don't generate curve points past here
        GenerateBSpline(bSplineStepSize, order, controlPoints.size(), &controlPoints, &curvePoints);

        //setting the first vertex normal
        vertNormal = model->cpuGeom.vertexDict[currentHE->vertID].normal;

        //for each vert in the bspline curve, make the wire segment
            //starts at 1 as i already have the info for the first vert
            //only goes to size-2 cause of bound condition
        for (int i = 0; i < curvePoints.size() - 1; i++) {

            //get the two edge vertex coordinates
            v1 = curvePoints[i];
            v2 = curvePoints[i+1];

            //get the edge vector
                //from this we can find the direction that is "out" locally to draw the wire
            edgeVec = glm::normalize(v2 - v1);

            //find the "out" direction
                //is calculated by using parallel transport frame
                    //except the initial one which is the SUPER close to the first actual verts normal
            //makes a plane for the points to be plotted on
            outDir = glm::normalize(glm::cross(edgeVec, vertNormal));

            //FIXME: the error is here. it doesnt connect the different segments of the wire along the curve
            CreateWireSection(roundness, wireThickness, &wireframeModel, outDir, vertNormal, v1, v2);

            //updating the vertNormal to be the vertex normal for the next point using parallel transport frame
            //do not calculate the next one if we are about to be at the last edge
            if (i < curvePoints.size() - 2) {
                rotAxis = glm::cross(edgeVec, curvePoints[i+2] - v2);
                rotAngle = glm::acos(glm::dot(edgeVec, glm::normalize(curvePoints[i+2] - v2)));
                auto temp = curvePoints[i+2] - v2;
                vertNormal = glm::normalize(glm::rotate(vertNormal, rotAngle, rotAxis));
            }
        }

        //FIXME: so that it onyl draws 1 curve for testing
        break;
    }

    //prep the gpu geometry here
    wireframeModel.prepGPUGeom();
    
    return wireframeModel;
}


//randomizes the wireframe model
void RandomizeWireframe(bool isNaturalWireframe, float bSplineStepSize, ModelInfo* model) {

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