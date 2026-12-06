// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "naturerage.hpp"

#include <algorithm>
#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/pc.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"

#include "skill_factory_druid.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

#include "map/map.hpp"

namespace {
constexpr int32 kNatureRageEffectId = 2485 + AT_NATURE_RAGE; // 9128
constexpr int32 kNatureRageDurationMs = 830; // nature_rage.str = 50 frames @ 60 fps

std::unordered_map<int32, int32> naturerage_effect_timers;

	TIMER_FUNC(naturerage_remove_effect_timer) {
		auto it = naturerage_effect_timers.find(id);
		if (it != naturerage_effect_timers.end() && it->second == tid) {
			naturerage_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kNatureRageEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillNatureRage::SkillNatureRage() : SkillImpl(AT_NATURE_RAGE) {
}

void SkillNatureRage::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	// [Lv 1..5]: MATK 700 / 1400 / 2100 / 2800 / 3500% ต่อฮิต (5 ฮิต)
	skillratio += -100 + 700 * skill_lv;
}

//HetEff
void SkillNatureRage::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = naturerage_effect_timers.find(target->id); it != naturerage_effect_timers.end()) {
			delete_timer(it->second, naturerage_remove_effect_timer);
			naturerage_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kNatureRageEffectId, AREA, target);
		clif_specialeffect(target, kNatureRageEffectId, AREA);
		naturerage_effect_timers[target->id] = add_timer(gettick() + kNatureRageDurationMs, naturerage_remove_effect_timer, target->id, 0);
	}

	status_change* sc = status_get_sc(src);
	if (sc != nullptr) {
		if (sc->hasSCE(SC_TRUTH_OF_WIND)) {
			// ได้รับสถานะ Charge +1 สแต็ค โดยไม่ร่ายสกิลเสริมพลังเมื่ออยู่ในสถานะ Overcharge
			SkillFactoryDruid::addThunderingCharge(src, getSkillId(), skill_lv, 1);
		} else if (sc->hasSCE(SC_TRUTH_OF_EARTH)) {
			// ได้รับสถานะ Growth +2 สแต็ค (สูงสุด 12 สแต็ค) โดยไม่ร่ายสกิล Ground Bloom
			map_session_data* sd = BL_CAST(BL_PC, src);
			if (sd != nullptr && pc_checkskill(sd, KR_EARTH_BUD) > 0) {
				int32 stacks = 2;
				if (sc->hasSCE(SC_GROUND_GROW)) {
					stacks += sc->getSCE(SC_GROUND_GROW)->val3;
				}
				stacks = std::min(12, stacks);
				status_change_start(src, src, SC_GROUND_GROW, 10000, 0, 0, stacks, 0, 10000, SCSTART_NOAVOID);
			}
		}
	}

	skill_attack(skill_get_type(getSkillId()), src, src, target, getSkillId(), skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillNatureRage::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	status_change* sc = status_get_sc(src);
//	if (sc != nullptr) {
//		if (sc->hasSCE(SC_TRUTH_OF_WIND)) {
//			SkillFactoryDruid::addThunderingCharge(src, getSkillId(), skill_lv, 1);
//		} else if (sc->hasSCE(SC_TRUTH_OF_EARTH)) {
//			map_session_data* sd = BL_CAST(BL_PC, src);
//			if (sd != nullptr && pc_checkskill(sd, KR_EARTH_BUD) > 0) {
//				int32 stacks = 2;
//				if (sc->hasSCE(SC_GROUND_GROW)) {
//					stacks += sc->getSCE(SC_GROUND_GROW)->val3;
//				}
//				stacks = std::min(12, stacks);
//				status_change_start(src, src, SC_GROUND_GROW, 10000, 0, 0, stacks, 0, 10000, SCSTART_NOAVOID);
//			}
//		}
//	}
//
//	skill_attack(skill_get_type(getSkillId()), src, src, target, getSkillId(), skill_lv, tick, flag);
//}