#include <GL/glew.h>
#include <GL/freeglut.h>

#include "Mesh.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <map>

using namespace std;

Mesh::Mesh()
{
	vertNum = triNum = 0;
	vertices = NULL;
	indices = NULL;
	vNormals = NULL;
	textureCoords = NULL;
	vbo_id = nbo_id = ibo_id = tbo_id = 0;

	amb = diff = spec = vec3(0.5);
	shinness = 5.0f;

	viewMode = SHADED;
}

Mesh::~Mesh()
{
	//Don't forget to deallocate the buffer objects from the GPU when your program is shut down!
	glDeleteBuffers(1, &vbo_id);
	glDeleteBuffers(1, &nbo_id);
	glDeleteBuffers(1, &ibo_id);
	glDeleteBuffers(1, &tbo_id);
}


vec3 Mesh::setFaceNormal(vec3 v0, vec3 v1, vec3 v2)
{
	vec3 n = cross((v1 - v0), (v2 - v1));
	if (n.length() == 0)
		return vec3(0);
	return normalize(n);
}


void Mesh::loadFromOBJ(const char* fileName)
{
	struct Vertex {
		vec3 position;
		vec3 normal;
		vec2 uv;

		bool operator<(const Vertex& other) const {
			return memcmp(this, &other, sizeof(Vertex)) < 0;
		}
	};

	struct Face {
		int v[3];
		int t[3];
		int n[3];
	};

	vector<vec3> temp_positions;
	vector<vec2> temp_uvs;
	vector<vec3> temp_normals;
	vector<Face> temp_faces;

	ifstream fs(fileName);
	if (!fs.is_open()) {
		cerr << "Failed to open OBJ file: " << fileName << endl;
		return;
	}

	string line;
	while (getline(fs, line)) {
		stringstream ss(line);
		string type;
		ss >> type;

		if (type == "v") {
			vec3 p; ss >> p.x >> p.y >> p.z;
			temp_positions.push_back(p);
		}
		else if (type == "vt") {
			vec2 uv; ss >> uv.x >> uv.y;
			temp_uvs.push_back(uv);
		}
		else if (type == "vn") {
			vec3 n; ss >> n.x >> n.y >> n.z;
			temp_normals.push_back(n);
		}
		else if (type == "f") {
			Face f;
			for (int i = 0; i < 3; i++) {
				string vtn;
				ss >> vtn;
				sscanf_s(vtn.c_str(), "%d/%d/%d", &f.v[i], &f.t[i], &f.n[i]);
				f.v[i]--; f.t[i]--; f.n[i]--;
			}
			temp_faces.push_back(f);
		}
	}
	fs.close();

	// Map for unique vertex/uv/normal combinations
	map<Vertex, unsigned int> uniqueVerts;
	vector<float> verts;
	vector<float> norms;
	vector<float> uvs;
	vector<unsigned int> inds;

	for (auto& f : temp_faces) {
		for (int i = 0; i < 3; i++) {
			Vertex vert;
			vert.position = temp_positions[f.v[i]];
			vert.uv = temp_uvs[f.t[i]];
			vert.uv.y = 1.0f - vert.uv.y; // flip V
			vert.normal = (f.n[i] >= 0) ? temp_normals[f.n[i]] : vec3(0.0f);

			auto it = uniqueVerts.find(vert);
			unsigned int index;
			if (it == uniqueVerts.end()) {
				index = static_cast<unsigned int>(verts.size() / 3);
				verts.push_back(vert.position.x);
				verts.push_back(vert.position.y);
				verts.push_back(vert.position.z);

				norms.push_back(vert.normal.x);
				norms.push_back(vert.normal.y);
				norms.push_back(vert.normal.z);

				uvs.push_back(vert.uv.x);
				uvs.push_back(vert.uv.y);

				uniqueVerts[vert] = index;
			}
			else {
				index = it->second;
			}
			inds.push_back(index);
		}
	}

	vertNum = verts.size() / 3;
	triNum = inds.size() / 3;

	// allocate arrays
	vertices = new float[verts.size()];
	vNormals = new float[norms.size()];
	textureCoords = new float[uvs.size()];
	indices = new unsigned int[inds.size()];

	memcpy(vertices, verts.data(), verts.size() * sizeof(float));
	memcpy(vNormals, norms.data(), norms.size() * sizeof(float));
	memcpy(textureCoords, uvs.data(), uvs.size() * sizeof(float));
	memcpy(indices, inds.data(), inds.size() * sizeof(unsigned int));

	// Upload to GPU
	prepareBufferObjects();
}



