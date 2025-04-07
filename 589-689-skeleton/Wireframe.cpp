#include "Wireframe.h"
#include <glm/ext/scalar_constants.hpp>
#include <glm/gtx/rotate_vector.hpp>
#include <fstream>
#include <filesystem>
#include <unordered_set>
#include <windows.h>
#include <algorithm> // Required for std::max
#include <random>
#include <optional>

//MARK: create wire section

//function to calculate and add the wire portion given the section of a curve
std::vector<glm::vec3> CreateWireSection(int roundness, float wireThickness, ModelInfo* wireframeModel, glm::vec3 outDir, glm::vec3 right, glm::vec3 startVert, std::vector<glm::vec3> initVerts, glm::vec3 endVert, float cornerWireThickness) {

    //return value. the points that make up the shape
        //FIXME: i think secondpoint1 and 2 go in here
            //make sure to not duplicate the first point in the return shape in this list
    std::vector<glm::vec3> endShapePoints;

    //creating vars here for easy to follow code
        //these are the points for the two triangles that need to be made here to display
    glm::vec3 pointV1, pointV2, trianglePoint, secondTriV2;
    
    float angle;
    glm::vec3 pointOffset;

    //now i can place the points in the output model
        //go forward in the "out" direction by the wireThickness/2
    //place roundness # of points with even distribution
        //need to make 6 points per rect
    //2 triangles
    for (int i = 0; i < roundness; i++) {

        //first triangle

        //calculating the point offset from the center
            //to make the points appear at corect intervals and distances around the original vertex
        angle = (i / float(roundness)) * glm::pi<float>()*2.0f;
        pointOffset = right * glm::cos(angle) + outDir * glm::sin(angle);

        //if i have init points, skip compute
        if (initVerts.size() > 0) {
            pointV1 = initVerts[i];
        }else{

            pointV1 = startVert + pointOffset * (wireThickness / 2.0f);
        }

        //have to calc this (end vert)
        pointV2 = endVert + pointOffset * (cornerWireThickness / 2.0f);

        //add the end shape point
        endShapePoints.push_back(pointV2);
    
        //add the 2 edge adjacent point to the wireframe points list
        wireframeModel->cpuGeom.verts.push_back(pointV1);
        wireframeModel->cpuGeom.verts.push_back(pointV2);

        //don't calc triangle point if not needed
        if (initVerts.size() > 0) {

            if (i == roundness - 1) {

                trianglePoint = initVerts[0];
            }else {
                trianglePoint = initVerts[i+1];
            }

        }else {

            //add the point to actually make triangles out of everything
                //i + 1 point for v1. (unless i = roundness - 1, then i = 0'th point)
            if (i == roundness - 1) {
                trianglePoint = startVert + right * (wireThickness / 2.0f);
            }else {

                angle = ((i+1) / float(roundness)) * glm::pi<float>()*2.0f;
                pointOffset = right * glm::cos(angle) + outDir * glm::sin(angle);
                trianglePoint = startVert + pointOffset * (wireThickness / 2.0f);
            }
        }

        //add the point to the final list
        wireframeModel->cpuGeom.verts.push_back(trianglePoint);

        //second triangle

        //they share a point
        wireframeModel->cpuGeom.verts.push_back(trianglePoint);

        //have to calc this (end vert)
        if (i == roundness - 1) {

            secondTriV2 = endVert + right * (cornerWireThickness / 2.0f);

        }else {

            angle = ((i+1) / float(roundness)) * glm::pi<float>()*2.0f;
            pointOffset = right * glm::cos(angle) + outDir * glm::sin(angle);

            secondTriV2 = endVert + pointOffset * (cornerWireThickness / 2.0f);
        }
        
        wireframeModel->cpuGeom.verts.push_back(secondTriV2);

        //add the point to actually make triangles out of everything
        wireframeModel->cpuGeom.verts.push_back(pointV2);

        //FIXME: testing adding some random normals
            //make this calc new vertex normals -> or face normals if i don't care enough
        wireframeModel->cpuGeom.normals.push_back(outDir);
        wireframeModel->cpuGeom.normals.push_back(outDir);
        wireframeModel->cpuGeom.normals.push_back(outDir);
        wireframeModel->cpuGeom.normals.push_back(outDir);
        wireframeModel->cpuGeom.normals.push_back(outDir);
        wireframeModel->cpuGeom.normals.push_back(outDir);
    }

    return endShapePoints;
}

