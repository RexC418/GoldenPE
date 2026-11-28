#include <rendering/model/SteveModel.hpp>
#include <cpputils.hpp>
#include <entity/Steve.hpp>
#include <rendering/Tesselator.hpp>
#include <unigl.hpp>
#include <math.h>

SteveModel::Cube::Cube() {
	this->x = this->y = this->z = 0.0f;
	this->xRot = this->yRot = this->zRot = 0.0f;
}
void SteveModel::Cube::setPos(float x, float y, float z) {
	this->x = x;
	this->y = y;
	this->z = z;
}
//Cube.addBox(). Every vertex is (x, y, z, u, v); the vertices of every polygon are saved already in the order Polygon.render() draws them.
void SteveModel::Cube::addBox(int32_t xTexOffs, int32_t yTexOffs, float x0, float y0, float z0, int32_t w, int32_t h, int32_t d) {
	float x1 = x0 + (float)w;
	float y1 = y0 + (float)h;
	float z1 = z0 + (float)d;
	const float u0[3] = {x0, y0, z0}, u1[3] = {x1, y0, z0}, u2[3] = {x1, y1, z0}, u3[3] = {x0, y1, z0};
	const float l0[3] = {x0, y0, z1}, l1[3] = {x1, y0, z1}, l2[3] = {x1, y1, z1}, l3[3] = {x0, y1, z1};
	const float* poly[6][4] = {
		{l1, u1, u2, l2},
		{u0, l0, l3, u3},
		{l1, l0, u0, u1},
		{u2, u3, l3, l2},
		{u1, u0, u3, u2},
		{l0, l1, l2, l3}};
	//Texture rectangle (u0, v0, u1, v1) of every polygon
	const int32_t rect[6][4] = {
		{xTexOffs + d + w, yTexOffs + d, xTexOffs + d + w + d, yTexOffs + d + h},
		{xTexOffs + 0, yTexOffs + d, xTexOffs + d, yTexOffs + d + h},
		{xTexOffs + d, yTexOffs + 0, xTexOffs + d + w, yTexOffs + d},
		{xTexOffs + d + w, yTexOffs + 0, xTexOffs + d + w + w, yTexOffs + d},
		{xTexOffs + d, yTexOffs + d, xTexOffs + d + w, yTexOffs + d + h},
		{xTexOffs + d + w + d, yTexOffs + d, xTexOffs + d + w + d + w, yTexOffs + d + h}};
	for(int32_t p = 0; p < 6; ++p) {
		//Polygon(vertices, u0, v0, u1, v1) remaps its four vertices to these corners...
		float cornerU[4] = {(float)rect[p][2], (float)rect[p][0], (float)rect[p][0], (float)rect[p][2]};
		float cornerV[4] = {(float)rect[p][1], (float)rect[p][1], (float)rect[p][3], (float)rect[p][3]};
		//...and Polygon.render() draws the vertices from the 4th to the 1st
		for(int32_t i = 3; i >= 0; --i) {
			float* out = this->vertices[p][3 - i];
			out[0] = poly[p][i][0];
			out[1] = poly[p][i][1];
			out[2] = poly[p][i][2];
			out[3] = cornerU[i] / 63.999f;
			out[4] = cornerV[i] / 31.999f;
		}
	}
}
//The outward normal of every polygon of addBox(), in the same order: +x, -x, -y (bottom), +y (top), -z, +z
static const float POLYGON_NORMALS[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}};

//Cube.render()
void SteveModel::Cube::render() {
	const float c = 57.29578f;
	glPushMatrix();
	glTranslatef(this->x, this->y, this->z);
	glRotatef(this->zRot * c, 0.0f, 0.0f, 1.0f);
	glRotatef(this->yRot * c, 0.0f, 1.0f, 0.0f);
	glRotatef(this->xRot * c, 1.0f, 0.0f, 0.0f);
	Tesselator::instance.begin(24);
	for(int32_t p = 0; p < 6; ++p) {
		//The normals are sent like the other models do (the lighting of the entities needs them)
		Tesselator::instance.normal(POLYGON_NORMALS[p][0], POLYGON_NORMALS[p][1], POLYGON_NORMALS[p][2]);
		for(int32_t i = 0; i < 4; ++i) {
			const float* v = this->vertices[p][i];
			Tesselator::instance.vertexUV(v[0], v[1], v[2], v[3], v[4]);
		}
	}
	//draw(0): the client arrays (texture coordinates and normals) are the ones LevelRenderer::renderEntities enabled for
	//all the entities. draw(1) turns them off when it ends, and the entities drawn after the Steve were black.
	Tesselator::instance.draw(0);
	glPopMatrix();
}

