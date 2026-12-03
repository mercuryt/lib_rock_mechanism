#include "actors.h"
#include "../area/area.h"
#include "../space/space.h"
#include "../config/config.h"
#include "../config/physics.h"
#include "../definitions/animalSpecies.h"
#include "../definitions/bodyType.h"
#include "../definitions/itemType.h"
#include "../definitions/materialType.h"
#include "../deserializationMemo.h"
#include "../drink.h"
#include "../eat.h"
#include "../eventSchedule.hpp"
#include "../items/items.h"
#include "../numericTypes/types.h"
#include "../objectives/wait.h"
#include "../portables.h"
#include "../simulation/hasActors.h"
#include "../simulation/simulation.h"
#include "../sleep.h"
#include "../util.h"
#include "../numericTypes/index.h"
#include "../eventSchedule.h"
#include "../hasShapes.h"
#include "../objective.h"
#include "../safeTemperature.h"
#include "equipment.h"
#include "grow.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
Percent ActorParamaters::getPercentGrown(Simulation& simulation)
{
	if(percentGrown.empty())
	{
		Percent percentLifeTime = Percent::create(simulation.m_random.getInRange(0, 100));
		// Don't generate actors in the last 15% of their possible life span, they don't get out much.
		Step adjustedMax = Step::create(util::scaleByPercent(AnimalSpecies::getDeathAgeSteps(species)[0].get(), Percent::create(85)));
		// Using util::scaleByPercent and util::fractionToPercent give the wrong result here for some reason.
		Step ageSteps = Step::create(util::scaleByPercent(adjustedMax.get(), percentLifeTime));
		//Step ageSteps = Step::create(((float)adjustedMax.get() / (float)percentLifeTime.get()) * 100.f);
		percentGrown = Percent::create(std::min(100, (int)(((float)ageSteps.get() / (float)AnimalSpecies::getStepsTillFullyGrown(species).get()) * 100.f)));
		birthStep = simulation.m_step - ageSteps;
	}
	return percentGrown;
}
std::string ActorParamaters::getName(Simulation& simulation)
{
	if(name.empty())
		name = AnimalSpecies::getName(species) + std::to_string(getId(simulation).get());
	return name;
}
Step ActorParamaters::getBirthStep(Simulation& simulation)
{
	if(birthStep.empty())
	{
		if(percentGrown.empty())
			getPercentGrown(simulation);
		else
		{
			// Pick an age for the given percent grown.
			Step grown = AnimalSpecies::getStepsTillFullyGrown(species);
			Step age = Step::create(percentGrown < 95 ?
				util::scaleByPercent(grown.get(), percentGrown) :
				simulation.m_random.getInRange(grown.get(), AnimalSpecies::getDeathAgeSteps(species)[1].get())
			);
			birthStep = simulation.m_step - age;
		}
	}
	return birthStep;
}
ActorId ActorParamaters::getId(Simulation& simulation)
{
	if(id.empty())
		id = simulation.m_actors.getNextId();
	return id;
}
Percent ActorParamaters::getPercentThirst(Simulation& simulation)
{
	if(percentThirst.empty())
	{
		percentThirst = Percent::create(simulation.m_random.getInRange(0, 100));
		needsDrink = simulation.m_random.percentChance(Percent::create(10));
	}
	return percentThirst;
}
Percent ActorParamaters::getPercentHunger(Simulation& simulation)
{
	if(percentHunger.empty())
	{
		percentHunger = Percent::create(simulation.m_random.getInRange(0, 100));
		needsEat = simulation.m_random.percentChance(Percent::create(10));
	}
	return percentHunger;
}
Percent ActorParamaters::getPercentTired(Simulation& simulation)
{
	if(percentTired.empty())
	{
		percentTired = Percent::create(simulation.m_random.getInRange(0, 100));
		needsSleep = simulation.m_random.percentChance(Percent::create(10));
	}
	return percentTired;
}
void ActorParamaters::generateEquipment(Area& area, ActorIndex actor)
{
	static MaterialTypeId leather = MaterialType::byName("leather");
	static MaterialTypeId cotton = MaterialType::byName("cotton");
	static MaterialTypeId iron = MaterialType::byName("iron");
	static MaterialTypeId bronze = MaterialType::byName("bronze");
	static MaterialTypeId poplarWoodType = MaterialType::byName("poplar wood");
	Actors& actors = area.getActors();
	if(!actors.isSentient(actor))
		return;
	auto& random = area.m_simulation.m_random;
	auto generate = [&](ItemTypeId itemType, MaterialTypeId materialType){
		Quality quality = Quality::create(random.getInRange(10, 50));
		Percent wear = Percent::create(random.getInRange(10, 60));
		ItemIndex item = area.getItems().create({
			.itemType=itemType,
			.materialType=materialType,
			.quality=quality,
			.percentWear=wear
		});
		actors.equipment_add(actor, item);
	};
	auto generateMetal = [&](ItemTypeId itemType) {
		MaterialTypeId materialType = random.chance(0.8) ? iron : bronze;
		generate(itemType, materialType);
	};
	if(hasCloths)
	{
		//TODO: Cultural differences.
		static ItemTypeId pantsType = ItemType::byName("pants");
		generate(pantsType, cotton);
		static ItemTypeId shirtType = ItemType::byName("shirt");
		generate(shirtType, cotton);
		static ItemTypeId jacketType = ItemType::byName("jacket");
		generate(jacketType, cotton);
		static ItemTypeId shoesType = ItemType::byName("shoes");
		generate(shoesType, cotton);
		bool hasBelt = random.chance(0.6);
		if(hasBelt)
		{
			static ItemTypeId beltType = ItemType::byName("belt");
			generate(beltType, leather);
		}
	}
	static ItemTypeId halfHelmType = ItemType::byName("half helm");
	static ItemTypeId breastPlateType = ItemType::byName("breast plate");
	if(hasLightArmor && !hasHeavyArmor)
	{
		if(random.chance(0.8))
		{
			generateMetal(halfHelmType);
		}
		else if(random.chance(0.5))
		{
			static ItemTypeId hoodType = ItemType::byName("hood");
			generate(hoodType, leather);
		}
		if(random.chance(0.4))
		{
			generateMetal(breastPlateType);
		}
		else if(random.chance(0.6))
		{
			static ItemTypeId chainMailShirtType = ItemType::byName("chain mail shirt");
			generateMetal(chainMailShirtType);
		}
	}
	if(hasHeavyArmor)
	{
		if(random.chance(0.75))
		{
			static ItemTypeId fullHelmType = ItemType::byName("full helm");
			generateMetal(fullHelmType);
		}
		else if(random.chance(0.9))
		{
			generateMetal(halfHelmType);
		}
		generateMetal(breastPlateType);
		static ItemTypeId greavesType = ItemType::byName("greaves");
		generateMetal(greavesType);
		static ItemTypeId vambracesType = ItemType::byName("vambraces");
		generateMetal(vambracesType);
	}
	static ItemTypeId longSwordType = ItemType::byName("long sword");
	if(hasSidearm)
	{
		auto roll = random.getInRange(0, 100);
		if(roll > 95)
		{
			generateMetal(longSwordType);
		}
		if(roll > 70)
		{
			static ItemTypeId shortSwordType = ItemType::byName("short sword");
			generateMetal(shortSwordType);
		}
		else
		{
			static ItemTypeId daggerType = ItemType::byName("dagger");
			generateMetal(daggerType);
		}
	}
	if(hasLongarm)
	{
		auto roll = random.getInRange(0, 100);
		if(roll > 75)
		{
			static ItemTypeId spearType = ItemType::byName("spear");
			generateMetal(spearType);
		}
		if(roll > 65)
		{
			static ItemTypeId maceType = ItemType::byName("mace");
			generateMetal(maceType);
		}
		if(roll > 45)
		{
			static ItemTypeId glaveType = ItemType::byName("glave");
			generateMetal(glaveType);
		}
		if(roll > 25)
		{
			static ItemTypeId axeType = ItemType::byName("axe");
			generateMetal(axeType);
		}
		else
		{
			generateMetal(longSwordType);
			static ItemTypeId shieldType = ItemType::byName("shield");
			generate(shieldType, poplarWoodType);
		}
	}
	if(hasRangedWeapon)
	{
		auto roll = random.getInRange(0, 100);
		if(roll > 75)
		{
			static ItemTypeId crossbowType = ItemType::byName("crossbow");
			generate(crossbowType, poplarWoodType);
		}
		else
		{
			static ItemTypeId shortbowType = ItemType::byName("short bow");
			generate(shortbowType, poplarWoodType);
		}
	}
}
template<class T>
void to_json(const Json& data, std::unique_ptr<T>& t) { data = *t; }
Actors::Actors(Area& area) :
	Portables<Actors, ActorIndex, ActorReferenceIndex, true>(area),
	m_coolDownEvent(area.m_eventSchedule),
	m_moveEvent(area.m_eventSchedule)
{ }
void Actors::load(const Json& data)
{
	Portables<Actors, ActorIndex, ActorReferenceIndex, true>::load(data);
	ActorIndex size = ActorIndex::create(m_location.size());
	data["id"].get_to(m_id);
	data["name"].get_to(m_name);
	data["species"].get_to(m_species);
	// No need to serialize m_project.
	data["birthStep"].get_to(m_birthStep);
	data["causeOfDeath"].get_to(m_causeOfDeath);
	data["strength"].get_to(m_strength);
	data["strengthBonusOrPenalty"].get_to(m_strengthBonusOrPenalty);
	data["strengthModifier"].get_to(m_strengthModifier);
	data["agility"].get_to(m_agility);
	data["agilityBonusOrPenalty"].get_to(m_agilityBonusOrPenalty);
	data["agilityModifier"].get_to(m_agilityModifier);
	data["dextarity"].get_to(m_dextarity);
	data["dextarityBonusOrPenalty"].get_to(m_dextarityBonusOrPenalty);
	data["dextarityModifier"].get_to(m_dextarityModifier);
	data["adultHeight"].get_to(m_adultHeight);
	data["mass"].get_to(m_mass);
	data["massBonusOrPenalty"].get_to(m_massBonusOrPenalty);
	data["massModifier"].get_to(m_massModifier);
	data["moveType"].get_to(m_moveType);
	data["unencomberedCarryMass"].get_to(m_unencomberedCarryMass);
	data["leadFollowPath"].get_to(m_leadFollowPath);
	data["carrying"].get_to(m_carrying);
	data["stamina"].get_to(m_stamina);
	data["visionRange"].get_to(m_visionRange);
	m_coolDownEvent.load(m_area.m_simulation, data["coolDownEvent"], size);
	data["targetedBy"].get_to(m_targetedBy);
	data["target"].get_to(m_target);
	data["onMissCoolDownMelee"].get_to(m_onMissCoolDownMelee);
	data["maxMeleeRange"].get_to(m_maxMeleeRange);
	data["maxMeleeRangeNonLethal"].get_to(m_maxMeleeRangeNonLethal);
	data["maxRange"].get_to(m_maxRange);
	data["coolDownDurationModifier"].get_to(m_coolDownDurationModifier);
	data["combatScore"].get_to(m_combatScore);
	data["soldier"].get_to(m_soldier);
	m_moveEvent.load(m_area.m_simulation, data["moveEvent"], size);
	data["path"].get_to(m_path);
	data["destination"].get_to(m_destination);
	data["speedIndividual"].get_to(m_speedIndividual);
	data["speedActual"].get_to(m_speedActual);
	data["moveRetries"].get_to(m_moveRetries);
	data["dialog"].get_to(m_dialog);
	data["expedition"].get_to(m_expedition);
	data["skillSet"].get_to(m_skillSet);
	auto& deserializationMemo = m_area.m_simulation.getDeserializationMemo();
	m_moveType.resize(size);
	ActorIndex i = ActorIndex::create(0);
	m_body.resize(size);
	assert(data.contains("body") && data["body"].contains("data"));
	i = ActorIndex::create(0);
	for(const Json& bodyData : data["body"]["data"])
	{
		m_body[i] = std::make_unique<Body>(bodyData, deserializationMemo, i);
		++i;
	}
	m_mustSleep.resize(size);
	i = ActorIndex::create(0);
	for(const Json& sleepData : data["mustSleep"]["data"])
	{
		m_mustSleep[i] = std::make_unique<MustSleep>(m_area, sleepData, i);
		++i;
	}
	m_mustDrink.resize(size);
	i = ActorIndex::create(0);
	for(const Json& drinkData : data["mustDrink"]["data"])
	{
		m_mustDrink[i] = std::make_unique<MustDrink>(m_area, drinkData, i, m_species[i]);
		++i;
	}
	m_mustEat.resize(size);
	i = ActorIndex::create(0);
	for(const Json& eatData : data["mustEat"]["data"])
	{
		m_mustEat[i] = std::make_unique<MustEat>(m_area, eatData, i, m_species[i]);
		++i;
	}
	m_needsSafeTemperature.resize(size);
	i = ActorIndex::create(0);
	for(const Json& temperatureData : data["needsSafeTemperature"]["data"])
	{
		m_needsSafeTemperature[i] = std::make_unique<ActorNeedsSafeTemperature>(temperatureData, i, m_area);
		++i;
	}
	m_canGrow.resize(size);
	i = ActorIndex::create(0);
	for(const Json& growData : data["canGrow"]["data"])
	{
		m_canGrow[i] = std::make_unique<CanGrow>(m_area, growData, i);
		++i;
	}
	m_equipmentSet.resize(size);
	const auto& equipmentData = data["equipmentSet"];
	for(auto iter = equipmentData.begin(); iter != equipmentData.end(); ++iter)
	{
		ActorIndex index = ActorIndex::create(std::stoi(iter.key()));
		m_equipmentSet[index] = std::make_unique<EquipmentSet>(m_area, iter.value());
	}
	m_hasUniform.resize(size);
	const auto& uniformData = data["hasUniform"];
	for(auto iter = uniformData.begin(); iter != uniformData.end(); ++iter)
	{
		ActorIndex index = ActorIndex::create(std::stoi(iter.key()));
		m_hasUniform[index] = std::make_unique<ActorHasUniform>();
		m_hasUniform[index]->load(m_area, iter.value(), m_faction[index]);
	}
	m_onSight.resize(size);
	const auto& onSightData = data["onSight"];
	for(auto iter = onSightData.begin(); iter != onSightData.end(); ++iter)
	{
		ActorIndex index = ActorIndex::create(std::stoi(iter.key()));
		m_onSight[index] = HasOnSight(iter.value(), deserializationMemo, m_area);
	}
	m_canSee.resize(size);
	assert(data["canSee"].type() == Json::value_t::object);
	const auto& canSeeData = data["canSee"];
	for(auto iter = canSeeData.begin(); iter != canSeeData.end(); ++iter)
	{
		ActorIndex index = ActorIndex::create(std::stoi(iter.key()));
		ActorReference ref = getReference(index);
		for(const Json& refData : iter.value())
		{
			ActorReference otherRef(refData, m_referenceData);
			m_canSee[index].insert(otherRef);
			ActorIndex otherIndex = otherRef.getIndex(m_referenceData);
			m_canBeSeenBy[otherIndex].insert(ref);
		}
	}
	m_psycology.resize(size);
	for(ActorIndex index{0}; index != size; ++index)
	{
		const Json& psycologyData = data["psycology"][index.get()];
		m_psycology[index] = Psycology::load(psycologyData, m_area.m_simulation);
	}
	for(ActorIndex index : getAll())
	{
		m_area.m_simulation.m_actors.registerActor(getId(index), m_area.getActors(), index);
		Space &space = m_area.getSpace();
		Point3D location = m_location[index];
		if(location.exists())
		{
			const MapWithCuboidKeys<CollisionVolume> toOccupy = Shape::getCuboidsOccupiedAtWithVolume(m_shape[index], space, location, m_facing[index]);
			if(m_static[index])
				space.actor_recordStatic(toOccupy, index);
			else
				space.actor_recordDynamic(toOccupy, index);
		}
	}
	m_project.resize(size);
}
void Actors::loadObjectivesAndReservations(const Json& data)
{
	auto& deserializationMemo = m_area.m_simulation.getDeserializationMemo();
	m_hasObjectives.resize(m_id.size());
	ActorIndex index = ActorIndex::create(0);
	for(const Json& objectiveData : data["hasObjectives"]["data"])
	{
		m_hasObjectives[index] = std::make_unique<HasObjectives>(index);
		m_hasObjectives[index]->load(objectiveData, deserializationMemo, m_area, index);
		++index;
	}
	m_canReserve.resize(m_id.size());
	index = ActorIndex::create(0);
	for(const Json& reserveData : data["canReserve"]["data"])
	{
		m_canReserve[index] = std::make_unique<CanReserve>(m_faction[index]);
		m_canReserve[index]->load(reserveData, deserializationMemo, m_area);
		++index;
	}
	m_pathRequest.resize(m_id.size());
	const auto& pathRequestData = data["pathRequest"];
	for(auto iter = pathRequestData.begin(); iter != pathRequestData.end(); ++iter)
	{
		ActorIndex actor = ActorIndex::create(std::stoi(iter.key()));
		m_pathRequest[actor] = &PathRequest::load(iter.value(), deserializationMemo, m_area, m_moveType[actor]);
	}
}
void to_json(Json& data, const std::unique_ptr<CanReserve>& canReserve) { data = canReserve->toJson(); }
void to_json(Json& data, const std::unique_ptr<ActorHasUniform>& hasUniform)
{
	if(hasUniform == nullptr)
		data = false;
	else
		data = *hasUniform;
}
void to_json(Json& data, const std::unique_ptr<HasObjectives>& hasObjectives) { data = hasObjectives->toJson(); }
void to_json(Json& data, const std::unique_ptr<Body>& body) { data = body->toJson(); }
void to_json(Json& data, const std::unique_ptr<MustSleep>& mustSleep) { data = mustSleep->toJson(); }
void to_json(Json& data, const std::unique_ptr<MustEat>& mustEat) { data = mustEat->toJson(); }
void to_json(Json& data, const std::unique_ptr<MustDrink>& mustDrink) { data = mustDrink->toJson(); }
void to_json(Json& data, const std::unique_ptr<ActorNeedsSafeTemperature>& actorNeedsSafeTemperature) { data = actorNeedsSafeTemperature->toJson(); }
void to_json(Json& data, const std::unique_ptr<CanGrow>& canGrow) { data = canGrow->toJson(); }
Json Actors::toJson() const
{
	Json output{
		{"id", m_id},
		{"name", m_name},
		{"species", m_species},
		{"project", m_project},
		{"birthStep", m_birthStep},
		{"canSee", Json::object()},
		{"causeOfDeath", m_causeOfDeath},
		{"strength", m_strength},
		{"strengthBonusOrPenalty", m_strengthBonusOrPenalty},
		{"strengthModifier", m_strengthModifier},
		{"agility", m_agility},
		{"agilityBonusOrPenalty", m_agilityBonusOrPenalty},
		{"agilityModifier", m_agilityModifier},
		{"dextarity", m_dextarity},
		{"dextarityBonusOrPenalty", m_dextarityBonusOrPenalty},
		{"dextarityModifier", m_dextarityModifier},
		{"adultHeight", m_adultHeight},
		{"mass", m_mass},
		{"massBonusOrPenalty", m_massBonusOrPenalty},
		{"massModifier", m_massModifier},
		{"moveType", m_moveType},
		{"unencomberedCarryMass", m_unencomberedCarryMass},
		{"leadFollowPath", m_leadFollowPath},
		{"hasObjectives", m_hasObjectives},
		{"body", m_body},
		{"mustSleep", m_mustSleep},
		{"mustDrink", m_mustDrink},
		{"mustEat", m_mustEat},
		{"needsSafeTemperature", m_needsSafeTemperature},
		{"canGrow", m_canGrow},
		{"skillSet", m_skillSet},
		{"canReserve", m_canReserve},
		{"hasUniform", Json::object()},
		{"equipmentSet", Json::object()},
		{"carrying", m_carrying},
		{"stamina", m_stamina},
		{"visionRange", m_visionRange},
		{"onSight", Json::object()},
		{"coolDownEvent", m_coolDownEvent},
		// TODO: These don't need to be serialized
		{"targetedBy", m_targetedBy},
		{"target", m_target},
		// TODO: These don't need to be serialized
		{"onMissCoolDownMelee", m_onMissCoolDownMelee},
		{"maxMeleeRange", m_maxMeleeRange},
		{"maxMeleeRangeNonLethal", m_maxMeleeRangeNonLethal},
		{"maxRange", m_maxRange},
		{"coolDownDurationModifier", m_coolDownDurationModifier},
		{"combatScore", m_combatScore},
		{"soldier", m_soldier},
		{"moveEvent", m_moveEvent},
		{"pathRequest", Json::object()},
		{"path", m_path},
		{"destination", m_destination},
		{"speedIndividual", m_speedIndividual},
		{"speedActual", m_speedActual},
		{"moveRetries", m_moveRetries},
		{"psycology", Json::array()},
		{"dialog", m_dialog},
		{"expedition", m_expedition}
	};
	for(auto index : getAll())
	{
		std::string i = std::to_string(index.get());
		if(m_hasUniform[index] != nullptr)
			output["uniform"][i] = *m_hasUniform[index];
		if(m_equipmentSet[index] != nullptr)
			output["equipmentSet"][i] = m_equipmentSet[index]->toJson();
		if(m_pathRequest[index] != nullptr)
			output["pathRequest"][i] = *m_pathRequest[index];
		if(!m_canSee[index].empty())
			output["canSee"][i] = m_canSee[index];
		output["psycology"][index.get()] = m_psycology[index].toJson();
		if(!m_onSight[index].empty())
			output["onSight"][i] = m_onSight[index].toJson();
	}
	output.update(Portables<Actors, ActorIndex, ActorReferenceIndex, true>::toJson());
	return output;
}
void Actors::moveIndex(ActorIndex oldIndex, ActorIndex newIndex)
{
	forEachData([&](auto& data){ data.moveIndex(oldIndex, newIndex); });
	updateStoredIndicesPortables(oldIndex, newIndex);
	// Move event contains a ActorIndex which must be updated if MoveEvent exists.
	if(m_moveEvent.contains(newIndex))
		m_moveEvent[newIndex].updateIndex(oldIndex, newIndex);
	// If carrying anything update the carried thing's carrierIndex.
	if(m_carrying[newIndex].exists())
	{
		ActorOrItemIndex carrying = m_carrying[newIndex];
		if(carrying.isActor())
			m_area.getActors().updateCarrierIndex(carrying.getActor(), newIndex);
		else
			m_area.getItems().updateCarrierIndex(carrying.getItem(), newIndex);
	}
	// Update stored actor indices in objectives.
	m_hasObjectives[newIndex]->updateActorIndex(newIndex);
	// Update stored index for all actors who are targeting this one.
	for(ActorIndex actor : m_targetedBy[newIndex])
		m_target[actor] = newIndex;
	// Update SmallSet<ActorIndex> stored in occupied point(s).
	if(hasLocation(newIndex))
	{
		Space& space = m_area.getSpace();
		for(const Cuboid cuboid : m_occupied[newIndex])
			space.actor_updateIndex(cuboid, oldIndex, newIndex);
	}
	if(m_soldier[newIndex].squad.exists())
	{
		m_area.m_simulation.m_hasSquads.squadsForFaction(m_faction[newIndex])[m_soldier[newIndex].squad].updateActorIndex(oldIndex, newIndex);
		m_area.m_hasSoldiers.updateSoldierIndex(m_area, oldIndex, newIndex);
	}
	m_body[newIndex]->updateIndex(oldIndex, newIndex);
}
void Actors::remove(ActorIndex index)
{
	// No need to explicitly unschedule events here, destorying the event holder will do it.
	if(hasLocation(index))
	{
		vision_clearRequestIfExists(index);
		location_clear(index);
	}
	ActorIndex s = ActorIndex::create(size() - 1);
	if(index != s)
		moveIndex(s, index);
	onRemove(index);
	resize(s);
	// Will do the same move / resize logic internally, so stays in sync with moves from the DataVectors.
	m_referenceData.remove(index);

}
SmallSet<ActorIndex> Actors::getAll() const
{
	// TODO: Replace with std::iota?
	SmallSet<ActorIndex> output;
	output.reserve(m_shape.size());
	for(ActorIndex i{0}; i < size(); ++i)
		output.insert(i);
	return output;
}
void Actors::onChangeAmbiantSurfaceTemperature(Temperature newAmbiant, const CuboidSet& exclude)
{
	m_onSurface.forEach([this, newAmbiant, &exclude](ActorIndex index) {
		Point3D location = m_location[index];
		if(!exclude.contains(location))
			m_needsSafeTemperature[index]->setTemperature(m_area, newAmbiant);
	});
}
ActorIndex Actors::create(ActorParamaters params)
{
	ActorIndex index = ActorIndex::create(m_id.size());
	resize(index + 1);
	bool isStatic = false;
	MoveTypeId moveType = AnimalSpecies::getMoveType(params.species);
	ShapeId shape = AnimalSpecies::shapeForPercentGrown(params.species, params.getPercentGrown(m_area.m_simulation));
	Portables<Actors, ActorIndex, ActorReferenceIndex, true>::create(index, moveType, shape, params.faction, isStatic, Quantity::create(1));
	Simulation& simulation = m_area.m_simulation;
	m_id[index] = params.getId(simulation);
	m_name[index] = params.getName(simulation);
	m_species[index] = params.species;
	m_project[index] = nullptr;
	m_birthStep[index] = params.getBirthStep(simulation);
	m_causeOfDeath[index] = CauseOfDeath::none;
	m_strengthBonusOrPenalty[index] = AttributeLevelBonusOrPenalty::create(0);
	m_strengthModifier[index] = 0.f;
	m_agilityBonusOrPenalty[index] = AttributeLevelBonusOrPenalty::create(0);
	m_agilityModifier[index] = 0.f;
	m_dextarityBonusOrPenalty[index] = AttributeLevelBonusOrPenalty::create(0);
	m_dextarityModifier[index] = 0.f;
	//TODO: Only allocate equipment set for actors which have equipment.
	m_equipmentSet[index] = std::make_unique<EquipmentSet>();
	const auto& heightData = AnimalSpecies::getHeight(params.species);
	m_adultHeight[index] = m_area.m_simulation.m_random.getInRange(heightData[0], heightData[1]);
	m_massBonusOrPenalty[index] = 0;
	m_massModifier[index] = 0.f;
	m_unencomberedCarryMass[index] = Mass::null();
	assert(m_leadFollowPath[index].empty());
	m_hasObjectives[index] = std::make_unique<HasObjectives>(index);
	m_body[index] = std::make_unique<Body>(m_area, index);
	m_mustSleep[index] = std::make_unique<MustSleep>(m_area, index);
	m_mustDrink[index] = std::make_unique<MustDrink>(m_area, index);
	m_mustEat[index] = std::make_unique<MustEat>(m_area, index);
	m_needsSafeTemperature[index] = std::make_unique<ActorNeedsSafeTemperature>(m_area, index);
	m_canGrow[index] = std::make_unique<CanGrow>(m_area, index, params.getPercentGrown(simulation));
	assert(m_skillSet[index].empty());
	// TODO: can reserve is not needed for non sentients or actors without factions.
	m_canReserve[index] = std::make_unique<CanReserve>(params.faction);
	assert(m_hasUniform[index] == nullptr);
	// CanPickUp.
	m_carrying[index].clear();
	// Stamina.
	m_stamina[index] = Stamina::null();
	// Vision.
	assert(m_canSee[index].empty());
	assert(m_canBeSeenBy[index].empty());
	m_visionRange[index] = AnimalSpecies::getVisionRange(params.species);
	assert(m_onSight[index].empty());
	// Combat.
	assert(!m_coolDownEvent.exists(index));
	assert(m_meleeAttackTable[index].empty());
	assert(m_meleeAttackTableNonLethal[index].empty());
	assert(m_targetedBy[index].empty());
	m_target[index].clear();
	m_onMissCoolDownMelee[index].clear();
	m_maxMeleeRange[index] = DistanceFractional::null();
	m_maxMeleeRangeNonLethal[index] = DistanceFractional::null();
	m_maxRange[index] = DistanceFractional::null();
	m_coolDownDurationModifier[index] = 0;
	m_combatScore[index] = CombatScore::null();
	m_soldier[index] = SoldierData::create();
	// Move.
	assert(!m_moveEvent.exists(index));
	assert(m_pathRequest[index] == nullptr);
	assert(m_path[index].empty());
	m_destination[index].clear();
	m_speedIndividual[index] = Speed::create(0);
	m_speedActual[index] = Speed::create(0);
	m_moveRetries[index] = 0;
	m_psycology[index].initialize();
	assert(m_dialog[index].first == "");
	m_onSurface.maybeUnset(index);
	m_expedition[index].clear();
	assert(m_isPilot[index] == false);
	simulation.m_actors.registerActor(m_id[index], *this, index);
	attributes_onUpdateGrowthPercent(index);
	stamina_setFull(index);
	if(isSentient(index))
		params.generateEquipment(m_area, index);
	else if(params.faction.exists())
		m_area.m_hasHaulTools.registerYokeableActor(m_area, index);
	sharedConstructor(index);
	// No needs for expeditions in transit.
	if(m_area.hasSpace())
		scheduleNeeds(index);
	if(params.mountedOn.exists())
		mount_do(index, params.mountedOn, params.location, params.piloting);
	else if(params.piloting)
	{
		auto& decks = m_area.m_decks;
		ActorOrItemIndex isPiloting = decks.getForId(decks.queryDeckId(params.location));
		assert(isPiloting.isItem());
		ItemIndex vehicle = isPiloting.getItem();
		location_set(index, params.location, isPiloting.getFacing(m_area));
		pilotItem_set(index, vehicle);
	}
	else if(params.location.exists())
	{
		if(params.facing == Facing4::Null)
			params.facing = Facing4::North;
		location_set(index, params.location, params.facing);
	}
	m_onSight[index].setOwner(getReference(index), m_area);
	return index;
}
void Actors::sharedConstructor(ActorIndex index)
{
	m_body[index]->initialize(m_area);
	combat_update(index);
	move_updateIndividualSpeed(index);
	m_mustDrink[index]->setFluidType(AnimalSpecies::getFluidType(m_species[index]));
}
void Actors::scheduleNeeds(ActorIndex index)
{
	assert(m_mustSleep[index] != nullptr);
	assert(m_mustDrink[index] != nullptr);
	assert(m_mustEat[index] != nullptr);
	assert(m_canGrow[index] != nullptr);
	m_mustSleep[index]->scheduleTiredEvent(m_area);
	m_mustDrink[index]->scheduleDrinkEvent(m_area);
	m_mustEat[index]->scheduleHungerEvent(m_area);
	// TODO: check for safe temperature, create a get to safe temperature objective?
	m_canGrow[index]->updateGrowingStatus(m_area);
}
void Actors::resetNeeds(ActorIndex index)
{
	m_mustSleep[index]->notTired(m_area);
	m_mustDrink[index]->notThirsty(m_area);
	m_mustEat[index]->notHungry(m_area);
}
void Actors::removeMassFromCorpse(ActorIndex index, const Mass mass)
{
	assert(!isAlive(index));
	assert(mass <= m_mass[index]);
	m_mass[index] -= mass;
	if(m_mass[index] == 0)
		leaveArea(index);
}
bool Actors::isEnemy(ActorIndex index, ActorIndex other) const
{
	return m_area.m_simulation.m_hasFactions.isEnemy(getFaction(index), getFaction(other));
}
Point3D Actors::getNearestVisibleEnemyLocation(ActorIndex actor) const
{
	Point3D output;
	DistanceSquared outputDistance;
	Point3D location = m_location[actor];
	for(const ActorReference ref : m_canSee[actor])
	{
		ActorIndex enemy = ref.getIndex(m_referenceData);
		Point3D enemyLocation = m_location[enemy];
		DistanceSquared distance = enemyLocation.distanceToSquared(location);
		if(outputDistance > distance)
		{
			outputDistance = distance;
			output = enemyLocation;
		}
	}
	return output;
}
bool Actors::isAlly(ActorIndex index, ActorIndex other) const
{
	return m_area.m_simulation.m_hasFactions.isAlly(getFaction(index), getFaction(other));
}
//TODO: Zombies are not sentient.
bool Actors::isSentient(ActorIndex index) const { return AnimalSpecies::getSentient(m_species[index]); }
bool Actors::canMove(ActorIndex index) const
{
	return isAlive(index) && sleep_isAwake(index) && move_getSpeed(index) != 0;
}
void Actors::die(ActorIndex index, CauseOfDeath causeOfDeath)
{
	m_deathStep[index] = m_area.m_simulation.m_step;
	m_causeOfDeath[index] = causeOfDeath;
	combat_onDeath(index);
	move_onDeath(index);
	m_mustDrink[index]->unschedule();
	m_mustEat[index]->unschedule();
	m_mustSleep[index]->unschedule();
	if(m_project[index] != nullptr)
		m_project[index]->removeWorker(index);
	if(m_location[index].exists())
		maybeSetStatic(index);
	vision_clearRequestIfExists(index);
	move_pathRequestMaybeCancel(index);
	if(!isSentient(index) && hasFaction(index))
		m_area.m_hasHaulTools.unregisterYokeableActor(m_area, index);
	onRemove(index);
}
void Actors::passout(ActorIndex index, const Step)
{
	//TODO
	if(soldier_is(index))
		soldier_removeFromMaliceMap(index);
}
void Actors::leaveArea(ActorIndex index)
{
	combat_onLeaveArea(index);
	move_onLeaveArea(index);
	if(!isSentient(index) && hasFaction(index))
		m_area.m_hasHaulTools.unregisterYokeableActor(m_area, index);
	onRemove(index);
	location_clear(index);
}
void Actors::wait(ActorIndex index, Step duration)
{
	m_hasObjectives[index]->addTaskToStart(m_area, std::make_unique<WaitObjective>(m_area, duration, index));
}
void Actors::takeHit(ActorIndex index, Hit& hit, BodyPart& bodyPart)
{
	m_equipmentSet[index]->modifyImpact(m_area, hit, bodyPart.bodyPartType);
	m_body[index]->getHitDepth(hit, bodyPart);
	if(hit.depth != 0)
		m_body[index]->addWound(m_area, bodyPart, hit);
}
void Actors::setFaction(ActorIndex index, FactionId faction)
{
	m_faction[index] = faction;
	if(faction.empty())
		m_canReserve[index] = nullptr;
	else if(m_canReserve[index] == nullptr)
		m_canReserve[index] = std::make_unique<CanReserve>(faction);
	else
		m_canReserve[index]->setFaction(faction);
}
Mass Actors::getMass(ActorIndex index) const
{
	return getIntrinsicMass(index) + m_equipmentSet[index]->getMass() + canPickUp_getMass(index) + onDeck_getMass(index);
}
FullDisplacement Actors::getVolume(ActorIndex index) const
{
	return m_body[index]->getVolume(m_area);
}
Quantity Actors::getAgeInYears(ActorIndex index) const
{
	DateTime now(m_area.m_simulation.m_step);
	DateTime birthDate(m_birthStep[index]);
	Quantity differenceYears = Quantity::create(now.year - birthDate.year);
	if(now.day > birthDate.day)
		++differenceYears;
	return differenceYears;
}
Step Actors::getAge(ActorIndex index) const
{
	return m_area.m_simulation.m_step - m_birthStep[index];
}
std::string Actors::getActionDescription(ActorIndex index) const
{
	if(m_hasObjectives[index]->hasCurrent())
		return const_cast<HasObjectives&>(*m_hasObjectives[index].get()).getCurrent().name();
	return "no action";
}
Point3D Actors::getCombinedLocation(ActorIndex index) const
{
	if(!m_isPilot[index])
		return getLocation(index);
	else
	{
		ActorOrItemIndex isOnDeckOf = m_isOnDeckOf[index];
		if(isOnDeckOf.isActor())
			return getCombinedLocation(isOnDeckOf.getActor());
		else
		{
			ItemIndex vehicle = isOnDeckOf.getItem();
			Items& items = m_area.getItems();
			ActorOrItemIndex leader = items.getLeader(vehicle);
			if(leader.exists())
				// Horse drawn chariot or such.
				return leader.getLocation(m_area);
			else
				// Self propelled.
				return items.getLocation(vehicle);
		}
	}
}
ActorOrItemIndex Actors::getIsPiloting(ActorIndex index) const
{
	ActorOrItemIndex output;
	if(!m_isPilot[index])
		return ActorOrItemIndex::null();
	return m_isOnDeckOf[index];
}
void Actors::setBirthStep(ActorIndex index, Step step)
{
	m_birthStep[index] = step;
	m_canGrow[index]->updateGrowingStatus(m_area);
}
void Actors::takeFallDamage(ActorIndex index, Distance distance, MaterialTypeId materialType)
{
	Force force = Force::create(distance.get() * getMass(index).get() * Config::modifierToTurnMassTimesFallDistanceIntoForce / Config::hitsToDivideActorFallDamageInto);
	for(int i = 0; i < Config::hitsToDivideActorFallDamageInto; ++i)
	{
		auto& body = *m_body[index];
		BodyPart& hitPart = body.pickABodyPartByVolume(m_area.m_simulation);
		int area = Config::convertBodyPartVolumeToArea(BodyPartType::getVolume(hitPart.bodyPartType));
		//TODO: magic numbers.
		area = m_area.m_simulation.m_random.getInRange(int(area * 0.25), area);
		area = std::max(area, 1);
		Hit hit(area, force, materialType, WoundType::Bludgeon);
		takeHit(index, hit, hitPart);
	}
}
void Actors::resetMoveType(ActorIndex index)
{
	m_moveType[index] = AnimalSpecies::getMoveType(getSpecies(index));
	//TODO: add extra move types granted by skills and equipment.
}
bool Actors::tryToMoveSoAsNotOccuping(ActorIndex index, Point3D point)
{
	Space& space = m_area.getSpace();
	Point3D location = m_location[index];
	for(Point3D adjacent : space.getAdjacentWithEdgeAndCornerAdjacent(location))
		if(space.shape_anythingCanEnterEver(adjacent))
		{
			const Facing4& facing = point.getFacingTwords(adjacent);
			if(space.shape_shapeAndMoveTypeCanEnterEverOrCurrentlyWithFacing(adjacent, m_shape[index], m_moveType[index], facing, m_occupied[index]))
			{
				location_set(index, adjacent, location.getFacingTwords(adjacent));
				return true;
			}
		}
	return false;
}
ActorIndex Actors::moveTo(Actors& other, ActorIndex index)
{
	ActorIndex newIndex = Portables<Actors, ActorIndex, ActorReferenceIndex, true>::moveTo(other, index);
	other.m_id.add(m_id[index]);
	other.m_name.add(m_name[index]);
	other.m_species.add(m_species[index]);
	other.m_project.add(m_project[index]);
	other.m_birthStep.add(m_birthStep[index]);
	other.m_deathStep.add(m_deathStep[index]);
	other.m_causeOfDeath.add(m_causeOfDeath[index]);
	other.m_strength.add(m_strength[index]);
	other.m_strengthBonusOrPenalty.add(m_strengthBonusOrPenalty[index]);
	other.m_strengthModifier.add(m_strengthModifier[index]);
	other.m_agility.add(m_agility[index]);
	other.m_agilityBonusOrPenalty.add(m_agilityBonusOrPenalty[index]);
	other.m_agilityModifier.add(m_agilityModifier[index]);
	other.m_dextarity.add(m_dextarity[index]);
	other.m_dextarityBonusOrPenalty.add(m_dextarityBonusOrPenalty[index]);
	other.m_dextarityModifier.add(m_dextarityModifier[index]);
	other.m_adultHeight.add(m_adultHeight[index]);
	other.m_mass.add(m_mass[index]);
	other.m_massBonusOrPenalty.add(m_massBonusOrPenalty[index]);
	other.m_massModifier.add(m_massModifier[index]);
	other.m_unencomberedCarryMass.add(m_unencomberedCarryMass[index]);
	other.m_leadFollowPath.add(m_leadFollowPath[index]);
	other.m_hasObjectives.add(std::move(m_hasObjectives[index]));
	other.m_body.add(std::move(m_body[index]));
	other.m_body.back()->updateIndex(index, newIndex);
	ActorReference newReference = other.getReference(newIndex);
	ActorReference oldReference = getReference(index);
	m_mustSleep[index]->unschedule();
	other.m_mustSleep.add(std::move(m_mustSleep[index]));
	other.m_mustSleep.back()->onMove(other.m_area, newReference);
	m_mustDrink[index]->unschedule();
	other.m_mustDrink.add(std::move(m_mustDrink[index]));
	other.m_mustDrink.back()->onMove(other.m_area, newReference);
	m_mustEat[index]->unschedule();
	other.m_mustEat.add(std::move(m_mustEat[index]));
	other.m_mustEat.back()->onMove(other.m_area, newReference);
	m_needsSafeTemperature[index]->unschedule();
	other.m_needsSafeTemperature.add(std::move(m_needsSafeTemperature[index]));
	other.m_needsSafeTemperature.back()->onMove(other.m_area, newReference);
	other.m_canGrow.add(std::move(m_canGrow[index]));
	other.m_canGrow.back()->onMove(other.m_area, newReference);
	other.m_skillSet.add(m_skillSet[index]);
	other.m_canReserve.add(std::move(m_canReserve[index]));
	other.m_hasUniform.add(std::move(m_hasUniform[index]));
	other.m_equipmentSet.add(std::move(m_equipmentSet[index]));
	other.m_equipmentSet.back()->moveContentsFromTo(m_area.getItems(), other.m_area.getItems(), newIndex);
	if(m_carrying[index].exists())
	{
		other.m_carrying.add(m_carrying[index].moveTo(m_area, other.m_area));
		other.m_carrying.back().setCarrier(other.m_area, ActorOrItemIndex::create(newIndex));
	}
	else
		other.m_carrying.add();
	other.m_stamina.add(m_stamina[index]);
	other.m_canSee.add();
	other.m_canBeSeenBy.add();
	other.m_visionRange.add(m_visionRange[index]);
	other.m_onSight.add();
	other.m_coolDownEvent.resize(index + 1);
	other.m_meleeAttackTable.add(m_meleeAttackTable[index]);
	other.m_meleeAttackTableNonLethal.add(m_meleeAttackTableNonLethal[index]);
	other.m_targetedBy.add();
	other.m_target.add();
	other.m_onMissCoolDownMelee.add(m_onMissCoolDownMelee[index]);
	other.m_maxMeleeRange.add(m_maxMeleeRange[index]);
	other.m_maxMeleeRangeNonLethal.add(m_maxMeleeRangeNonLethal[index]);
	other.m_maxRange.add(m_maxRange[index]);
	other.m_coolDownDurationModifier.add(m_coolDownDurationModifier[index]);
	other.m_combatScore.add(m_combatScore[index]);
	other.m_combatScoreNonLethal.add(m_combatScoreNonLethal[index]);
	other.m_soldier.add(m_soldier[index]);
	other.m_moveEvent.resize(index + 1);
	other.m_pathRequest.add();
	other.m_path.add();
	other.m_destination.add();
	other.m_speedIndividual.add(m_speedIndividual[index]);
	other.m_speedActual.add(m_speedActual[index]);
	other.m_moveRetries.add(m_moveRetries[index]);
	other.m_psycology.add(std::move(m_psycology[index]));
	other.m_dialog.add(m_dialog[index]);
	other.m_expedition.add(m_expedition[index]);
	other.m_isPilot.add(m_isPilot[index]);
	m_area.m_simulation.m_actors.update(other.m_id[newIndex], other, newIndex);
	remove(index);
	return newIndex;
}
Percent Actors::getPercentGrown(ActorIndex index) const { return m_canGrow[index]->growthPercent(); }
void Actors::log(ActorIndex index) const
{
	std::cout << m_name[index];
	std::cout << "(" << AnimalSpecies::getName(m_species[index]) << ")";
	Portables<Actors, ActorIndex, ActorReferenceIndex, true>::log(index);
	if(objective_exists(index))
		std::cout << ", current objective: " << objective_getCurrentName(index);
	if(m_destination[index].exists())
		std::cout << ", destination: " << m_destination[index].toS();
	if(!m_path[index].empty())
		std::cout << ", path length: " << m_path[index].size();
	if(m_pathRequest[index] != nullptr)
		std::cout << ", path request exists";
	if(m_project[index] != nullptr)
		std::cout << ", project location: " << m_project[index]->getLocation().toS();
	if(m_carrying[index].exists())
	{
		std::cout << ", carrying: {";
		if(m_carrying[index].isActor())
			std::cout << "actor:" << getName(m_carrying[index].getActor());
		else
		{
			ItemIndex item = m_carrying[index].getItem();
			Items& items = m_area.getItems();
			ItemTypeId itemType = items.getItemType(item);
			std::cout << "item:" << ItemType::getName(itemType);
			if(ItemType::getIsGeneric(itemType))
				std::cout << ", quantity:" << std::to_string(items.getQuantity(item).get());
		}
		std::cout << "}";
	}
	std::cout << std::endl;
}
void Actors::satisfyNeeds(ActorIndex index)
{
	// Wake up if asleep.
	if(!m_mustSleep[index]->isAwake())
		m_mustSleep[index]->wakeUp(m_area);
	else
		m_mustSleep[index]->notTired(m_area);
	// Discard drink objective if exists.
	if(m_mustDrink[index]->getVolumeFluidRequested() != 0)
		m_mustDrink[index]->drink(m_area, m_mustDrink[index]->getVolumeFluidRequested());
	// Discard eat objective if exists.
	if(m_mustEat[index]->getMassFoodRequested() != 0)
		m_mustEat[index]->eat(m_area, m_mustEat[index]->getMassFoodRequested());
}
void Actors::noWander([[maybe_unused]] bool assert)
{
#ifdef DEBUG
	m_noWander = true;
	m_assertNoWander = assert;
#endif
}
// Sleep.
void Actors::sleep_do(ActorIndex index) { m_mustSleep[index]->sleep(m_area); }
void Actors::sleep_wakeUp(ActorIndex index){ m_mustSleep[index]->wakeUp(m_area); }
void Actors::sleep_wakeUpEarly(ActorIndex index){ m_mustSleep[index]->wakeUpEarly(m_area); }
void Actors::sleep_setSpot(ActorIndex index, Point3D location) { m_mustSleep[index]->setLocation(location); }
void Actors::sleep_makeTired(ActorIndex index) { m_mustSleep[index]->tired(m_area); }
void Actors::sleep_clearObjective(ActorIndex index) { m_mustSleep[index]->clearObjective(); }
void Actors::sleep_maybeClearSpot(ActorIndex index) { return m_mustSleep[index]->clearSleepSpot(); }
bool Actors::sleep_isAwake(ActorIndex index) const { return m_mustSleep[index]->isAwake(); }
bool Actors::sleep_isTired(ActorIndex index) const { return m_mustSleep[index]->isTired();}
Percent Actors::sleep_getPercentDoneSleeping(ActorIndex index) const { return m_mustSleep[index]->getSleepPercent(); }
Percent Actors::sleep_getPercentTired(ActorIndex index) const { return m_mustSleep[index]->getTiredPercent(); }
Point3D Actors::sleep_getSpot(ActorIndex index) const { return m_mustSleep[index]->getLocation(); }
bool Actors::sleep_hasTiredEvent(ActorIndex index) const { return m_mustSleep[index]->hasTiredEvent(); }
// Skills.
[[nodiscard]] SkillLevel Actors::skill_getLevel(ActorIndex index, const SkillTypeId skillType) const { return m_skillSet[index].get(skillType); }
void Actors::skill_addXp(ActorIndex index, const SkillTypeId skillType, const SkillExperiencePoints xp) { m_skillSet[index].addXp(skillType, xp); }
// CoolDownEvent.
AttackCoolDownEvent::AttackCoolDownEvent(Simulation& simulation, const Json& data) :
	ScheduledEvent(simulation, data["delay"].get<Step>(), data["start"].get<Step>())
{
	nlohmann::from_json(data, *static_cast<ScheduledEvent*>(this));
	data["actor"].get_to(m_actor);
}
void AttackCoolDownEvent::execute(Simulation&, Area* area) { area->getActors().combat_coolDownCompleted(m_actor); }
void AttackCoolDownEvent::clearReferences(Simulation&, Area* area) { area->getActors().m_coolDownEvent.clearPointer(m_actor); }
Json AttackCoolDownEvent::toJson() const
{
	Json output;
	nlohmann::to_json(output, *static_cast<const ScheduledEvent*>(this));
	output["actor"] = m_actor;
	return output;
}
