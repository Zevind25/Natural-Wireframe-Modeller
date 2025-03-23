#include "Geometry.h"
#include <string>
#include "GeomLoaderForOBJ.h"

//TODO:
//need to edit the loader to make a half edge data struct while reading in the file
	//this can then be used to find all the edges easily
	//now i have lines to follow to make pipes out of that are actually 3d printable
		//will have to make it have normals (texture coords too?) so that it renders properly


//TODO:
//need to at some point also organize the points so that I am able to click a section and edit its control points
	
class ModelInfo {
public:
	ModelInfo(std::string fileName)
		: fileName(fileName)
	{
		// Uses our .obj loader (relying on the tinyobjloader library).
		cpuGeom = GeomLoaderForOBJ::loadIntoCPUGeometry(fileName);
		gpuGeom.bind();
		gpuGeom.setVerts(cpuGeom.verts);
		gpuGeom.setNormals(cpuGeom.normals);
		gpuGeom.setUVs(cpuGeom.uvs);
	}

	void bind() { gpuGeom.bind(); }

	size_t numVerts() { return cpuGeom.verts.size(); }

	bool hasUVs() { return (cpuGeom.uvs.size() > 0); }

private:
	std::string fileName;
	CPU_Geometry cpuGeom;
	GPU_Geometry gpuGeom;
};