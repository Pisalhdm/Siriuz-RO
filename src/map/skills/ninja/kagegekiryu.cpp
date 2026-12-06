// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "kagegekiryu.hpp"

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
constexpr int32 kKagegekiryuEffectId = 2485 + SS_KAGEGEKIRYU; // 9118
constexpr int32 kKagegekiryuDurationMs = 1000; // kagegekiryu.str = 65 frames @ 60 fps

std::unordered_map<int32, int32> kagegekiryu_effect_timers;

	TIMER_FUNC(kagegekiryu_remove_effect_timer) {
		auto it = kagegekiryu_effect_timers.find(id);
		if (it != kagegekiryu_effect_timers.end() && it->second == tid) {
			kagegekiryu_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kKagegekiryuEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillKagegekiryu::SkillKagegekiryu() : SkillImplRecursiveDamageSplash(SS_KAGEGEKIRYU) {
}

void SkillKagegekiryu::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const status_data* sstatus = status_get_status_data(*src);
	const status_change* sc = status_get_sc(src);
	const map_session_data* sd = BL_CAST(BL_PC, src);

	if (sc != nullptr && sc->hasSCE(SC_NOBORU)) {
		// [차오르기]: ATK 850% * Lv ต่อฮิต
		skillratio += -100 + 850 * skill_lv;
	} else {
		// ปกติ: ATK 650% * Lv ต่อฮิต
		skillratio += -100 + 650 * skill_lv;
	}

	if (sd != nullptr)
		skillratio += 120 * pc_checkskill(sd, SS_KAGENOMAI);

	skillratio += 5 * sstatus->pow;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillKagegekiryu::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = kagegekiryu_effect_timers.find(target->id); it != kagegekiryu_effect_timers.end()) {
			delete_timer(it->second, kagegekiryu_remove_effect_timer);
			kagegekiryu_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kKagegekiryuEffectId, AREA, target);
		clif_specialeffect(target, kKagegekiryuEffectId, AREA);
		kagegekiryu_effect_timers[target->id] = add_timer(gettick() + kKagegekiryuDurationMs, kagegekiryu_remove_effect_timer, target->id, 0);
	}

	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillKagegekiryu::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//}