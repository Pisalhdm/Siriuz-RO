// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "kisulandhyunrok.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

#include "map/map.hpp"

namespace {
constexpr int32 kKisulAndHyunrokEffectId = 2485 + SH_KI_SUL_AND_HYUN_ROK; // 9126
constexpr int32 kKisulAndHyunrokDurationMs = 1250; // ki_sul_and_hyun_rok.str = 80 frames @ 60 fps

std::unordered_map<int32, int32> kisulandhyunrok_effect_timers;

	TIMER_FUNC(kisulandhyunrok_remove_effect_timer) {
		auto it = kisulandhyunrok_effect_timers.find(id);
		if (it != kisulandhyunrok_effect_timers.end() && it->second == tid) {
			kisulandhyunrok_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kKisulAndHyunrokEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillKisulAndHyunrok::SkillKisulAndHyunrok() : StatusSkillImpl(SH_KI_SUL_AND_HYUN_ROK) {
}

//HetEff
void SkillKisulAndHyunrok::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	sc_type type = skill_get_sc(getSkillId());
	if (type == SC_NONE)
		return;

	if (!clif_skill_nodamage(src, *target, getSkillId(), skill_lv, sc_start(src, target, type, 100, skill_lv, skill_get_time(getSkillId(), skill_lv))))
		return;

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = kisulandhyunrok_effect_timers.find(target->id); it != kisulandhyunrok_effect_timers.end()) {
			delete_timer(it->second, kisulandhyunrok_remove_effect_timer);
			kisulandhyunrok_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kKisulAndHyunrokEffectId, AREA, target);
		clif_specialeffect(target, kKisulAndHyunrokEffectId, AREA);
		kisulandhyunrok_effect_timers[target->id] = add_timer(gettick() + kKisulAndHyunrokDurationMs, kisulandhyunrok_remove_effect_timer, target->id, 0);
	}
} //HetEff

//EffOG
//void SkillKisulAndHyunrok::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	StatusSkillImpl::castendNoDamageId(src, target, skill_lv, tick, flag);
//}