//MARK: calc delta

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

//MARK: generate bspline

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

//MARK: regular wireframe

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
    std::vector<glm::vec3> prevWireSectionPoints;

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

        //FIXME: having the prev wire sections doesnt work well for this because of the sharp change in angle
            //the points dont work out nicely
            //my theoretical fix is to take into account the next edgevec so i can push + pull the points of the wire for the current edgevec based on the sharpness of angle
                //this is to fix the inconsistent width -> im about to try this on the natural one too.
                //would require me to find the next edgevec which is annoying in a for each loop
                    //might have to switch it to a half edge iteration
                        //to do this I would have to go next (do calc), next(do calc), pair(do calc) instead of whats in my notes
        // prevWireSectionPoints = CreateWireSection(roundness, wireThickness, &wireframeModel, outDir, he->normal, v1, prevWireSectionPoints, v2, wireThickness);
        CreateWireSection(roundness, wireThickness, &wireframeModel, outDir, he->normal, v1, prevWireSectionPoints, v2, wireThickness);

        //adding the pair of the visited half edge to the unordered set
            //can only add the pair, because we will never get back to this specific he
        outerVisitedHalfEdges.emplace(&model->cpuGeom.halfEdgeDict[he->pairHEID]);
    }

    //prep the gpu geometry here
    wireframeModel.prepGPUGeom();
    
    return wireframeModel;
}

//MARK: natural wireframe

//will go through the half edge data struct and pick points that are along a chain of edges
//with a random number of points (within a range) for each curve to make wireframe
    //between some parameters either i choose, or expose to the user
//once again the geometry at intersections will be a little cooked

//will have to have more regular points along the curve to make it look nice
    //user defined smoothness -> already have vars for it
    //i think it will be best to draw the points along the curve in "straight lines" rather than "circles"
        //im thinking about rendering geometry but i dont actually know what will be best
            //maybe draw it in quads???? cause i somehow need to define faces for the eventual export .obj
