// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "plumepiercer.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

#include "map/map.hpp"

namespace {
constexpr int32 kPlumePiercerEffectId = 2485 + AT_PLUME_PIERCER; // 9127
constexpr int32 kPlumePiercerDurationMs = 900; // plume_piercer.str = 60 frames @ 60 fps

std::unordered_map<int32, int32> plumepiercer_effect_timers;

	TIMER_FUNC(plumepiercer_remove_effect_timer) {
		auto it = plumepiercer_effect_timers.find(id);
		if (it != plumepiercer_effect_timers.end() && it->second == tid) {
			plumepiercer_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kPlumePiercerEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillPlumePiercer::SkillPlumePiercer() : SkillImplRecursiveDamageSplash(AT_PLUME_PIERCER) {
}

void SkillPlumePiercer::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const status_data* sstatus = status_get_status_data(*src);

	// [Lv 1..5]: ATK 900 / 1800 / 2700 / 3600 / 4500% ต่อฮิต (4 ฮิต)
	skillratio += -100 + 900 * skill_lv;
	skillratio += 5 * sstatus->con;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillPlumePiercer::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = plumepiercer_effect_timers.find(target->id); it != plumepiercer_effect_timers.end()) {
			delete_timer(it->second, plumepiercer_remove_effect_timer);
			plumepiercer_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kPlumePiercerEffectId, AREA, target);
		clif_specialeffect(target, kPlumePiercerEffectId, AREA);
		plumepiercer_effect_timers[target->id] = add_timer(gettick() + kPlumePiercerDurationMs, plumepiercer_remove_effect_timer, target->id, 0);
	}

	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillPlumePiercer::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//}