void Mesh::prepareBufferObjects()
{
	// prepare VBO
	// generate a new VBO and get the associated ID
	glGenBuffers(1, &vbo_id);

	// bind VBO in order to use
	glBindBuffer(GL_ARRAY_BUFFER, vbo_id);

	// upload data to VBO - data went to GPU
	glBufferData(GL_ARRAY_BUFFER, sizeof(float)* vertNum * 3, vertices, GL_STATIC_DRAW);

	glBindBuffer(GL_ARRAY_BUFFER, 0); // clean up

	// it is safe to delete after copying data to VBO
	// for example, if vertices array was dynamically created, it is saft to call "delete [ ] vertices;"
	delete[] vertices;

	// repeat for vertex normal
	glGenBuffers(1, &nbo_id);
	glBindBuffer(GL_ARRAY_BUFFER, nbo_id);
	glBufferData(GL_ARRAY_BUFFER, sizeof(float) * vertNum * 3, vNormals, GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0); // clean up
	delete[] vNormals;

	//texture coordinates VBO
	glGenBuffers(1, &tbo_id);
	glBindBuffer(GL_ARRAY_BUFFER, tbo_id);
	glBufferData(GL_ARRAY_BUFFER, sizeof(float) * vertNum * 2, textureCoords, GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	delete[] textureCoords;

	// repeat for indices
	glGenBuffers(1, &ibo_id);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_id);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int)* triNum * 3, indices, GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); // clean up
	delete[] indices;
}
void Mesh::update()
{
	// we will use this for transformations later.... 
}

void Mesh::draw()
{
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();

	switch (viewMode) {

	case SHADED:
		drawShadedMesh();
		break;
	case SHADED_WITH_WIREFRAME:
		drawShadedMesh();
		drawWireframeMesh();
		break;

	default:
		break;
	}

	glPopMatrix();
}

void Mesh::drawShadedMesh()
{
	if (vertNum <= 0 && triNum <= 0)
		return;
    glUseProgram(0);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_LIGHTING);
	glEnable(GL_CULL_FACE);
	//glEnable(GL_POLYGON_OFFSET_FILL);
	//glPolygonOffset(1.0f, 1.0f);
	glPolygonMode(GL_FRONT, GL_FILL);

	glMaterialfv(GL_FRONT, GL_AMBIENT, value_ptr(amb));
	glMaterialfv(GL_FRONT, GL_DIFFUSE, value_ptr(diff));
	glMaterialfv(GL_FRONT, GL_SPECULAR, value_ptr(spec));
	glMaterialf(GL_FRONT, GL_SHININESS, shinness);

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();

	glBindBuffer(GL_ARRAY_BUFFER, vbo_id);
	glEnableClientState(GL_VERTEX_ARRAY);
	glVertexPointer(3, GL_FLOAT, 0, NULL);

	glBindBuffer(GL_ARRAY_BUFFER, nbo_id);
	glEnableClientState(GL_NORMAL_ARRAY);
	glNormalPointer(GL_FLOAT, 0, NULL);

	glEnable(GL_TEXTURE_2D);
	glBindBuffer(GL_ARRAY_BUFFER, tbo_id);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	glTexCoordPointer(2, GL_FLOAT, 0, NULL);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_id);
	glDrawElements(GL_TRIANGLES, triNum * 3, GL_UNSIGNED_INT, NULL);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	glPopMatrix();
	//glDisable(GL_POLYGON_OFFSET_FILL);
}

void Mesh::drawWireframeMesh()
{
	if (vertNum <= 0 && triNum <= 0)
		return;

    glUseProgram(0);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glDisable(GL_LIGHTING); // disable lighting so that it uses the default flat color for shading
	
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glColor3f(0.1f, 0.1f, 0.1f); 
	
	glBindBuffer(GL_ARRAY_BUFFER, vbo_id);
	glEnableClientState(GL_VERTEX_ARRAY);
	glVertexPointer(3, GL_FLOAT, 0, NULL);

	glBindBuffer(GL_ARRAY_BUFFER, nbo_id);
	glEnableClientState(GL_NORMAL_ARRAY);
	glNormalPointer(GL_FLOAT, 0, NULL);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_id);
	glDrawElements(GL_TRIANGLES, triNum * 3, GL_UNSIGNED_INT, NULL);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	glPopMatrix();
}
