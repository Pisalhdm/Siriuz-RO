// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "overdriveprotocal.hpp"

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
constexpr int32 kOverdriveProtocalEffectId = 2485 + MT_OVERDRIVE_PROTOCAL; // 9095
constexpr int32 kOverdriveProtocalDurationMs = 1000; // overdrive_protocal.str = 60 frames @ 60 fps

std::unordered_map<int32, int32> overdriveprotocal_effect_timers;

	TIMER_FUNC(overdriveprotocal_remove_effect_timer) {
		auto it = overdriveprotocal_effect_timers.find(id);
		if (it != overdriveprotocal_effect_timers.end() && it->second == tid) {
			overdriveprotocal_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kOverdriveProtocalEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillOverdriveProtocal::SkillOverdriveProtocal() : SkillImplRecursiveDamageSplash(MT_OVERDRIVE_PROTOCAL) {
}

void SkillOverdriveProtocal::modifyDamageData(Damage& dmg, const block_list& src, const block_list& target, uint16 skill_lv) const {
	const status_change* sc = status_get_sc(&src);

	// ปกติโจมตี 2 ครั้ง หากอัญเชิญ ABR: Dual Cannon อยู่จะโจมตี 4 ครั้ง
	if (sc != nullptr && sc->hasSCE(SC_ABR_DUAL_CANNON))
		dmg.div_ = 4;
	else
		dmg.div_ = 2;
}

void SkillOverdriveProtocal::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const map_session_data* sd = BL_CAST(BL_PC, src);
	const status_data* sstatus = status_get_status_data(*src);

	// [Lv 1..4]: 3650 / 4700 / 5750 / 6800% + (ABR Mastery Lv x 50)% ต่อฮิต
	skillratio += -100 + 2600 + 1050 * skill_lv;
	skillratio += 50 * pc_checkskill(sd, MT_ABR_M);
	skillratio += 5 * sstatus->pow;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillOverdriveProtocal::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = overdriveprotocal_effect_timers.find(target->id); it != overdriveprotocal_effect_timers.end()) {
			delete_timer(it->second, overdriveprotocal_remove_effect_timer);
			overdriveprotocal_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kOverdriveProtocalEffectId, AREA, target);
		clif_specialeffect(target, kOverdriveProtocalEffectId, AREA);
		overdriveprotocal_effect_timers[target->id] = add_timer(gettick() + kOverdriveProtocalDurationMs, overdriveprotocal_remove_effect_timer, target->id, 0);
	}

	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillOverdriveProtocal::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//}