//ZombieModel constructor
SteveModel::SteveModel() {
	this->partialTicks = 0.0f;
	this->head.addBox(0, 0, -4.0f, -8.0f, -4.0f, 8, 8, 8);
	this->body.addBox(16, 16, -4.0f, 0.0f, -2.0f, 8, 12, 4);
	this->arm0.addBox(40, 16, -3.0f, -2.0f, -2.0f, 4, 12, 4);
	this->arm0.setPos(-5.0f, 2.0f, 0.0f);
	this->arm1.addBox(40, 16, -1.0f, -2.0f, -2.0f, 4, 12, 4);
	this->arm1.setPos(5.0f, 2.0f, 0.0f);
	this->leg0.addBox(0, 16, -2.0f, 0.0f, -2.0f, 4, 12, 4);
	this->leg0.setPos(-2.0f, 12.0f, 0.0f);
	this->leg1.addBox(0, 16, -2.0f, 0.0f, -2.0f, 4, 12, 4);
	this->leg1.setPos(2.0f, 12.0f, 0.0f);
}
//ZombieModel.render(time)
void SteveModel::renderCubes(float time) {
	const double t = (double)time;
	const double pi = 3.141592653589793;
	this->head.yRot = (float)sin(t * 0.83) * 1.0f;
	this->head.xRot = (float)sin(t) * 0.8f;
	this->arm0.xRot = (float)sin(t * 0.6662 + pi) * 2.0f;
	this->arm0.zRot = (float)(sin(t * 0.2312) + 1.0) * 1.0f;
	this->arm1.xRot = (float)sin(t * 0.6662) * 2.0f;
	this->arm1.zRot = (float)(sin(t * 0.2812) - 1.0) * 1.0f;
	this->leg0.xRot = (float)sin(t * 0.6662) * 1.4f;
	this->leg1.xRot = (float)sin(t * 0.6662 + pi) * 1.4f;
	this->head.render();
	this->body.render();
	this->arm0.render();
	this->arm1.render();
	this->leg0.render();
	this->leg1.render();
}
void SteveModel::prepareMobModel(Mob*, float, float, float partialTicks) {
	this->partialTicks = partialTicks;
}
//Zombie.render()
void SteveModel::render(Entity* entity, float walkPos, float walkSpeed, float bob, float headYaw, float headPitch, float scale) {
	Steve* steve = (Steve*)entity;

	glPushMatrix();
	//The renderer of the mobs has already moved to the position of the mob and has done glScalef(-1, -1, 1) and
	//glTranslatef(0, -scale * 24 - 0.0078125, 0) to draw its own models. Undo that, the Zombie of rd-161348 has its own transformations.
	glTranslatef(0.0f, scale * 24.0f + 0.0078125f, 0.0f);
	glScalef(-1.0f, -1.0f, 1.0f);

	double time = getTimeS() * 10.0 * 1.0 + (double)steve->timeOffs;
	float size = 0.058333334f;
	float yy = (float)(-fabs(sin(time * 0.6662)) * 5.0 - 23.0);
	glScalef(1.0f, -1.0f, 1.0f);
	glScalef(size, size, size);
	glTranslatef(0.0f, yy, 0.0f);
	//The angle of the Steve (and its death tilt) is set by SteveRenderer::setupRotations, before this model is drawn

	//Double sided: the faces of the cubes don't depend on the winding order that the engine expects
	glDisable(0xB44u);
	this->renderCubes((float)time);
	glEnable(0xB44u);
	glPopMatrix();
}
