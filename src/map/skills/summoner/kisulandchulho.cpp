// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "kisulandchulho.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

#include "map/map.hpp"

namespace {
constexpr int32 kKisulAndChulhoEffectId = 2485 + SH_KI_SUL_AND_CHUL_HO; // 9125
constexpr int32 kKisulAndChulhoDurationMs = 1200; // ki_sul_and_chul_ho.str = 80 frames @ 60 fps

std::unordered_map<int32, int32> kisulandchulho_effect_timers;

	TIMER_FUNC(kisulandchulho_remove_effect_timer) {
		auto it = kisulandchulho_effect_timers.find(id);
		if (it != kisulandchulho_effect_timers.end() && it->second == tid) {
			kisulandchulho_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kKisulAndChulhoEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillKisulAndChulho::SkillKisulAndChulho() : StatusSkillImpl(SH_KI_SUL_AND_CHUL_HO) {
}

//HetEff
void SkillKisulAndChulho::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	sc_type type = skill_get_sc(getSkillId());
	if (type == SC_NONE)
		return;

	if (!clif_skill_nodamage(src, *target, getSkillId(), skill_lv, sc_start(src, target, type, 100, skill_lv, skill_get_time(getSkillId(), skill_lv))))
		return;

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = kisulandchulho_effect_timers.find(target->id); it != kisulandchulho_effect_timers.end()) {
			delete_timer(it->second, kisulandchulho_remove_effect_timer);
			kisulandchulho_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kKisulAndChulhoEffectId, AREA, target);
		clif_specialeffect(target, kKisulAndChulhoEffectId, AREA);
		kisulandchulho_effect_timers[target->id] = add_timer(gettick() + kKisulAndChulhoDurationMs, kisulandchulho_remove_effect_timer, target->id, 0);
	}
} //HetEff

//EffOG
//void SkillKisulAndChulho::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//}
//	StatusSkillImpl::castendNoDamageId(src, target, skill_lv, tick, flag);