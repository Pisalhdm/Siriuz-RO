// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "noboru.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/pc.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

#include "map/map.hpp"

namespace {
constexpr int32 kNoboruEffectId = 2485 + SS_NOBORU; // 9117
constexpr int32 kNoboruDurationMs = 1080; // noboru.str = 65 frames @ 60 fps

std::unordered_map<int32, int32> noboru_effect_timers;

	TIMER_FUNC(noboru_remove_effect_timer) {
		auto it = noboru_effect_timers.find(id);
		if (it != noboru_effect_timers.end() && it->second == tid) {
			noboru_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kNoboruEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillNoboru::SkillNoboru() : StatusSkillImpl(SS_NOBORU) {
}

//HetEff
void SkillNoboru::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	sc_type type = skill_get_sc(getSkillId());
	if (type == SC_NONE)
		return;

	if (!clif_skill_nodamage(src, *target, getSkillId(), skill_lv, sc_start(src, target, type, 100, skill_lv, skill_get_time(getSkillId(), skill_lv))))
		return;

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = noboru_effect_timers.find(target->id); it != noboru_effect_timers.end()) {
			delete_timer(it->second, noboru_remove_effect_timer);
			noboru_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kNoboruEffectId, AREA, target);
		clif_specialeffect(target, kNoboruEffectId, AREA);
		noboru_effect_timers[target->id] = add_timer(gettick() + kNoboruDurationMs, noboru_remove_effect_timer, target->id, 0);
	}
} //HetEff

//EffOG
//void SkillNoboru::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	StatusSkillImpl::castendNoDamageId(src, target, skill_lv, tick, flag);
//}