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

			// for (size_t v = 0; v < numFaceVerts; v++) {

			// 	//FIXME: in theory this makes sense, but havent tested to make sure math works
			// 		//have to do this here because i increase the heID in the other loop
			// 			//could maybe fix this by doing funky math on v when referencing a specific he, but not rn
			// 	geom.halfEdgeDict[halfEdgeUniqueID].nextHEID = halfEdgeUniqueID + (v+1)%numFaceVerts;
			// }

			// Loop over vertices in the face. Again, unless there's a bug with
			// the obj loader library or something, this *should* be 3 verts.
			for (size_t v = 0; v < numFaceVerts; v++) {

				//unique vertex id
				tinyobj::index_t idx = shape.mesh.indices[vertIndexOffset + v];
				int vertUniqueID = createUniqueVertID(idx.vertex_index, idx.normal_index, idx.texcoord_index);

				//next vertex vars
				tinyobj::index_t idxNext;
				int vertUniqueIDNext = 0;

				geom.vertexDict[vertUniqueID].heID = halfEdgeUniqueID;

				//using the first half edge to identify a face
				if (v == 0) {

					geom.faceDict[faceUniqueID].heID = halfEdgeUniqueID;
				}

				//doing the fixme math above in one loop instead of having dedicated loop
				if (v == numFaceVerts - 1) {

					geom.halfEdgeDict[halfEdgeUniqueID].nextHEID = halfEdgeUniqueID - v;

					//calculating the uniqueID of the connected to vertex (next one)
					idxNext = shape.mesh.indices[vertIndexOffset];	// +v - v
					vertUniqueIDNext = createUniqueVertID(idxNext.vertex_index, idxNext.normal_index, idxNext.texcoord_index);
					
				}else {

					geom.halfEdgeDict[halfEdgeUniqueID].nextHEID = halfEdgeUniqueID + 1;

					//calculating the uniqueID of the connected to vertex (next one)
					idxNext = shape.mesh.indices[vertIndexOffset + v + 1];
					vertUniqueIDNext = createUniqueVertID(idxNext.vertex_index, idxNext.normal_index, idxNext.texcoord_index);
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

				vertUniqueID++;
				halfEdgeUniqueID++;
			}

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
	return geom;
}
