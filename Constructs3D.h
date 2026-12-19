#pragma once

#include <GL/glew.h>
#include <SDL2/SDL_opengl.h>
#include <GL/gl.h>
#include "ArtificeShaderProgram.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <limits>
#include <vector>
#include <iostream>
#include <memory>
#include <cstdint>
#include <utility>
#include <array>
#include <algorithm>


typedef enum axis {
	X,
	Y,
	Z
} axis;

typedef enum orientation {
	NORTH,
	EAST,
	SOUTH,
	WEST,
	TOP,
	BOTTOM
} orientation;

typedef enum shapetype {
	RECTANGLE,
	CUBOID,
	CUBE,
	PYRAMID,
	ISOSCELES_TRIANGLE,
	EQUILATERAL_TRIANGLE,
	TRIANGULAR_PRISM,
	CIRCLE,
	CYLINDER
} shapetype;

enum class textureface { FRONT, BACK, TOP, BOTTOM, LEFT, RIGHT, SHAFT, COUNT };

struct FaceMaterialIds {
	GLuint texture = 0;
	GLuint lightmap = 0;
	GLuint normalmap = 0;
	GLuint displacementmap = 0;
};

inline textureface triangleTextureFace(shapetype type, std::size_t index)
{
	using face = textureface;
	switch (type)
	{
		case CUBE: {
			const face faces[] = {face::RIGHT, face::LEFT, face::TOP, face::BOTTOM, face::BACK, face::FRONT};
			return index < 12 ? faces[index / 2] : face::FRONT;
		}
		case CUBOID: {
			const face faces[] = {face::FRONT, face::RIGHT, face::BACK, face::LEFT, face::TOP, face::BOTTOM};
			return index < 12 ? faces[index / 2] : face::FRONT;
		}
		case PYRAMID: {
			const face faces[] = {face::BOTTOM, face::BOTTOM, face::FRONT, face::RIGHT, face::BACK, face::LEFT};
			return index < 6 ? faces[index] : face::FRONT;
		}
		case TRIANGULAR_PRISM: {
			const face faces[] = {face::FRONT, face::BACK, face::LEFT, face::LEFT, face::RIGHT, face::RIGHT, face::BOTTOM, face::BOTTOM};
			return index < 8 ? faces[index] : face::FRONT;
		}
		case CYLINDER: return index < 32 ? face::BACK : index < 64 ? face::FRONT : face::SHAFT;
		default: return face::FRONT;
	}
}

typedef struct matrix
{

	inline static glm::mat4 getIdMatrix()
	{
		glm::mat4 matId = { {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0} };
		matId[0][0] = 1.0f;
		matId[1][1] = 1.0f;
		matId[2][2] = 1.0f;
		matId[3][3] = 1.0f;
		return matId;
	}

	inline static glm::mat4 getTranslMatrix(float x, float y, float z)
	{
		glm::mat4 matTransl = { {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0} };
		matTransl[0][0] = 1.0f;
		matTransl[1][1] = 1.0f;
		matTransl[2][2] = 1.0f;
		matTransl[3][3] = 1.0f;
		matTransl[3][0] = x;
		matTransl[3][1] = y;
		matTransl[3][2] = z;
		return matTransl;
	}

	inline static glm::mat4 getRotMatrixX(float theta)
	{
		glm::mat4 matRotX = { {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0} };
		matRotX[0][0] = 1;
		matRotX[1][1] = cosf(theta * 0.5f);
		matRotX[1][2] = sinf(theta * 0.5f);
		matRotX[2][1] = -sinf(theta * 0.5f);
		matRotX[2][2] = cosf(theta * 0.5f);;
		matRotX[3][3] = 1;
		return matRotX;
	}

	inline static glm::mat4 getRotMatrixY(float theta)
	{
		glm::mat4 matRotY = { {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0} };
		matRotY[0][0] = cosf(theta);
		matRotY[0][2] = sinf(theta);
		matRotY[2][0] = -sinf(theta);
		matRotY[1][1] = 1.0f;
		matRotY[2][2] = cosf(theta);
		matRotY[3][3] = 1.0f;
		return matRotY;
	}

	inline static glm::mat4 getRotMatrixZ(float theta)
	{
		glm::mat4 matRotZ = { {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0} };
		matRotZ[0][0] = cosf(theta);
		matRotZ[0][1] = sinf(theta);
		matRotZ[1][0] = -sinf(theta);
		matRotZ[1][1] = cosf(theta);
		matRotZ[2][2] = 1;
		matRotZ[3][3] = 1;
		return matRotZ;
	}

} matrix;


typedef struct triangle
{
	glm::vec4 p[3] = { {0.0f, 0.0f, 0.0f, 0.0f},  {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f} }; //points
	glm::vec3 t[3] = { {0.0f, 0.0f, 0.0f},  {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f} }; //texture points

	unsigned char R = 255; unsigned char G = 255; unsigned char B = 255;

	float luminance = 0.0f;

	glm::vec3 tang;

	inline triangle operator+(const glm::vec4& in) {
		triangle out;
		out.luminance = luminance; out.R = R; out.G = G; out.B = B;
		out.t[0] = t[0]; out.t[1] = t[1]; out.t[2] = t[2];
		out.p[0] = p[0] + in; out.p[1] = p[1] + in; out.p[2] = p[2] + in;
		return out;
	}

	inline triangle operator-(const glm::vec4& in) {
		triangle out;
		out.luminance = luminance; out.R = R; out.G = G; out.B = B;
		out.t[0] = t[0]; out.t[1] = t[1]; out.t[2] = t[2];
		out.p[0] = p[0] - in; out.p[1] = p[1] - in; out.p[2] = p[2] - in;
		return out;
	}

	inline triangle operator*(const glm::vec4& in) {
		triangle out;
		out.luminance = luminance; out.R = R; out.G = G; out.B = B;
		out.t[0] = t[0]; out.t[1] = t[1]; out.t[2] = t[2];
		out.p[0] = p[0] * in; out.p[1] = p[1] * in; out.p[2] = p[2] * in;
		return out;
	}

	inline triangle operator*(const glm::mat4& in) {
		triangle out;
		out.luminance = luminance; out.R = R; out.G = G; out.B = B;
		out.t[0] = t[0]; out.t[1] = t[1]; out.t[2] = t[2];
		out.p[0] = p[0] * in; out.p[1] = p[1] * in; out.p[2] = p[2] * in;
		return out;
	}

	inline triangle operator/(const glm::vec4& in) {
		triangle out;
		out.luminance = luminance; out.R = R; out.G = G; out.B = B;
		out.t[0] = t[0]; out.t[1] = t[1]; out.t[2] = t[2];
		out.p[0] = p[0] / in; out.p[1] = p[1] / in; out.p[2] = p[2] / in;
		return out;
	}

	inline float area()
	{
		//area = [ x1(y2 – y3) + x2(y3 – y1) + x3(y1-y2)]/2
		return std::abs( ( p[0].x * ( p[1].y - p[2].y ) + p[1].x * ( p[2].y - p[0].y ) + p[2].x * ( p[0].y - p[1].y ) ) / 2.0f );
	}

	bool contains(glm::vec4 point)
	{
		//calculate area of triangle ABC
		float ABC_area = area();

		triangle PBC{ point, p[1], p[2] };

		//calculate area of triangle PBC 
		float PBC_area = PBC.area();

		triangle PAC{ p[0], point, p[2] };
		
		//calculate area of triangle PAC
		float PAC_area = PAC.area();

		triangle PAB{ p[0], p[1], point };
		
		//calculate area of triangle PAB
		float PAB_area = PAB.area();

		//check if sum of A1, A2 and A3 is same as A
		//return (ABC_area == PBC_area + PAC_area + PAB_area);
		return std::abs(ABC_area - PBC_area - PAC_area - PAB_area) < 0.0001f;
	}

	glm::vec3 calcTangent() {
		glm::vec3 edge1 = p[1] - p[0];
		glm::vec3 edge2 = p[2] - p[0];
		glm::vec2 deltaUV1 = t[1] - t[0];
		glm::vec2 deltaUV2 = t[2] - t[0];
		float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);
		tang.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
		tang.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
		tang.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);
		return tang;
	}

} triangle;

