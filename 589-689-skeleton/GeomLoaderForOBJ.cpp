#define TINYOBJLOADER_IMPLEMENTATION // define this in only *one* .cc
#define TINYOBJLOADER_USE_MAPBOX_EARCUT
#include "GeomLoaderForOBJ.h"

#include "Log.h"

#include "tiny_obj_loader.h"

// Most of this function is just boilerplate from tinyobjloader's GitHub README.
CPU_Geometry GeomLoaderForOBJ::loadIntoCPUGeometry(std::string filename) {
	CPU_Geometry geom;

	tinyobj::attrib_t attrib;
	std::vector<tinyobj::shape_t> shapes;
	std::vector<tinyobj::material_t> materials;
	std::string warn, err;

	if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, filename.c_str())) {
		Log::error("Error loading OBJ file {}: {}", filename, err);
		Log::warn("Warnings for OBJ file {}: {}", filename, warn);
		throw std::runtime_error(warn + "\n" + err);
	}

	int faceUniqueID = 0;
	int halfEdgeUniqueID = 0;
	//cringe
	int edgeUniqueID = 0;

	// Loop over "shapes" (described further down).
	for (const auto& shape : shapes) {
		size_t vertIndexOffset = 0;

		// Each shape has multiple faces.
		// These should be triangulated by default by the loader, but we might as
		// well still read in the size from the list. You may want to change this
		// to check if the number is 3 and throw an exception if not. Up to you.
		for (size_t face = 0; face < shape.mesh.num_face_vertices.size(); face++) {
			size_t numFaceVerts = size_t(shape.mesh.num_face_vertices[face]);

			// Loop over vertices in the face. Again, unless there's a bug with
			// the obj loader library or something, this *should* be 3 verts.
			for (size_t v = 0; v < numFaceVerts; v++) {

				//unique vertex id
				tinyobj::index_t idx = shape.mesh.indices[vertIndexOffset + v];
				int vertUniqueID = idx.vertex_index;

				//next vertex vars
				tinyobj::index_t idxNext;
				int vertUniqueIDNext = 0;

				geom.vertexDict[vertUniqueID].heID = halfEdgeUniqueID;

				//using the first half edge to identify a face
				if (v == 0) {

					geom.faceDict[faceUniqueID].heID = halfEdgeUniqueID;
				}

				//if this is the last vertex in a face
				if (v == numFaceVerts - 1) {

					geom.halfEdgeDict[halfEdgeUniqueID].nextHEID = halfEdgeUniqueID - v;

					//calculating the uniqueID of the connected to vertex (next one)
					idxNext = shape.mesh.indices[vertIndexOffset];	// +v - v
					vertUniqueIDNext = idxNext.vertex_index;
					
				}else {

					geom.halfEdgeDict[halfEdgeUniqueID].nextHEID = halfEdgeUniqueID + 1;

					//calculating the uniqueID of the connected to vertex (next one)
					idxNext = shape.mesh.indices[vertIndexOffset + v + 1];
					vertUniqueIDNext = idxNext.vertex_index;
				}

				//getting a unique edge ID
				edgeUniqueID = cantor(vertUniqueID, vertUniqueIDNext);

				//PAIR:

				//if the edge does not exist yet (both directions)
				if (geom.edgeDict.find(edgeUniqueID) == geom.edgeDict.end() && geom.edgeDict.find(cantor(vertUniqueIDNext, vertUniqueID)) == geom.edgeDict.end()) {

					geom.edgeDict[edgeUniqueID].v1ID = vertUniqueID;
					geom.edgeDict[edgeUniqueID].v2ID = vertUniqueIDNext;

					geom.edgeDict[edgeUniqueID].initHEID = halfEdgeUniqueID;

					//an edge already exists, so make the the pair
				}else {

					//now i need to figure out which index already exists and update based on that
					if (geom.edgeDict.find(edgeUniqueID) == geom.edgeDict.end()) {

						edgeUniqueID = cantor(vertUniqueIDNext, vertUniqueID);
					}

					geom.halfEdgeDict[halfEdgeUniqueID].pairHEID = geom.edgeDict[edgeUniqueID].initHEID;
					geom.halfEdgeDict[geom.edgeDict[edgeUniqueID].initHEID].pairHEID = halfEdgeUniqueID;
				}

				//setting up the HE (easy stuff)
				geom.halfEdgeDict[halfEdgeUniqueID].vertID = vertUniqueID;
				geom.halfEdgeDict[halfEdgeUniqueID].faceID = faceUniqueID;

				// Get the vertex by its index. Get the x, y, & z components.
				tinyobj::real_t vx = attrib.vertices[3 * size_t(idx.vertex_index) + 0];
				tinyobj::real_t vy = attrib.vertices[3 * size_t(idx.vertex_index) + 1];
				tinyobj::real_t vz = attrib.vertices[3 * size_t(idx.vertex_index) + 2];

				geom.verts.push_back(glm::vec3(vx, vy, vz));
				geom.vertexDict[vertUniqueID].coords = glm::vec3(vx, vy, vz);

				// You could have a .obj file without normal data.
				// In this case, `normal_index` would be negative.
				if (idx.normal_index >= 0) {
					// If there is normal data, we add it to our CPU_Geometry object.
					tinyobj::real_t nx = attrib.normals[3 * size_t(idx.normal_index) + 0];
					tinyobj::real_t ny = attrib.normals[3 * size_t(idx.normal_index) + 1];
					tinyobj::real_t nz = attrib.normals[3 * size_t(idx.normal_index) + 2];
					geom.normals.push_back(glm::vec3(nx, ny, nz));
					geom.vertexDict[vertUniqueID].normal = glm::vec3(nx, ny, nz);
				}
				else {
					// The skeleton is set up so that normals are required.
					// So right now, we throw an exception if the .obj file
					// does not have any normals.
					// You could change this if you want. E.g., you could have
					// a shader not relying on normals, or you could
					// auto-generate the normals here.
					Log::error("Missing normals in OBJ file {}!", filename);
					throw std::runtime_error("No normal data supplied!");
				}

				// The skeleton can tolerate missing texture coordinates.
				// So we simply check if they exist and add them if so.
				if (idx.texcoord_index >= 0) {
					tinyobj::real_t tx = attrib.texcoords[2 * size_t(idx.texcoord_index) + 0];
					tinyobj::real_t ty = attrib.texcoords[2 * size_t(idx.texcoord_index) + 1];
					geom.uvs.push_back(glm::vec2(tx, ty));
					geom.vertexDict[vertUniqueID].textureCoords = glm::vec2(tx, ty);
				}

				halfEdgeUniqueID++;
			}

			//calculate the face normal
			//cross product of two of the edges of a face
			glm::vec3 sharedPoint = geom.verts[geom.verts.size() - 2];
			glm::vec3 line1 = geom.verts[geom.verts.size() - 3] - sharedPoint;
			glm::vec3 line2 = sharedPoint - geom.verts[geom.verts.size() - 1];

			geom.faceDict[faceUniqueID].normal = glm::normalize(glm::cross(line1, line2));

			faceUniqueID++;

			vertIndexOffset += numFaceVerts;

			// If your .obj comes with a material, here is where you'd access
			// it and do something with it. To see how to use this
			// tinyobj::material_t, you can see the source code at:
			// https://github.com/tinyobjloader/tinyobjloader/blob/v2.0.0rc10/tiny_obj_loader.h#L181
			// Currently, the skeleton does not use them, but you may change that.
			//
			// shape.mesh.material_ids[face]; // Materials are per-face. 
		}
	}


	//calculates the edge normals so i can find correct orthogonal vec for drawing wires
	for (auto& edge : geom.edgeDict) {

		//face normals
		glm::vec3 face1Normal = geom.faceDict[geom.halfEdgeDict[edge.second.initHEID].faceID].normal;
		glm::vec3 face2Normal = geom.faceDict[geom.halfEdgeDict[geom.halfEdgeDict[edge.second.initHEID].pairHEID].faceID].normal;

		glm::vec3 normal = glm::normalize((face1Normal + face2Normal) / float(2));

		//edge normal (might become obsolete)
		edge.second.normal = normal;

		//half edge normals
		geom.halfEdgeDict[edge.second.initHEID].normal = normal;
		geom.halfEdgeDict[geom.halfEdgeDict[edge.second.initHEID].pairHEID].normal = normal;
	}
	

	//face normals = cross two edges
	//then have to add the face normal to the vertex normals (weighted)



	//TODO: CLEAN UP, KEPT IN CASE NEEDED LATER
	// //calculate all new vertex normals based on weighted average of face normals
	// if (geom.normals.size() > 0) {
	// 	for (auto vertexInfo : geom.vertexDict) {

	// 		glm::vec3 weightedSumFaceNormals;
	// 		int neighbourCount = 0;

	// 		//for every neighbour (inner loop) -> do while from slides
	// 			//i need angle between (dan dm's) vec from
	// 				//vertexInfo.second.coords and geom.vertexDict[geom.halfEdgeDict[geom.halfEdgeDict[vertexInfo.second.heID].nextHEID].vertID].coords
	// 				//and vec from
	// 				//vertexInfo.second.coords and geom.vertexDict[geom.halfEdgeDict[geom.halfEdgeDict[geom.halfEdgeDict[vertexInfo.second.heID].nextHEID].nextHEID].vertID].coords
	// 			//multiplied by the face normal
	// 				//geom.faceDict[geom.halfEdgeDict[vertexInfo.second.heID].faceID].normal
	// 			//neighbourCount++;

	// 		halfEdgeInfo* e = &geom.halfEdgeDict[geom.halfEdgeDict[vertexInfo.second.heID].pairHEID];
	// 		halfEdgeInfo* e_not = e;

	// 		glm::vec3 currentPointCoords;
	// 		glm::vec3 otherPointCoords;

	// 		glm::vec3 line1;
	// 		glm::vec3 line2;

	// 		do {

	// 			//current point
	// 			currentPointCoords = vertexInfo.second.coords;

	// 			//next point to make the first line
	// 			otherPointCoords = geom.vertexDict[geom.halfEdgeDict[geom.halfEdgeDict[vertexInfo.second.heID].nextHEID].vertID].coords;
	// 			line1 = otherPointCoords - currentPointCoords;

	// 			//next next point to make the second line
	// 			otherPointCoords = geom.vertexDict[geom.halfEdgeDict[geom.halfEdgeDict[geom.halfEdgeDict[vertexInfo.second.heID].nextHEID].nextHEID].vertID].coords;
	// 			line2 = otherPointCoords - currentPointCoords;

	// 			//add to the weighted normals
	// 			weightedSumFaceNormals += glm::acos(glm::dot(line1, line2) / (glm::length(line1) * glm::length(line2))) * geom.faceDict[geom.halfEdgeDict[vertexInfo.second.heID].faceID].normal;

	// 			e = &geom.halfEdgeDict[geom.halfEdgeDict[e->pairHEID].nextHEID];

	// 			neighbourCount++;

	// 		}while (e != e_not);


	// 		//tada! per vertex normal
	// 		vertexInfo.second.normal = glm::normalize(weightedSumFaceNormals / float(neighbourCount));
	// 	}

	// }

	return geom;
}
