#pragma once
#include <rendering/entity/MobRenderer.hpp>

//Draws the Steve with the render pipeline of the mobs (lighting, hurt and death colors). It turns and tilts it the same way the other mobs do
struct SteveRenderer : MobRenderer{
	SteveRenderer(Model* model, float shadow)
		: MobRenderer(model, shadow) {
	}

	virtual ~SteveRenderer() {
	}
	virtual void setupRotations(Entity*, float, float, float);
};
