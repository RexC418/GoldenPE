#pragma once
#include <rendering/model/Model.hpp>

//Model and animation of the Zombie of rd-161348 (character/ZombieModel.java, Cube.java, Polygon.java and Vertex.java)
struct SteveModel : Model{
	struct Cube {
		float x, y, z;
		float xRot, yRot, zRot;
		float vertices[6][4][5]; //six polygons, four vertices (x, y, z, u, v) each, in the order Polygon.render() draws them

		Cube();
		void addBox(int32_t xTexOffs, int32_t yTexOffs, float x0, float y0, float z0, int32_t w, int32_t h, int32_t d);
		void setPos(float, float, float);
		void render();
	};
	Cube head, body, arm0, arm1, leg0, leg1;
	float partialTicks;

	SteveModel();
	void renderCubes(float time);

	virtual ~SteveModel() {
	}
	virtual void prepareMobModel(Mob*, float, float, float);
	virtual void render(Entity*, float, float, float, float, float, float);
};