typedef struct shape
{
	public:

		glm::vec4 p = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);
		float thetaRotX = 0.0f;
		float thetaRotY = 0.0f;
		float thetaRotZ = 0.0f;
		std::vector<triangle> triangles;
		shapetype type;
		glm::mat4 rotationMatrix = glm::mat4(1.0f);

		shape(float thetaRotationX = 0.0f, float thetaRotationY = 0.0f,float thetaRotationZ = 0.0f)
		: thetaRotX(thetaRotationX), thetaRotY(thetaRotationY), thetaRotZ(thetaRotationZ) {
			rotationMatrix = glm::rotate(rotationMatrix, thetaRotX, glm::vec3(1.0f, 0.0f, 0.0f));
			rotationMatrix = glm::rotate(rotationMatrix, thetaRotY, glm::vec3(0.0f, 1.0f, 0.0f));
			rotationMatrix = glm::rotate(rotationMatrix, thetaRotZ, glm::vec3(0.0f, 0.0f, 1.0f));
		}

		shape(shape& s) : thetaRotX(s.thetaRotX), thetaRotY(s.thetaRotY), thetaRotZ(s.thetaRotZ), triangles(s.triangles), rotationMatrix(s.rotationMatrix) {}

		void rotate(float thetaRotationX, float thetaRotationY,float thetaRotationZ) {
			thetaRotX = thetaRotationX; thetaRotY = thetaRotationY; thetaRotZ = thetaRotationZ;
			rotationMatrix = glm::mat4(1.0f);
			rotationMatrix = glm::rotate(rotationMatrix, thetaRotX, glm::vec3(1.0f, 0.0f, 0.0f));
			rotationMatrix = glm::rotate(rotationMatrix, thetaRotY, glm::vec3(0.0f, 1.0f, 0.0f));
			rotationMatrix = glm::rotate(rotationMatrix, thetaRotZ, glm::vec3(0.0f, 0.0f, 1.0f));
		}

	private:

		virtual inline void toTriangles() = 0;

} shape;


