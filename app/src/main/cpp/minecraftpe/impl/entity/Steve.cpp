#include <entity/Steve.hpp>
#include <GoldenPESettings.hpp>
#include <entity/MobFactory.hpp>
#include <entity/Player.hpp>
#include <level/Level.hpp>
#include <level/gen/TerrainGenerator.hpp>
#include <math/Mth.hpp>
#include <math.h>
#include <vector>

Steve::Steve(Level* level)
	: Mob(level) {
	this->entityRenderId = STEVE;
	this->skin = "goldenpe/mob/steve_mob.png"; //the Steve of the Pre-Classic textures (beard), assets/images/goldenpe/mob
	this->health = this->getMaxHealth();
	this->stepHeight = 0.0f; //rd-161348 has no steps: they only get over a block by jumping
	//Zombie constructor
	this->timeOffs = Mth::random() * 1239813.0f;
	this->rot = Mth::random() * 3.1415927f * 2.0f;
	this->rotA = (Mth::random() + 1.0f) * 0.01f;
	this->yaw = this->prevYaw = this->rot * 57.29578f;
}
Steve::~Steve() {
}
//Zombie.tick()
void Steve::aiStep() {
	if(this->level->isClient) return; //the server moves them. The clients get their position and angle.

	//A dying Steve does not walk nor jump: Mob::aiStep does not move a mob that is immobile (Mob::isImmobile, health <= 0),
	//and the body of the player stays where it died. It only keeps falling with the physics below.
	if(this->isAlive()) {
		this->rot += this->rotA;
		this->rotA = this->rotA * 0.99f;
		this->rotA = this->rotA + (Mth::random() - Mth::random()) * Mth::random() * Mth::random() * 0.08f;
		float xa = sinf(this->rot);
		float ya = cosf(this->rot);
		if(this->onGround && Mth::random() < 0.08f) {
			this->motionY = 0.5f;
		}

		//Entity.moveRelative(xa, ya, speed). The Zombie never turns (yRot = 0) so the angle is not used
		float speed = this->onGround ? 0.1f : 0.02f;
		float dist = xa * xa + ya * ya;
		if(dist >= 0.01f) {
			dist = speed / sqrtf(dist);
			this->motionX += xa * dist;
			this->motionZ += ya * dist;
		}
	}
	this->motionY -= 0.08f;
	this->move(this->motionX, this->motionY, this->motionZ);
	this->motionX *= 0.91f;
	this->motionY *= 0.98f;
	this->motionZ *= 0.91f;
	if(this->onGround) {
		this->motionX *= 0.7f;
		this->motionZ *= 0.7f;
	}
	//The angle is sent to the clients and used to draw it
	this->yaw = this->rot * 57.29578f;
}

int32_t Steve::countInLevel(Level* level) {
	if(!level) return 0;
	int32_t count = 0;
	std::vector<Entity*>* entities = level->getAllEntities();
	for(size_t i = 0; i < entities->size(); ++i) {
		Entity* e = entities->at(i);
		if(e && !e->isDead && e->getEntityTypeId() == TYPE_ID) {
			++count;
		}
	}
	return count;
}
void Steve::spawnAtPlayer(Level* level, Player* player) {
	if(!level || !player || level->isClient) return;
	if(!GoldenPESettings::steveEnabled) return;
	//The limit is the same with the natural spawn on or off: once it is reached nobody can make another Steve
	if(Steve::countInLevel(level) >= GoldenPESettings::clampSteveCount(GoldenPESettings::steveCount)) return;
	Mob* mob = MobFactory::CreateMob(TYPE_ID, level);
	if(!mob) return;
	//The Zombie of rd-161348 has its position in the middle of its body: the player's eyes are its center
	mob->setPos(player->posX, player->posY - 0.9f, player->posZ);
	level->addEntity(mob);
}
void Steve::onWorldEntered(Level* level) {
	if(!level || level->isClient || !GoldenPESettings::steveEnabled || !GoldenPESettings::naturalSteves) return;
	//Only the Steves that are missing: the ones that are already in the world are not replaced. When a Steve dies its place
	//is taken on the next time the world is entered, never at once.
	int32_t count = GoldenPESettings::clampSteveCount(GoldenPESettings::steveCount);
	int32_t missing = count - Steve::countInLevel(level);
	for(int32_t i = 0; i < missing; ++i) {
		Mob* mob = MobFactory::CreateMob(TYPE_ID, level);
		if(!mob) continue;
		//RubyDung.init() creates them at (128, 0, 128) and calls resetPos(): a random place of the world, 10 blocks above its height
		float x = Mth::random() * (float)level->getWorldWidth();
		float z = Mth::random() * (float)level->getWorldLength();
		float y = (float)(level->getWorldDepth() + 10);
		float ground = (float)level->getTopSolidBlock((int32_t)x, (int32_t)z) + 10.0f;
		if(ground > y) y = ground; //worlds with higher terrain than the 64 blocks of rd-161348
		mob->setPos(x, y, z);
		level->addEntity(mob);
	}
}
