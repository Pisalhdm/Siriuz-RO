// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "fragmentbolt.hpp"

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
constexpr int32 kFragmentBoltEffectId = 2485 + WH_FRAGMENT_BOLT; // 9109
constexpr int32 kFragmentBoltDurationMs = 900; // fragment_bolt.str = 60 frames @ 60 fps

std::unordered_map<int32, int32> fragmentbolt_effect_timers;

	TIMER_FUNC(fragmentbolt_remove_effect_timer) {
		auto it = fragmentbolt_effect_timers.find(id);
		if (it != fragmentbolt_effect_timers.end() && it->second == tid) {
			fragmentbolt_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kFragmentBoltEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillFragmentBolt::SkillFragmentBolt() : SkillImplRecursiveDamageSplash(WH_FRAGMENT_BOLT) {
}

void SkillFragmentBolt::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const status_data* sstatus = status_get_status_data(*src);

	// [Lv 1..5]: ATK 3800 / 4600 / 5400 / 6200 / 7000% ต่อฮิต
	skillratio += -100 + 3000 + 800 * skill_lv;
	skillratio += 5 * sstatus->con;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillFragmentBolt::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = fragmentbolt_effect_timers.find(target->id); it != fragmentbolt_effect_timers.end()) {
			delete_timer(it->second, fragmentbolt_remove_effect_timer);
			fragmentbolt_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kFragmentBoltEffectId, AREA, target);
		clif_specialeffect(target, kFragmentBoltEffectId, AREA);
		fragmentbolt_effect_timers[target->id] = add_timer(gettick() + kFragmentBoltDurationMs, fragmentbolt_remove_effect_timer, target->id, 0);
	}

	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillFragmentBolt::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//}