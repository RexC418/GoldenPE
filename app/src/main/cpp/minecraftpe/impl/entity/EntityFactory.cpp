#include <entity/EntityFactory.hpp>
#include <entity/ThrownEgg.hpp>
#include <entity/Snowball.hpp>
#include <entity/Mob.hpp>
#include <entity/ItemEntity.hpp>
#include <entity/PrimedTnt.hpp>
#include <entity/FallingTile.hpp>
#include <entity/Arrow.hpp>
#include <entity/Painting.hpp>
#include <entity/MinecartRideable.hpp>
#include <nbt/CompoundTag.hpp>
#include <entity/MobFactory.hpp>
#include <GoldenPESettings.hpp>
#include <entity/Steve.hpp>

Entity* EntityFactory::CreateEntity(int32_t type, Level* level) {
	switch(type) {
		case 64:
			return new ItemEntity(level);
		case 65:
			return new PrimedTnt(level);
		case 66:
			return new FallingTile(level);
		case 80:
			return new Arrow(level);
		case 81:
			return new Snowball(level);
		case 82:
			return new ThrownEgg(level);
		case 83:
			return new Painting(level);
		case 84:
			return new MinecartRideable(level);
		default:
			return 0;
	}
}
Entity* EntityFactory::loadEntity(CompoundTag* tag, Level* level) {
	int32_t id = tag->getInt("id");
	if(id < 0) {
		return 0;
	}
	if(id == Steve::TYPE_ID && level) {
		//GoldenPE: with the Steves off the saved ones are dropped (they are gone when the world is saved again). Also the
		//maximum of the world is kept: the Steves over it are not loaded.
		if(!GoldenPESettings::steveEnabled) return 0;
		if(Steve::countInLevel(level) >= GoldenPESettings::clampSteveCount(GoldenPESettings::steveCount)) return 0;
	}
	Entity* v7 = id > 63 ? EntityFactory::CreateEntity(id, level) : MobFactory::CreateMob(id, level);
	if(!v7) {
		return 0;
	}
	v7->load(tag);
	if(v7->isItemEntity() && !((ItemEntity*)v7)->itemInstance.isValid) {
		delete v7;
		return 0;
	}
	return v7;
}
