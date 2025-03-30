#pragma once

//------------------------------------------------------------------------------
// This file contains simple classes for storing geomtery on the CPU and the GPU
// Later assignments will require you to expand these classes or create your own
// similar classes with the needed functionality
//------------------------------------------------------------------------------

#include "VertexArray.h"
#include "VertexBuffer.h"

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <vector>

#include "halfEdge.h"


// List of vertices and texture coordinates using std::vector and glm::vec3
//also has the half edge data struct
struct CPU_Geometry {
	std::vector<glm::vec3> verts;
	std::vector<glm::vec2> uvs;
	std::vector<glm::vec3> normals;

	std::map<size_t, halfEdgeInfo> halfEdgeDict;
	std::map<size_t, vertexInfo> vertexDict;
	std::map<size_t, faceInfo> faceDict;

	//cringe
	std::map<size_t, edgeInfo> edgeDict;
};


// VAO and two VBOs for storing vertices and texture coordinates, respectively
class GPU_Geometry {

public:
	GPU_Geometry();

	// Public interface
	void bind() { vao.bind(); }

	void setVerts(const std::vector<glm::vec3>& verts);
	void setUVs(const std::vector<glm::vec2>& uvs);
	void setNormals(const std::vector<glm::vec3>& norms);

private:
	// note: due to how OpenGL works, vao needs to be
	// defined and initialized before the vertex buffers
	VertexArray vao;

	VertexBuffer vertBuffer;
	VertexBuffer uvBuffer;
	VertexBuffer normalsBuffer;
};
