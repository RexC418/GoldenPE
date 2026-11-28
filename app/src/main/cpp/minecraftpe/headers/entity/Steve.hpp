#pragma once
#include <entity/Mob.hpp>

struct Player;

//"Steve": the Zombie of Minecraft Pre-Classic rd-161348 (character/Zombie.java). It has its AI, its physics, its model and its
//animation. It never attacks, it only wanders around. Unlike the Zombie of that version it has health (the same as the player has)
//so it can be killed, and it is saved in the world like any other mob (the Steves of a world are kept when it is saved).
struct Steve : Mob{
	enum {
		TYPE_ID = 60 //id of the mob (MobFactory)
	};
	float rot;		//Zombie.rot
	float timeOffs; //Zombie.timeOffs
	float rotA;		//Zombie.rotA

	Steve(Level*);

	//Steves in the level, the ones of the world and the ones made by the player: the limit of the GoldenPE Features screen counts them
	static int32_t countInLevel(Level*);
	//The button of the player screen: a Steve appears where the player is (rd-161348: new Zombie(level, player.x, player.y, player.z))
	//It does nothing when the Steves are off or when the maximum is reached
	static void spawnAtPlayer(Level*, Player*);
	//When a world is entered and the natural spawn is on: the Steves missing to reach the maximum appear
	//(RubyDung.init: new Zombie(level, 128, 0, 128) + resetPos())
	static void onWorldEntered(Level*);

	virtual ~Steve();
	virtual int32_t getEntityTypeId() const {
		return TYPE_ID;
	}
	virtual float getBaseSpeed() {
		return 0.0f;
	}
	virtual int32_t getMaxHealth() {
		return 20;
	}
	virtual void aiStep();
	virtual void causeFallDamage(float) {
		//rd-161348 has no fall damage
	}
};
