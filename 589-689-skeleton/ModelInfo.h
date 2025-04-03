#include "Geometry.h"
#include <string>
#include "GeomLoaderForOBJ.h"
#include <iostream>

//TODO:
//need to edit the loader to make a half edge data struct while reading in the file
	//this can then be used to find all the edges easily
	//now i have lines to follow to make pipes out of that are actually 3d printable
		//will have to make it have normals (texture coords too?) so that it renders properly


//TODO:
//need to at some point also organize the points so that I am able to click a section and edit its control points
	
class ModelInfo {
public:

	CPU_Geometry cpuGeom;
	GPU_Geometry gpuGeom;
	std::string fileLocation;

	ModelInfo() {
		//do nothing
	}

	ModelInfo(std::string fileName) : fileName(fileName) {
		//TODO: strip the actual name of the file, so its just the location
			//remove everything past the last "/" -> windows only?
		fileLocation = fileName;
		
		// Uses our .obj loader (relying on the tinyobjloader library).
		cpuGeom = GeomLoaderForOBJ::loadIntoCPUGeometry(fileName);
		prepGPUGeom();
	}

	void prepGPUGeom() {
		gpuGeom.bind();
		gpuGeom.setVerts(cpuGeom.verts);
		gpuGeom.setNormals(cpuGeom.normals);
		gpuGeom.setUVs(cpuGeom.uvs);
	}

	void bind() { gpuGeom.bind(); }

	size_t numVerts() { return cpuGeom.verts.size(); }

	bool hasUVs() { return (cpuGeom.uvs.size() > 0); }
	
	//prints for the he data struct
	void debugHE() {

		printf("EDGE START:\n");

		for (auto e : cpuGeom.edgeDict) {

			std::cout << "edge ID: " << e.first << std::endl;
			std::cout << "\the ID: " << e.second.initHEID << std::endl;
			std::cout << "\tv1 ID: " << e.second.v1ID << std::endl;
			std::cout << "\tv2 ID: " << e.second.v2ID << "\n" << std::endl;
		}

		printf("EDGE END:\n");

		printf("\n\n");

		printf("HALF EDGE START:\n");

		for (auto he : cpuGeom.halfEdgeDict) {

			size_t vertID = he.second.vertID;
			glm::vec3 heVert = cpuGeom.vertexDict[vertID].coords;

			std::cout << "half edge ID: " << he.first << std::endl;
			std::cout << "\tvertex ID: " << he.second.vertID << std::endl;
			std::cout << "\tvertex coords: " << heVert.x << ", " << heVert.y << ", " << heVert.z << std::endl;
			std::cout << "\tface num: " << he.second.faceID << std::endl;
			std::cout << "\tpair ID: " << he.second.pairHEID << std::endl;
			std::cout << "\tnext vert ID: " << cpuGeom.halfEdgeDict[he.second.nextHEID].vertID << "\n" << std::endl;

		}
		
		printf("HALF EDGE END\n");
	}

private:
	std::string fileName;
};