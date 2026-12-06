// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "fieldofkirin.hpp"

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
constexpr int32 kFieldOfKirinEffectId = 2485 + SOA_FIELD_OF_KIRIN; // 9122
constexpr int32 kFieldOfKirinDurationMs = 950; // field_of_kirin.str = 60 frames @ 60 fps

std::unordered_map<int32, int32> fieldofkirin_effect_timers;

	TIMER_FUNC(fieldofkirin_remove_effect_timer) {
		auto it = fieldofkirin_effect_timers.find(id);
		if (it != fieldofkirin_effect_timers.end() && it->second == tid) {
			fieldofkirin_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kFieldOfKirinEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillFieldOfKirin::SkillFieldOfKirin() : SkillImplRecursiveDamageSplash(SOA_FIELD_OF_KIRIN) {
}

void SkillFieldOfKirin::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const status_data* sstatus = status_get_status_data(*src);
	const status_change* sc = status_get_sc(src);
	const map_session_data* sd = BL_CAST(BL_PC, src);

	if (sc != nullptr && sc->hasSCE(SC_T_FIFTH_GOD)) {
		// [사방오행의 가호]: MATK 2800 / 4750 / 6700 / 8650 / 10600% ต่อฮิต
		skillratio += -100 + 850 + 1950 * skill_lv;
	} else {
		// [북쪽의 가호]: MATK 2400 / 3950 / 5500 / 7050 / 8600% ต่อฮิต
		skillratio += -100 + 850 + 1550 * skill_lv;
	}

	if (sd != nullptr)
		skillratio += 100 * pc_checkskill(sd, SOA_TALISMAN_MASTERY);

	skillratio += 5 * sstatus->spl;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillFieldOfKirin::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = fieldofkirin_effect_timers.find(target->id); it != fieldofkirin_effect_timers.end()) {
			delete_timer(it->second, fieldofkirin_remove_effect_timer);
			fieldofkirin_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kFieldOfKirinEffectId, AREA, target);
		clif_specialeffect(target, kFieldOfKirinEffectId, AREA);
		fieldofkirin_effect_timers[target->id] = add_timer(gettick() + kFieldOfKirinDurationMs, fieldofkirin_remove_effect_timer, target->id, 0);
	}

	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillFieldOfKirin::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//}