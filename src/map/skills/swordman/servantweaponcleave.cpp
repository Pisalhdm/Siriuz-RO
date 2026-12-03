// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "servantweaponcleave.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/pc.hpp"
#include "map/status.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

#include "map/map.hpp"
#include "map/skill.hpp"

namespace {
constexpr int32 kServantWeaponCleaveEffectId = 2485 + DK_SERVANT_W_CLEAVE; // 9093
constexpr int32 kServantWeaponCleaveDurationMs = 700; // ปรับเพิ่ม/ลดได้หากเอฟเฟคตัดเร็วหรือช้าไป

std::unordered_map<int32, int32> servantweaponcleave_effect_timers;

	TIMER_FUNC(servantweaponcleave_remove_effect_timer) {
		auto it = servantweaponcleave_effect_timers.find(id);
		if (it != servantweaponcleave_effect_timers.end() && it->second == tid) {
			servantweaponcleave_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kServantWeaponCleaveEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillServantWeaponCleave::SkillServantWeaponCleave() : WeaponSkillImpl(DK_SERVANT_W_CLEAVE) {
}

void SkillServantWeaponCleave::modifyDamageData(Damage& dmg, const block_list& src, const block_list& target, uint16 skill_lv) const {
	const status_change* sc = status_get_sc(&src);

	// หากผู้ร่ายมีบัฟ Vigor (SC_VIGOR) โจมตี 4 ครั้ง หากไม่มีโจมตี 3 ครั้ง
	if (sc != nullptr && sc->hasSCE(SC_VIGOR))
		dmg.div_ = 4;
	else
		dmg.div_ = 3;
}

void SkillServantWeaponCleave::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const status_change* sc = status_get_sc(src);
	const status_data* sstatus = status_get_status_data(*src);

	if (sc != nullptr && sc->hasSCE(SC_VIGOR)) {
		// เมื่อมีผลบัฟ Vigor (SC_VIGOR): 1200% / 2250% / 3300% / 4350% / 5400% ต่อฮิต
		skillratio += -100 + 150 + 1050 * skill_lv;
	} else {
		// สถานะปกติ: 1050% / 1800% / 2550% / 3300% / 4050% ต่อฮิต
		skillratio += -100 + 300 + 750 * skill_lv;
	}

	// เพิ่มความเสียหายตามค่า POW และ Base Level ของผู้ร่าย
	skillratio += 5 * sstatus->pow;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillServantWeaponCleave::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = servantweaponcleave_effect_timers.find(target->id); it != servantweaponcleave_effect_timers.end()) {
			delete_timer(it->second, servantweaponcleave_remove_effect_timer);
			servantweaponcleave_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kServantWeaponCleaveEffectId, AREA, target);
		clif_specialeffect(target, kServantWeaponCleaveEffectId, AREA);
		servantweaponcleave_effect_timers[target->id] = add_timer(gettick() + kServantWeaponCleaveDurationMs, servantweaponcleave_remove_effect_timer, target->id, 0);
	}

	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillServantWeaponCleave::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคตที่รองรับเอฟเฟค DK_SERVANT_W_CLEAVE โดยตรง
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
//}