typedef struct rectangle : public shape
{
	public:

		float w; float h; //width along x, height along y

		rectangle(float width, float height, float thetaRotationX = 0.0f, float thetaRotationY = 0.0f,float thetaRotationZ = 0.0f)
		: w(width), h(height), shape(thetaRotationX, thetaRotationY, thetaRotationZ)
		{
			toTriangles();
			type = shapetype::RECTANGLE;
		}

	private:

		inline void toTriangles() override {
			//CCW WINDING ORDER
			// 1: (0,1) ┌─────┐ 2: (1,1)
			//          │   / │
			//          │  /  │
			//          │ /   │
			// 3: (0,0) └─────┘ (1,0)
			triangle tri1{ { {p.x, p.y + h, p.z, 1.0f}, {p.x + w, p.y + h, p.z, 1.0f}, {p.x + w, p.y, p.z, 1.0f} }, { {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			triangle tri2{ { {p.x, p.y + h, p.z, 1.0f}, {p.x + w, p.y, p.z, 1.0f},     {p.x, p.y, p.z, 1.0f} },     { {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f, 1.0f} } };
			tri1.calcTangent(); tri2.calcTangent();
			triangles.push_back(tri1);
			triangles.push_back(tri2);
		}

} rectangle;


typedef struct cuboid : public shape
{
	public:

		float w; float h; float d;  //width along x, height along y, depth along z

		cuboid(float width, float height, float depth, float thetaRotationX = 0.0f, float thetaRotationY = 0.0f,float thetaRotationZ = 0.0f)
		: w(width), h(height), d(depth), shape(thetaRotationX, thetaRotationY, thetaRotationZ)
		{
			toTriangles();
			type = shapetype::CUBOID;
		}

	private:

		inline void toTriangles() override {
			//ALWAYS CCW WINDING ORDER - SEE COMMENTS ABOVE FOR RECTANGLE
			//SOUTH
			triangle south1{ { {p.x + w, p.y + h, p.z + d, 1.0f}, {p.x, p.y + h, p.z + d, 1.0f}, {p.x + w, p.y, p.z + d, 1.0f} },    { {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			triangle south2{ { {p.x, p.y + h, p.z + d, 1.0f},     {p.x, p.y, p.z + d, 1.0f},     {p.x + w, p.y, p.z + d, 1.0f} },    { {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			south1.calcTangent(); south2.calcTangent();
			triangles.push_back(south1);
			triangles.push_back(south2);
			//EAST
			triangle east1{ { {p.x + w, p.y + h, p.z, 1.0f}, {p.x + w, p.y + h, p.z + d, 1.0f }, {p.x + w, p.y, p.z + d, 1.0f} },    { {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 1.0f} } };
			triangle east2{ { {p.x + w, p.y + h, p.z, 1.0f}, {p.x + w, p.y, p.z + d, 1.0f },     {p.x + w, p.y, p.z, 1.0f} },        { {1.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			east1.calcTangent(); east2.calcTangent();
			triangles.push_back(east1);
			triangles.push_back(east2);
			//NORTH
			triangle north1{ { {p.x, p.y + h, p.z, 1.0f}, {p.x + w, p.y + h, p.z, 1.0f}, {p.x + w, p.y, p.z, 1.0f} }, { {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 1.0f} } };
			triangle north2{ { {p.x, p.y + h, p.z, 1.0f}, {p.x + w, p.y, p.z, 1.0f},     {p.x, p.y, p.z, 1.0f} },     { {1.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			north1.calcTangent(); north2.calcTangent();
			triangles.push_back(north1);
			triangles.push_back(north2);
			//WEST
			triangle west1{ { {p.x, p.y + h, p.z + d, 1.0f}, {p.x, p.y + h, p.z, 1.0f}, {p.x, p.y, p.z + d, 1.0f} }, { {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			triangle west2{ { {p.x, p.y, p.z + d, 1.0f},     {p.x, p.y + h, p.z, 1.0f}, {p.x, p.y, p.z, 1.0f} },     { {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 1.0f} } };
			west1.calcTangent(); west2.calcTangent();
			triangles.push_back(west1);
			triangles.push_back(west2);
			//TOP
			triangle top1{ { {p.x, p.y + h, p.z + d, 1.0f},     {p.x + w, p.y + h, p.z + d, 1.0f}, {p.x, p.y + h, p.z, 1.0f} },    { {0.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 1.0f} } };
			triangle top2{ { {p.x + w, p.y + h, p.z + d, 1.0f}, {p.x + w, p.y + h, p.z, 1.0f},     {p.x, p.y + h, p.z, 1.0f} },    { {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f} } };
			top1.calcTangent(); top2.calcTangent();
			triangles.push_back(top1);
			triangles.push_back(top2);
			//BOTTOM
			triangle bottom1{ { {p.x, p.y, p.z, 1.0f}, {p.x + w, p.y, p.z + d, 1.0f}, {p.x, p.y, p.z + d, 1.0f} },     { {0.0f, 1.0f, 1.0f}, {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f} } };
			triangle bottom2{ { {p.x, p.y, p.z, 1.0f}, {p.x + w, p.y, p.z, 1.0f},     {p.x + w, p.y, p.z + d, 1.0f} }, { {0.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f, 1.0f} } };
			bottom1.calcTangent(); bottom2.calcTangent();
			triangles.push_back(bottom1);
			triangles.push_back(bottom2);
		}

} cuboid;


typedef struct cube : public shape
{
	public:

		float size; //width along x, height along y, depth along z
		
		cube(float size, float thetaRotationX = 0.0f, float thetaRotationY = 0.0f,float thetaRotationZ = 0.0f)
		: size(size), shape(thetaRotationX, thetaRotationY, thetaRotationZ)
		{
			toTriangles();
			type = shapetype::CUBE;
		}

	private:

		inline void toTriangles() override {
			float s = size / 2.0f;
			//ALWAYS CCW WINDING ORDER - SEE COMMENTS ABOVE FOR RECTANGLE
			//RIGHT - EAST
			triangle east1{ { {p.x + s, p.y - s, p.z + s, 1.0f}, {p.x + s, p.y + s, p.z - s, 1.0f}, {p.x + s, p.y + s, p.z + s, 1.0f} },    { {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f, 1.0f} } };
			triangle east2{ { {p.x + s, p.y - s, p.z + s, 1.0f}, {p.x + s, p.y - s, p.z - s, 1.0f}, {p.x + s, p.y + s, p.z - s, 1.0f} },    { {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			east1.calcTangent(); east2.calcTangent();
			triangles.push_back(east1);
			triangles.push_back(east2);
			//LEFT - WEST
			triangle west1{ { {p.x - s, p.y - s, p.z - s, 1.0f}, {p.x - s, p.y + s, p.z + s, 1.0f}, {p.x - s, p.y + s, p.z - s, 1.0f}, },    { {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f, 1.0f} } };
			triangle west2{ { {p.x - s, p.y - s, p.z - s, 1.0f}, {p.x - s, p.y - s, p.z + s, 1.0f}, {p.x - s, p.y + s, p.z + s, 1.0f}, },    { {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			west1.calcTangent(); west2.calcTangent();
			triangles.push_back(west1);
			triangles.push_back(west2);
			//TOP
			triangle top1{ { {p.x - s, p.y + s, p.z - s, 1.0f}, {p.x - s, p.y + s, p.z + s, 1.0f}, {p.x + s, p.y + s, p.z - s, 1.0f} },    { {0.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			triangle top2{ { {p.x - s, p.y + s, p.z + s, 1.0f}, {p.x + s, p.y + s, p.z + s, 1.0f}, {p.x + s, p.y + s, p.z - s, 1.0f} },    { {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			top1.calcTangent(); top2.calcTangent();
			triangles.push_back(top1);
			triangles.push_back(top2);
			//BOTTOM
			triangle bottom1{ { {p.x - s, p.y - s, p.z - s, 1.0f}, {p.x + s, p.y - s, p.z - s, 1.0f}, {p.x + s, p.y - s, p.z + s, 1.0f} },    { {0.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f, 1.0f} } };
			triangle bottom2{ { {p.x - s, p.y - s, p.z - s, 1.0f}, {p.x + s, p.y - s, p.z + s, 1.0f}, {p.x - s, p.y - s, p.z + s, 1.0f} },    { {0.0f, 1.0f, 1.0f}, {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f} } };
			bottom1.calcTangent(); bottom2.calcTangent();
			triangles.push_back(bottom1);
			triangles.push_back(bottom2);
			//BACK
			triangle back1{ { {p.x - s, p.y - s, p.z - s, 1.0f}, {p.x - s, p.y + s, p.z - s, 1.0f}, {p.x + s, p.y + s, p.z - s, 1.0f} },    { {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			triangle back2{ { {p.x - s, p.y - s, p.z - s, 1.0f}, {p.x + s, p.y + s, p.z - s, 1.0f}, {p.x + s, p.y - s, p.z - s, 1.0f} },    { {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f, 1.0f} } };
			back1.calcTangent(); back2.calcTangent();
			triangles.push_back(back1);
			triangles.push_back(back2);
			//FRONT
			triangle front1{ { {p.x - s, p.y + s, p.z + s, 1.0f}, {p.x - s, p.y - s, p.z + s, 1.0f}, {p.x + s, p.y + s, p.z + s, 1.0f} },    { {0.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			triangle front2{ { {p.x - s, p.y - s, p.z + s, 1.0f}, {p.x + s, p.y - s, p.z + s, 1.0f}, {p.x + s, p.y + s, p.z + s, 1.0f} },    { {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f} } };
			front1.calcTangent(); front2.calcTangent();
			triangles.push_back(front1);
			triangles.push_back(front2);
			for (std::size_t index : {0u, 1u, 2u, 3u, 4u, 5u, 8u, 9u, 10u, 11u}) {
				for (auto& texcoord : triangles[index].t) texcoord.y = 1.0f - texcoord.y;
				triangles[index].calcTangent();
			}
		}

} cube;


typedef struct pyramid : public shape
{
	public:

		float w; float h; float d;

		pyramid(float width, float height, float depth, float thetaRotationX = 0.0f, float thetaRotationY = 0.0f, float thetaRotationZ = 0.0f)
		: w(width), h(height), d(depth), shape(thetaRotationX, thetaRotationY, thetaRotationZ)
		{
			toTriangles();
			type = shapetype::PYRAMID;
		}

	private:

		inline void toTriangles() override
		{
			float halfWidth = w / 2.0f;
			float halfHeight = h / 2.0f;
			float halfDepth = d / 2.0f;
			glm::vec4 southWest = {p.x - halfWidth, p.y - halfHeight, p.z + halfDepth, 1.0f};
			glm::vec4 southEast = {p.x + halfWidth, p.y - halfHeight, p.z + halfDepth, 1.0f};
			glm::vec4 northEast = {p.x + halfWidth, p.y - halfHeight, p.z - halfDepth, 1.0f};
			glm::vec4 northWest = {p.x - halfWidth, p.y - halfHeight, p.z - halfDepth, 1.0f};
			glm::vec4 apex = {p.x, p.y + halfHeight, p.z, 1.0f};

			triangle base1{southWest, northWest, southEast, {{0, 0, 1}, {0, 1, 1}, {1, 0, 1}}};
			triangle base2{southEast, northWest, northEast, {{1, 0, 1}, {0, 1, 1}, {1, 1, 1}}};
			triangle south{southWest, southEast, apex, {{0, 1, 1}, {1, 1, 1}, {0.5f, 0, 1}}};
			triangle east{southEast, northEast, apex, {{0, 1, 1}, {1, 1, 1}, {0.5f, 0, 1}}};
			triangle north{northEast, northWest, apex, {{0, 1, 1}, {1, 1, 1}, {0.5f, 0, 1}}};
			triangle west{northWest, southWest, apex, {{0, 1, 1}, {1, 1, 1}, {0.5f, 0, 1}}};
			base1.calcTangent(); base2.calcTangent(); south.calcTangent(); east.calcTangent(); north.calcTangent(); west.calcTangent();
			triangles = {base1, base2, south, east, north, west};
		}

} pyramid;


typedef struct isoscelesTriangle : public shape
{
	public:

		float baseWidth;
		float altitude;

		isoscelesTriangle(float base, float height, float thetaRotationX = 0.0f, float thetaRotationY = 0.0f, float thetaRotationZ = 0.0f)
		: baseWidth(base), altitude(height), shape(thetaRotationX, thetaRotationY, thetaRotationZ)
		{
			toTriangles();
			type = shapetype::ISOSCELES_TRIANGLE;
		}

	private:

		inline void toTriangles() override
		{
			triangle face{
				glm::vec4(p.x, p.y, p.z, 1.0f),
				glm::vec4(p.x + baseWidth, p.y, p.z, 1.0f),
				glm::vec4(p.x + baseWidth / 2.0f, p.y + altitude, p.z, 1.0f)
			};
			face.t[0] = {0.0f, 1.0f, 1.0f};
			face.t[1] = {1.0f, 1.0f, 1.0f};
			face.t[2] = {0.5f, 0.0f, 1.0f};
			face.calcTangent();
			triangles = {face};
		}

} isoscelesTriangle;


typedef struct equilateralTriangle : public isoscelesTriangle
{
	public:

		equilateralTriangle(float side, float thetaRotationX = 0.0f, float thetaRotationY = 0.0f, float thetaRotationZ = 0.0f)
		: isoscelesTriangle(side, side * std::sqrt(3.0f) / 2.0f, thetaRotationX, thetaRotationY, thetaRotationZ)
	{
		type = shapetype::EQUILATERAL_TRIANGLE;
	}

} equilateralTriangle;


typedef struct triangularPrism : public shape
{
	public:

		float w;
		float h;
		float d;

		triangularPrism(float width, float height, float depth, float thetaRotationX = 0.0f, float thetaRotationY = 0.0f, float thetaRotationZ = 0.0f)
		: w(width), h(height), d(depth), shape(thetaRotationX, thetaRotationY, thetaRotationZ)
		{
			toTriangles();
			type = shapetype::TRIANGULAR_PRISM;
		}

	private:

		inline void toTriangles() override
		{
			glm::vec4 frontLeft = {p.x, p.y, p.z + d, 1.0f};
			glm::vec4 frontRight = {p.x + w, p.y, p.z + d, 1.0f};
			glm::vec4 frontApex = {p.x + w / 2.0f, p.y + h, p.z + d, 1.0f};
			glm::vec4 backLeft = {p.x, p.y, p.z, 1.0f};
			glm::vec4 backRight = {p.x + w, p.y, p.z, 1.0f};
			glm::vec4 backApex = {p.x + w / 2.0f, p.y + h, p.z, 1.0f};

			triangle front1{frontLeft, frontRight, frontApex, {{0, 1, 1}, {1, 1, 1}, {0.5f, 0, 1}}};
			triangle back1{backRight, backLeft, backApex, {{1, 1, 1}, {0, 1, 1}, {0.5f, 0, 1}}};
			triangle left1{frontLeft, backApex, backLeft, {{0, 1, 1}, {1, 0, 1}, {1, 1, 1}}};
			triangle left2{frontLeft, frontApex, backApex, {{0, 1, 1}, {0, 0, 1}, {1, 0, 1}}};
			triangle right1{frontRight, backApex, frontApex, {{0, 1, 1}, {1, 0, 1}, {0, 0, 1}}};
			triangle right2{frontRight, backRight, backApex, {{0, 1, 1}, {1, 1, 1}, {1, 0, 1}}};
			triangle bottom1{frontLeft, backRight, frontRight, {{0, 0, 1}, {1, 1, 1}, {1, 0, 1}}};
			triangle bottom2{frontLeft, backLeft, backRight, {{0, 0, 1}, {0, 1, 1}, {1, 1, 1}}};

			front1.calcTangent(); back1.calcTangent(); left1.calcTangent(); left2.calcTangent();
			right1.calcTangent(); right2.calcTangent(); bottom1.calcTangent(); bottom2.calcTangent();
			triangles = {front1, back1, left1, left2, right1, right2, bottom1, bottom2};
		}

} triangularPrism;


typedef struct circle : public shape
{
	public:

		static constexpr unsigned int SIDES = 32;
		float radius;

		circle(float radius, float thetaRotationX = 0.0f, float thetaRotationY = 0.0f, float thetaRotationZ = 0.0f)
		: radius(radius), shape(thetaRotationX, thetaRotationY, thetaRotationZ)
		{
			toTriangles();
			type = shapetype::CIRCLE;
		}

	private:

		inline void toTriangles() override
		{
			const float pi = std::acos(-1.0f);
			for (unsigned int side = 0; side < SIDES; ++side)
			{
				float angle1 = 2.0f * pi * side / SIDES;
				float angle2 = 2.0f * pi * (side + 1) / SIDES;
				glm::vec4 center = glm::vec4(p.x, p.y, p.z, 1.0f);
				glm::vec4 edge1 = glm::vec4(p.x + radius * std::cos(angle1), p.y + radius * std::sin(angle1), p.z, 1.0f);
				glm::vec4 edge2 = glm::vec4(p.x + radius * std::cos(angle2), p.y + radius * std::sin(angle2), p.z, 1.0f);

				triangle face{center, edge1, edge2, {
					{0.5f, 0.5f, 1.0f},
					{0.5f + 0.5f * std::cos(angle1), 0.5f - 0.5f * std::sin(angle1), 1.0f},
					{0.5f + 0.5f * std::cos(angle2), 0.5f - 0.5f * std::sin(angle2), 1.0f}
				}};
				face.calcTangent();
				triangles.push_back(face);
			}
		}

} circle;


typedef struct cylinder : public shape
{
	public:

		static constexpr unsigned int SIDES = 32;
		float radius;
		float height;

		cylinder(float radius, float height, float thetaRotationX = 0.0f, float thetaRotationY = 0.0f, float thetaRotationZ = 0.0f)
		: radius(radius), height(height), shape(thetaRotationX, thetaRotationY, thetaRotationZ)
		{
			toTriangles();
			type = shapetype::CYLINDER;
		}

	private:

		inline void toTriangles() override
		{
			const float pi = std::acos(-1.0f);
			std::vector<triangle> bottomFaces;
			std::vector<triangle> topFaces;
			std::vector<triangle> sideFaces;
			for (unsigned int side = 0; side < SIDES; ++side)
			{
				float angle1 = 2.0f * pi * side / SIDES;
				float angle2 = 2.0f * pi * (side + 1) / SIDES;
				glm::vec4 bottomCenter = glm::vec4(p.x, p.y, p.z, 1.0f);
				glm::vec4 topCenter = glm::vec4(p.x, p.y, p.z + height, 1.0f);
				glm::vec4 bottom1 = glm::vec4(p.x + radius * std::cos(angle1), p.y + radius * std::sin(angle1), p.z, 1.0f);
				glm::vec4 bottom2 = glm::vec4(p.x + radius * std::cos(angle2), p.y + radius * std::sin(angle2), p.z, 1.0f);
				glm::vec4 top1 = glm::vec4(p.x + radius * std::cos(angle1), p.y + radius * std::sin(angle1), p.z + height, 1.0f);
				glm::vec4 top2 = glm::vec4(p.x + radius * std::cos(angle2), p.y + radius * std::sin(angle2), p.z + height, 1.0f);

				triangle bottomFace{bottomCenter, bottom2, bottom1, {{0.5f, 0.5f, 1}, {0.5f + 0.5f * std::cos(angle2), 0.5f - 0.5f * std::sin(angle2), 1}, {0.5f + 0.5f * std::cos(angle1), 0.5f - 0.5f * std::sin(angle1), 1}}};
				triangle topFace{topCenter, top1, top2, {{0.5f, 0.5f, 1}, {0.5f + 0.5f * std::cos(angle1), 0.5f - 0.5f * std::sin(angle1), 1}, {0.5f + 0.5f * std::cos(angle2), 0.5f - 0.5f * std::sin(angle2), 1}}};
				float u1 = (float)side / SIDES;
				float u2 = (float)(side + 1) / SIDES;
				triangle side1{bottom1, bottom2, top2, {{u1, 1, 1}, {u2, 1, 1}, {u2, 0, 1}}};
				triangle side2{bottom1, top2, top1, {{u1, 1, 1}, {u2, 0, 1}, {u1, 0, 1}}};

				bottomFace.calcTangent(); topFace.calcTangent(); side1.calcTangent(); side2.calcTangent();
				bottomFaces.push_back(bottomFace);
				topFaces.push_back(topFace);
				sideFaces.push_back(side1);
				sideFaces.push_back(side2);
			}
			triangles.reserve(bottomFaces.size() + topFaces.size() + sideFaces.size());
			triangles.insert(triangles.end(), bottomFaces.begin(), bottomFaces.end());
			triangles.insert(triangles.end(), topFaces.begin(), topFaces.end());
			triangles.insert(triangles.end(), sideFaces.begin(), sideFaces.end());
		}

} cylinder;


typedef struct mesh
{
	shapetype shape;
	std::vector<triangle> tris;

} mesh;

typedef struct boundingbox
{
	float minX = 0.0f; float maxX = 0.0f;
	float minY = 0.0f; float maxY = 0.0f;
	float minZ = 0.0f; float maxZ = 0.0f;
} boundingbox;


typedef struct model {

	public:

		uint64_t id;
		uint64_t compoundModelId = 0;
		// Outer-to-inner pairs of compound model ID and whether this part is its head.
		std::vector<std::pair<uint64_t, bool>> compoundModelAncestry;
		std::vector<glm::vec3> compoundReferenceScales;
		std::vector<glm::vec3> compoundReferenceRotations;
		std::vector<glm::vec3> compoundReferencePositions;
		bool readOnlyModelReference = false;
		bool isRootModel = false; // for compound models, a root compound model is not contained by any other compound model
		std::shared_ptr<model> rootModel = nullptr; // for compound models, points to the root compound model
		bool isHeadModel = false; // for compound models, a head model is the first model contained
		std::shared_ptr<model> headModel = nullptr; // for compound models, points to the head model
		uint64_t sn;
		std::string texture;
		std::string cylinderFrontTexture;
		std::string cylinderBackTexture;
		std::array<std::string, static_cast<std::size_t>(textureface::COUNT)> faceTextures;
		glm::vec3 position;
		glm::vec3 localOffset = glm::vec3(0.0f, 0.0f, 0.0f);
		bool isSolid = true;
		mesh modelMesh;

		bool inFocus = false;
		float distance;
		bool isInDOF = true;
		bool isInFOV = true;
		bool removeFlag = false;
		bool isCovered = false;
		bool isTouched = false;
		boundingbox bbox;
		glm::mat4 modelMatrix = glm::mat4(1.0f);
		glm::mat4 rotationMatrix = glm::mat4(1.0f);
		glm::mat4 compoundLocalMatrix = glm::mat4(1.0f);
		bool hasCompoundLocalMatrix = false;
		glm::vec3 headModelScale = glm::vec3(1.0f);
		glm::mat4 headShapeRotation = glm::mat4(1.0f);

		unsigned short frameIndex = 0;
		unsigned short frameRows = 1;
		unsigned short frameCols = 1;

		float speed = 0.0f;
		glm::vec3 velocity = glm::vec3(0.0f, 0.0f, 0.0f);
		glm::vec3 angVelocity = glm::vec3(0.0f, 0.0f, 0.0f);
		float invInertia = 0.0f;
		float mass = 1.0f;

		glm::vec3 front = glm::vec3(0.0, 1.0, 0.0);
		float highestY = 0.0f;
		float lowestY = 0.0f;
		uint64_t ignoreForCycles = 0;

		model() {}

		model(uint64_t id, uint64_t sn, std::string texture, glm::vec3 position, mesh modelMesh, bool isSolid = true)
		: id(id), sn(sn), texture(texture), position(position), modelMesh(modelMesh), isSolid(isSolid) {}

		model(uint64_t id, uint64_t sn, std::string texture, glm::vec3 position, shape& shape, bool isSolid = true)
		: id(id), sn(sn), texture(texture), cylinderFrontTexture(texture), cylinderBackTexture(texture), position(position), isSolid(isSolid)
		{
			modelMesh.tris = shape.triangles;
			modelMesh.shape = shape.type;
			rotationMatrix = shape.rotationMatrix;
		}

		virtual void render(ArtificeShaderProgram* geometryShader, GLuint gVAO, GLuint gIBO, GLuint textureId, GLuint lightmapId, GLuint normalmapId, GLuint displacementmapId,
			GLuint cylinderFrontTextureId = 0, GLuint cylinderBackTextureId = 0,
			const std::array<FaceMaterialIds, static_cast<std::size_t>(textureface::COUNT)>* faceMaterials = nullptr)
		{
			if ((modelMesh.shape == shapetype::RECTANGLE || modelMesh.shape == shapetype::ISOSCELES_TRIANGLE || modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE || modelMesh.shape == shapetype::CIRCLE) && glIsEnabled(GL_CULL_FACE)) {
				glDisable(GL_CULL_FACE);
			}
			// std::cout << "rendering model" << std::endl;
			geometryShader->bind();
			geometryShader->setInt("material.diffuseTexture", 0);
			geometryShader->setInt("material.lightmap", 1);
			geometryShader->setInt("material.normalmap", 2);
			geometryShader->setInt("material.displacementmap", 3);
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, textureId);
			
			geometryShader->setBool("material.existsLightmap", lightmapId > 0);
			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, lightmapId);

			geometryShader->setBool("material.existsNormalmap", normalmapId > 0);
			glActiveTexture(GL_TEXTURE2);
			glBindTexture(GL_TEXTURE_2D, normalmapId);

			geometryShader->setBool("material.existsDisplacementmap", displacementmapId > 0);
			glActiveTexture(GL_TEXTURE3);
			glBindTexture(GL_TEXTURE_2D, displacementmapId);

			geometryShader->setMat4("model", this->modelMatrix);
			geometryShader->setInt("frameIndex", this->frameIndex);
			geometryShader->setInt("frameRows", this->frameRows);
			geometryShader->setInt("frameCols", this->frameCols);

			glBindVertexArray(gVAO);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gIBO);
			if (faceMaterials != nullptr)
			{
				for (std::size_t first = 0; first < modelMesh.tris.size(); )
				{
					textureface face = triangleTextureFace(modelMesh.shape, first);
					std::size_t end = first + 1;
					while (end < modelMesh.tris.size() && triangleTextureFace(modelMesh.shape, end) == face) ++end;
					const FaceMaterialIds& material = (*faceMaterials)[static_cast<std::size_t>(face)];
					if (modelMesh.shape == shapetype::CUBE && material.texture == 0) { first = end; continue; }
					geometryShader->setBool("material.existsLightmap", material.lightmap > 0);
					geometryShader->setBool("material.existsNormalmap", material.normalmap > 0);
					geometryShader->setBool("material.existsDisplacementmap", material.displacementmap > 0);
					glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, material.texture);
					glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, material.lightmap);
					glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, material.normalmap);
					glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, material.displacementmap);
					glDrawElements(GL_TRIANGLES, (end - first) * 3, GL_UNSIGNED_INT, (void*)((this->sn + first * 3) * sizeof(GL_UNSIGNED_INT)));
					first = end;
				}
			}
			else if (modelMesh.shape == shapetype::CYLINDER)
			{
				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_2D, cylinderBackTextureId);
				glDrawElements(GL_TRIANGLES, 32 * 3, GL_UNSIGNED_INT, (void*)((this->sn) * sizeof(GL_UNSIGNED_INT)));
				glBindTexture(GL_TEXTURE_2D, cylinderFrontTextureId);
				glDrawElements(GL_TRIANGLES, 32 * 3, GL_UNSIGNED_INT, (void*)((this->sn + 32 * 3) * sizeof(GL_UNSIGNED_INT)));
				glBindTexture(GL_TEXTURE_2D, textureId);
				glDrawElements(GL_TRIANGLES, 64 * 3, GL_UNSIGNED_INT, (void*)((this->sn + 64 * 3) * sizeof(GL_UNSIGNED_INT)));
			}
			else
			{
				glDrawElements(GL_TRIANGLES, this->modelMesh.tris.size() * 3, GL_UNSIGNED_INT, (void*)(( this->sn ) * sizeof(GL_UNSIGNED_INT)));
			}
			glBindVertexArray(0);
			if ((modelMesh.shape == shapetype::RECTANGLE || modelMesh.shape == shapetype::ISOSCELES_TRIANGLE || modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE || modelMesh.shape == shapetype::CIRCLE) && !glIsEnabled(GL_CULL_FACE)) {
				glEnable(GL_CULL_FACE);
			}
		}

		bool hasFaceTextures() const {
			return std::any_of(faceTextures.begin(), faceTextures.end(), [](const std::string& value) { return !value.empty(); });
		}

		void rotate(float thetaRotationX, float thetaRotationY, float thetaRotationZ) {
			rotationMatrix = glm::mat4(1.0f);
			rotationMatrix = glm::rotate(rotationMatrix, thetaRotationX, glm::vec3(1.0f, 0.0f, 0.0f));
			rotationMatrix = glm::rotate(rotationMatrix, thetaRotationY, glm::vec3(0.0f, 1.0f, 0.0f));
			rotationMatrix = glm::rotate(rotationMatrix, thetaRotationZ, glm::vec3(0.0f, 0.0f, 1.0f));
		}

		virtual void scale(float width, float height, float depth) {
			if (modelMesh.shape == shapetype::RECTANGLE) {
				rectangle rectangle(width, height, 0.0f, 0.0f, 0.0f);
				modelMesh.tris = rectangle.triangles;
			}else if (modelMesh.shape == shapetype::CUBOID) {
				cuboid cuboid(width, height, depth, 0.0f, 0.0f, 0.0f);
				modelMesh.tris = cuboid.triangles;
			}else if (modelMesh.shape == shapetype::PYRAMID) {
				pyramid pyramid(width, height, depth, 0.0f, 0.0f, 0.0f);
				modelMesh.tris = pyramid.triangles;
			}else if (modelMesh.shape == shapetype::ISOSCELES_TRIANGLE) {
				isoscelesTriangle triangle(width, height, 0.0f, 0.0f, 0.0f);
				modelMesh.tris = triangle.triangles;
			}else if (modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE) {
				equilateralTriangle triangle(width, 0.0f, 0.0f, 0.0f);
				modelMesh.tris = triangle.triangles;
			}else if (modelMesh.shape == shapetype::TRIANGULAR_PRISM) {
				triangularPrism prism(width, height, depth, 0.0f, 0.0f, 0.0f);
				modelMesh.tris = prism.triangles;
			}else if (modelMesh.shape == shapetype::CIRCLE) {
				circle circle(width * 0.5f, 0.0f, 0.0f, 0.0f);
				modelMesh.tris = circle.triangles;
			}else if (modelMesh.shape == shapetype::CYLINDER) {
				cylinder cylinder(width * 0.5f, depth, 0.0f, 0.0f, 0.0f);
				modelMesh.tris = cylinder.triangles;
			}
		}

		float getWidth() {
			if (modelMesh.tris.empty()) return 0.0f;
			glm::vec4 pt[3];
			if (modelMesh.shape == shapetype::TRIANGULAR_PRISM || modelMesh.shape == shapetype::ISOSCELES_TRIANGLE || modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE || modelMesh.shape == shapetype::CIRCLE || modelMesh.shape == shapetype::CYLINDER) {
				float minX = std::numeric_limits<float>::infinity(), maxX = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					glm::vec4 transformed = modelMatrix * vertex;
					minX = std::min(minX, transformed.x); maxX = std::max(maxX, transformed.x);
				}
				return maxX - minX;
			}
			if (modelMesh.shape == shapetype::PYRAMID) {
				float minX = std::numeric_limits<float>::infinity(), maxX = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					glm::vec4 transformed = modelMatrix * vertex;
					minX = std::min(minX, transformed.x); maxX = std::max(maxX, transformed.x);
				}
				return maxX - minX;
			}
			if (modelMesh.shape == shapetype::RECTANGLE || modelMesh.shape == shapetype::CUBOID) {
				pt[0] = modelMatrix * modelMesh.tris[0].p[0];
				pt[1] = modelMatrix * modelMesh.tris[0].p[1];
				return std::abs(pt[1].x - pt[0].x);
			}else if (modelMesh.shape == shapetype::CUBE) {
				pt[0] = modelMatrix * modelMesh.tris[5].p[0];
				pt[1] = modelMatrix * modelMesh.tris[5].p[1];
				return std::abs(pt[1].x - pt[0].x);
			}
			return 0.0f;
		}

		float getLocalWidth() {
			if (modelMesh.tris.empty()) return 0.0f;
			glm::vec4 pt[3];
			if (modelMesh.shape == shapetype::TRIANGULAR_PRISM || modelMesh.shape == shapetype::ISOSCELES_TRIANGLE || modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE || modelMesh.shape == shapetype::CIRCLE || modelMesh.shape == shapetype::CYLINDER) {
				float minX = std::numeric_limits<float>::infinity(), maxX = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					minX = std::min(minX, vertex.x); maxX = std::max(maxX, vertex.x);
				}
				return maxX - minX;
			}
			if (modelMesh.shape == shapetype::PYRAMID) {
				float minX = std::numeric_limits<float>::infinity(), maxX = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					minX = std::min(minX, vertex.x); maxX = std::max(maxX, vertex.x);
				}
				return maxX - minX;
			}
			if (modelMesh.shape == shapetype::RECTANGLE || modelMesh.shape == shapetype::CUBOID) {
				pt[0] = modelMesh.tris[0].p[0];
				pt[1] = modelMesh.tris[0].p[1];
				return std::abs(pt[1].x - pt[0].x);
			}else if (modelMesh.shape == shapetype::CUBE) {
				pt[0] = modelMesh.tris[5].p[0];
				pt[1] = modelMesh.tris[5].p[1];
				return std::abs(pt[1].x - pt[0].x);
			}
			return 0.0f;
		}

		float getHeight() {
			if (modelMesh.tris.empty()) return 0.0f;
			glm::vec4 pt[3];
			if (modelMesh.shape == shapetype::TRIANGULAR_PRISM || modelMesh.shape == shapetype::ISOSCELES_TRIANGLE || modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE || modelMesh.shape == shapetype::CIRCLE || modelMesh.shape == shapetype::CYLINDER) {
				float minY = std::numeric_limits<float>::infinity(), maxY = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					glm::vec4 transformed = modelMatrix * vertex;
					minY = std::min(minY, transformed.y); maxY = std::max(maxY, transformed.y);
				}
				return maxY - minY;
			}
			if (modelMesh.shape == shapetype::PYRAMID) {
				float minY = std::numeric_limits<float>::infinity(), maxY = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					glm::vec4 transformed = modelMatrix * vertex;
					minY = std::min(minY, transformed.y); maxY = std::max(maxY, transformed.y);
				}
				return maxY - minY;
			}
			if (modelMesh.shape == shapetype::RECTANGLE || modelMesh.shape == shapetype::CUBOID) {
				pt[0] = modelMatrix * modelMesh.tris[0].p[1];
				pt[1] = modelMatrix * modelMesh.tris[0].p[2];
				return std::abs(pt[0].y - pt[1].y);
			}else if (modelMesh.shape == shapetype::CUBE) {
				pt[0] = modelMatrix * modelMesh.tris[0].p[0];
				pt[1] = modelMatrix * modelMesh.tris[0].p[1];
				return std::abs(pt[1].y - pt[0].y);
			}
			return 0.0f;
		}

		float getLocalHeight() {
			if (modelMesh.tris.empty()) return 0.0f;
			glm::vec4 pt[3];
			if (modelMesh.shape == shapetype::TRIANGULAR_PRISM || modelMesh.shape == shapetype::ISOSCELES_TRIANGLE || modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE || modelMesh.shape == shapetype::CIRCLE || modelMesh.shape == shapetype::CYLINDER) {
				float minY = std::numeric_limits<float>::infinity(), maxY = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					minY = std::min(minY, vertex.y); maxY = std::max(maxY, vertex.y);
				}
				return maxY - minY;
			}
			if (modelMesh.shape == shapetype::PYRAMID) {
				float minY = std::numeric_limits<float>::infinity(), maxY = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					minY = std::min(minY, vertex.y); maxY = std::max(maxY, vertex.y);
				}
				return maxY - minY;
			}
			if (modelMesh.shape == shapetype::RECTANGLE || modelMesh.shape == shapetype::CUBOID) {
				pt[0] = modelMesh.tris[0].p[1];
				pt[1] = modelMesh.tris[0].p[2];
				return std::abs(pt[0].y - pt[1].y);
			}else if (modelMesh.shape == shapetype::CUBE) {
				pt[0] = modelMesh.tris[0].p[0];
				pt[1] = modelMesh.tris[0].p[1];
				return std::abs(pt[1].y - pt[0].y);
			}
			return 0.0f;
		}

		float getDepth() {
			if (modelMesh.tris.empty()) return 0.0f;
			glm::vec4 pt[3];
			if (modelMesh.shape == shapetype::ISOSCELES_TRIANGLE || modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE || modelMesh.shape == shapetype::CIRCLE) return 0.0f;
			if (modelMesh.shape == shapetype::CYLINDER) {
				float minZ = std::numeric_limits<float>::infinity(), maxZ = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					glm::vec4 transformed = modelMatrix * vertex;
					minZ = std::min(minZ, transformed.z); maxZ = std::max(maxZ, transformed.z);
				}
				return maxZ - minZ;
			}
			if (modelMesh.shape == shapetype::TRIANGULAR_PRISM) {
				float minZ = std::numeric_limits<float>::infinity(), maxZ = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					glm::vec4 transformed = modelMatrix * vertex;
					minZ = std::min(minZ, transformed.z); maxZ = std::max(maxZ, transformed.z);
				}
				return maxZ - minZ;
			}
			if (modelMesh.shape == shapetype::RECTANGLE) {
				pt[0] = modelMatrix * modelMesh.tris[0].p[0];
				pt[1] = modelMatrix * modelMesh.tris[0].p[1];
				return std::abs(pt[1].z - pt[0].z);
			}
			else if (modelMesh.shape == shapetype::PYRAMID) {
				float minZ = std::numeric_limits<float>::infinity(), maxZ = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					glm::vec4 transformed = modelMatrix * vertex;
					minZ = std::min(minZ, transformed.z); maxZ = std::max(maxZ, transformed.z);
				}
				return maxZ - minZ;
			}
			else if (modelMesh.shape == shapetype::CUBOID) {
				pt[0] = modelMatrix * modelMesh.tris[2].p[0];
				pt[1] = modelMatrix * modelMesh.tris[2].p[1];
				return std::abs(pt[1].z - pt[0].z);
			}
			else if (modelMesh.shape == shapetype::CUBE) {
				pt[0] = modelMatrix * modelMesh.tris[0].p[0];
				pt[1] = modelMatrix * modelMesh.tris[0].p[1];
				return std::abs(pt[0].z - pt[1].z);
			}
			return 0.0f;
		}

		float getLocalDepth() {
			if (modelMesh.tris.empty()) return 0.0f;
			glm::vec4 pt[3];
			if (modelMesh.shape == shapetype::ISOSCELES_TRIANGLE || modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE || modelMesh.shape == shapetype::CIRCLE) return 0.0f;
			if (modelMesh.shape == shapetype::CYLINDER) {
				float minZ = std::numeric_limits<float>::infinity(), maxZ = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					minZ = std::min(minZ, vertex.z); maxZ = std::max(maxZ, vertex.z);
				}
				return maxZ - minZ;
			}
			if (modelMesh.shape == shapetype::TRIANGULAR_PRISM) {
				float minZ = std::numeric_limits<float>::infinity(), maxZ = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					minZ = std::min(minZ, vertex.z); maxZ = std::max(maxZ, vertex.z);
				}
				return maxZ - minZ;
			}
			if (modelMesh.shape == shapetype::RECTANGLE) {
				pt[0] = modelMesh.tris[0].p[0];
				pt[1] = modelMesh.tris[0].p[1];
				return std::abs(pt[1].z - pt[0].z);
			}
			else if (modelMesh.shape == shapetype::PYRAMID) {
				float minZ = std::numeric_limits<float>::infinity(), maxZ = -std::numeric_limits<float>::infinity();
				for (const triangle& tri : modelMesh.tris) for (const glm::vec4& vertex : tri.p) {
					minZ = std::min(minZ, vertex.z); maxZ = std::max(maxZ, vertex.z);
				}
				return maxZ - minZ;
			}
			else if (modelMesh.shape == shapetype::CUBOID) {
				pt[0] = modelMesh.tris[2].p[0];
				pt[1] = modelMesh.tris[2].p[1];
				return std::abs(pt[1].z - pt[0].z);
			}
			else if (modelMesh.shape == shapetype::CUBE) {
				pt[0] = modelMesh.tris[0].p[0];
				pt[1] = modelMesh.tris[0].p[1];
				return std::abs(pt[0].z - pt[1].z);
			}
			return 0.0f;
		}

		// Snaps this shape onto the face of the target that the crosshair ray hits,
		// centered where the ray meets it and offset outward by half of this shape's extent.
		void snapTo(glm::vec3 cameraFront, std::shared_ptr<model> m) {
			position = m->position;
			float dpX = glm::dot(cameraFront, glm::vec3(1, 0, 0));
			float dpY = glm::dot(cameraFront, glm::vec3(0, 1, 0));
			float dpZ = glm::dot(cameraFront, glm::vec3(0, 0, 1));
			float absDpX = std::abs(dpX);
			float absDpY = std::abs(dpY);
			float absDpZ = std::abs(dpZ);
			//std::cout << "dpX: " << dpX << ", dpY: " << dpY << ", dpZ: " << dpZ << std::endl;
			//std::cout << "snapping to model with w h d: " << m->getWidth() << ", " << m->getHeight() << ", " << m->getDepth() << std::endl;
			if (absDpX > absDpY && absDpX > absDpZ) { position.x += (dpX / absDpX) * m->getWidth(); }
			if (absDpY > absDpX && absDpY > absDpZ) { position.y += (dpY / absDpY) * m->getHeight();}
			if (absDpZ > absDpX && absDpZ > absDpY) { position.z += (dpZ / absDpZ) * m->getDepth();}
		}

		virtual ~model() {}

} model;

typedef struct cubeModel : public model {

	public:

		bool isSkyBox = false;
		bool isActiveSkyBox = false;

		cubeModel(uint64_t id, uint64_t sn, std::string texture, glm::vec3 position, shape& shape, bool isSolid = true)
		: model(id, sn, texture, position, shape, isSolid) {}

		cubeModel(model& m) : model(m) {}

		void render(ArtificeShaderProgram* geometryShader, GLuint gCubeVAO, GLuint gCubeIBO, GLuint textureId, GLuint lightmapId, GLuint normalmapId, GLuint displacementmapId,
			GLuint cylinderFrontTextureId = 0, GLuint cylinderBackTextureId = 0,
			const std::array<FaceMaterialIds, static_cast<std::size_t>(textureface::COUNT)>* faceMaterials = nullptr) override
		{
			//std::cout << "rendering cubeModel" << std::endl;
			geometryShader->setInt("material.diffuseTexture", 0);
			geometryShader->setInt("material.lightmap", 1);
			geometryShader->setInt("material.normalmap", 2);
			geometryShader->setInt("material.displacementmap", 3);
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_CUBE_MAP, textureId);

			geometryShader->setBool("material.existsLightmap", lightmapId > 0);
			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_CUBE_MAP, lightmapId);

			geometryShader->setBool("material.existsNormalmap", normalmapId > 0);
			glActiveTexture(GL_TEXTURE2);
			glBindTexture(GL_TEXTURE_CUBE_MAP, normalmapId);

			geometryShader->setBool("material.existsDisplacementmap", displacementmapId > 0);
			glActiveTexture(GL_TEXTURE3);
			glBindTexture(GL_TEXTURE_CUBE_MAP, displacementmapId);

			if (!isSkyBox) { geometryShader->setMat4("model", this->modelMatrix); }
			glBindVertexArray(gCubeVAO);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gCubeIBO);
			if (faceMaterials != nullptr) {
				for (std::size_t first = 0; first < modelMesh.tris.size(); first += 2) {
					textureface face = triangleTextureFace(modelMesh.shape, first);
					if (!faceTextures[static_cast<std::size_t>(face)].empty()) continue;
					glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, (void*)((this->sn + first * 3) * sizeof(GL_UNSIGNED_INT)));
				}
			} else glDrawElements(GL_TRIANGLES, this->modelMesh.tris.size() * 3, GL_UNSIGNED_INT, (void*)((this->sn) * sizeof(GL_UNSIGNED_INT)));
		}

		virtual void scale(float width, float height, float depth) {
			cube cube(std::max(width, std::max(height, depth)), 0.0f, 0.0f, 0.0f);
			modelMesh.tris = cube.triangles;
		}

		virtual ~cubeModel() {}

} cubeModel;

typedef struct Transform {
	glm::vec3 position;
	glm::vec3 rotation;
	glm::vec3 scale;

	Transform (glm::vec3 position, glm::vec3 rotation, glm::vec3 scale)
		: position(position), rotation(rotation), scale(scale) {}
} Transform;