ModelInfo ConvertModelToNaturalWireframe(int roundness, float bSplineStepSize, float wireThickness, ModelInfo* model, std::vector<int>* densityReductionVec, int order, int maxSplineLength) {

    ModelInfo wireframeModel = ModelInfo();

    //bspline related vars
    int minSplineLength = order;
    int numSegmentsInCurve;

    //TODO: maybe swap to half edge traverse over whole mesh

    //vars to make code cleaner/more efficient
    glm::vec3 v1, v2, edgeVec, outDir, vertNormal, nextNormal, rotAxis, nextEdgeVec;
    std::optional<glm::vec3> v3;
    std::vector<glm::vec3> controlPoints;
    vertexInfo* currentVert;
    std::vector<glm::vec3> curvePoints;
    float rotAngle;
    std::vector<glm::vec3> prevWireSectionPoints;
    float cornerWireThickness;

    //list of visited half edges
    std::unordered_set<halfEdgeInfo*> outerVisitedHalfEdges;

    //current half edge
    halfEdgeInfo* currentHE;

    //heavy duty density reduction
    //shoutout ChatGPT for helping me get this working
    int loopCycleNum = 0;
    int total = model->cpuGeom.halfEdgeDict.size();

    std::vector<bool> skipFlags(total, false);

    //saving some calculations is density disabled
    if ((*densityReductionVec)[2]) {

        int numToSkip = total * (*densityReductionVec)[2] / 100;
        numToSkip += (total - numToSkip) * (*densityReductionVec)[3] / 100;

        for (int i = 0; i < numToSkip; ++i) {
            skipFlags[i] = true;
        }

        std::random_device rd;
        std::mt19937 gen(rd());

        // Efficient partial Fisher-Yates shuffle to mark skip slots
        for (int i = 0; i < numToSkip; ++i) {
            int j = i + gen() % (total - i);
            std::iter_swap(skipFlags.begin() + i, skipFlags.begin() + j);
        }

    }

    //FIXME:
        //ive noticed that there are still some "tips" -> idk why or how

    //for each half edge
    //FIXME: THERE IS A CASE WHERE I HAVE NOT ENOUGH EDGES TO MAKE ANOTHER CURVE OF GIVEN DEGREE
        //either leave them blank or make it regular wires/reduce degree
        //or could let the control points act on it, but not draw the geometry for overlapping half edges
        //what i currently have is cycles are allowed, so this doesnt matter
    for (auto elem : model->cpuGeom.halfEdgeDict) {

        //heavy duty density reduction
        if (skipFlags[loopCycleNum++] && (*densityReductionVec)[2]) {
            continue;
        }

        //getting the actual half edge
        currentHE = &model->cpuGeom.halfEdgeDict[elem.first];

        //if we have already been to this EDGE
            //in the outer loop one
        if (outerVisitedHalfEdges.find(currentHE) != outerVisitedHalfEdges.end()) {
            continue;
        }

        //means we have not been to this edge, so mark it down
        outerVisitedHalfEdges.emplace(currentHE);
        outerVisitedHalfEdges.emplace(&model->cpuGeom.halfEdgeDict[currentHE->pairHEID]);

        //get the length of the bspline to create
        numSegmentsInCurve = minSplineLength + std::rand() % maxSplineLength;

        //making sure the control point list is reset
        controlPoints.clear();

        //initializing this variable here so i can have correct checking in the loop
        halfEdgeInfo* nextHE = currentHE, *prevHE = currentHE;

        //get a chain of half edges of numSegmentsInCurve length
            //get their control points for the b spline curve
            //add the half edges to the visited list
        for (int i = 0; i < numSegmentsInCurve; i++) {

            //i've allowed cycles because making it nice with no cycles SUCKED for performance (in theory) and figuring it out

            //density reduction
            if ((*densityReductionVec)[0]) {
                outerVisitedHalfEdges.emplace(nextHE);
                if ((*densityReductionVec)[1]) {
                    outerVisitedHalfEdges.emplace(&model->cpuGeom.halfEdgeDict[nextHE->pairHEID]);
                }
            }            

            //find the vertex that starts the current half edge
            currentVert = &model->cpuGeom.vertexDict[nextHE->vertID];

            //adds the coords to the control point list
            controlPoints.emplace_back(currentVert->coords);

            //gets the next half edge by randomly choosing between one of the possible half edges
            //made sure it doesnt go backwards and pick the pair of where it came from
            //always gets something that works on the second try (at worst), so could lead to slightly less cool results than better random
                //i technically could have checked every hw im going to to see if I ever cycle, but that's too much compute i cant spare
            int index = rand() % currentVert->heIDList.size();
            nextHE = &model->cpuGeom.halfEdgeDict[model->cpuGeom.halfEdgeDict[currentVert->heIDList[index]].nextHEID];

            if (prevHE->vertID == nextHE->vertID) {
                if (index < currentVert->heIDList.size() - 1) {
                    index++;
                }else {
                    index--;
                }
                nextHE = &model->cpuGeom.halfEdgeDict[model->cpuGeom.halfEdgeDict[currentVert->heIDList[index]].nextHEID];
            }

            //updating the prev HE to be correct to prevent going to a he and going right back
            if (i%2) {
                prevHE = nextHE;
            }
        }

        //making sure the curve point list is reset
        curvePoints.clear();

        //makes the bspline given relevant params and places the points in the curve points vector
        //inc, k, m, control points, vec to write to
            //TODO: to fix the above problem (remaining edges), could add param here that says, use the control points, but don't generate curve points past here
        GenerateBSpline(bSplineStepSize, order, controlPoints.size(), &controlPoints, &curvePoints);

        //setting the first vertex normal
        //FIXME: this should calculate some random shit for the first one
            //idk if better place for this
        // auto tangent = glm::normalize(curvePoints[1] - curvePoints[0]);
        // glm::vec3 other = (std::abs(tangent.x) < std::abs(tangent.y)) ? glm::vec3(1,0,0) : glm::vec3(0,1,0);
        // vertNormal = glm::normalize(glm::cross(tangent, other));
        vertNormal = model->cpuGeom.vertexDict[currentHE->vertID].normal;

        //clearing out the prev wire points so they dont randomly connect across the map
        //TODO: this can be removed if going to a half edge traverse
        prevWireSectionPoints.clear();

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

            //updating the vertNormal to be the vertex normal for the next point using parallel transport frame
                //do not calculate the next one if we are about to be at the last edge
            if (i < curvePoints.size() - 2) {
                v3 = curvePoints[i+2];
                nextEdgeVec = glm::normalize((*v3) - v2);
                rotAxis = glm::cross(edgeVec, nextEdgeVec);

                //if the two vectors are the exact same or exact opp (happens at sharp turns sometimes)
                //we only really care if they are the the same (it tries to rotate 360 degrees)
                if (rotAxis == glm::vec3(0)) {
                    if (edgeVec == nextEdgeVec) {

                        //FIXME: there might be a bug in here still, found something else that is interesting
                        rotAngle = 0;
                        nextNormal = vertNormal;
                    }else {

                        //FIXME: there might be a bug in here still, found something else that is interesting
                        rotAngle = glm::half_pi<float>();
                        nextNormal = vertNormal;
                    }
                }else {

                    rotAngle = glm::acos(glm::dot(edgeVec, nextEdgeVec));

                    //if the two vectors arent quite parallel or towards each other
                    //FIXME: this still might be wrong
                    if (rotAngle > glm::half_pi<float>()) {
                        rotAngle = -(rotAngle - glm::half_pi<float>());
                    }

                    nextNormal = glm::normalize(glm::rotate(vertNormal, rotAngle, rotAxis));
                }

                //trig!
                float radius = wireThickness/2.0f;
                cornerWireThickness = 2 * (1 / (glm::cos(rotAngle/2.0f) * (1/radius)));
            }else {
                //make sure the last one doesnt reuse the second last info
                v3 = std::nullopt;
                cornerWireThickness = wireThickness;
            }

            if (cornerWireThickness > (wireThickness * 100)) {

                auto prevEdge = glm::normalize(curvePoints[i] - curvePoints[i - 1]);
                auto prevAngle = glm::acos(glm::dot(edgeVec, prevEdge));

                printf("prevAngle: %f\n", prevAngle);

                printf("prevEdge: (%f, %f, %f)\n", prevEdge.x, prevEdge.y, prevEdge.z);

                printf("edgeVec: (%f, %f, %f), nextEdgeVec: (%f, %f, %f)\n", 
                       edgeVec.x, edgeVec.y, edgeVec.z, 
                       nextEdgeVec.x, nextEdgeVec.y, nextEdgeVec.z);

                printf("cross product: (%f, %f, %f)\n", rotAxis.x, rotAxis.y, rotAxis.z);

                //somehow this is TWO PI, but i dont calc it? so its being copied over from the prev vert
                    //FIXME: idk how its 2 pi
                printf("rot angle: %f\n", rotAngle);

                throw std::runtime_error("Something went wrong");
            }

            prevWireSectionPoints = CreateWireSection(roundness, wireThickness, &wireframeModel, outDir, vertNormal, v1, prevWireSectionPoints, v2, cornerWireThickness);

            //making sure the correct variable is updated for next iteration
            vertNormal = nextNormal;
        }
    }

    //prep the gpu geometry here
    wireframeModel.prepGPUGeom();
    
    return wireframeModel;
}

//MARK: randomize wireframe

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

//MARK: convert to obj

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