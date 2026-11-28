#include <rendering/entity/SteveRenderer.hpp>
#include <entity/Mob.hpp>
#include <entity/Steve.hpp>
#include <unigl.hpp>
#include <math.h>

void SteveRenderer::setupRotations(Entity* entity, float bob, float bodyRot, float partialTicks) {
	//The angle of the Zombie of rd-161348 is applied here, before the death tilt, the same way MobRenderer::setupRotations
	//applies the body angle of the other mobs. The tilt is around the axis the Steve faces, so it falls to its side.
	//(When the model turned itself the tilt was around the world axis and the Steve fell forward or backward.)
	Steve* steve = (Steve*)entity;
	float angle = steve->prevYaw + (steve->yaw - steve->prevYaw) * partialTicks; //rot * 57.29578
	glRotatef(angle + 180.0f, 0.0f, 1.0f, 0.0f);

	//MobRenderer::setupRotations: the same tilt as the player and the other mobs
	Mob* mob = (Mob*)entity;
	if(mob->deathTime > 0) {
		float f = sqrtf(((float)mob->deathTime + partialTicks - 1.0f) / 20.0f * 1.6f);
		if(f > 1.0f) f = 1.0f;
		glRotatef(f * this->getFlipDegrees(mob), 0.0f, 0.0f, 1.0f);
	}
}
