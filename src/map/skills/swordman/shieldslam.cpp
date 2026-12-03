// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "shieldslam.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/pc.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"
#include "map/unit.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

namespace {
constexpr int32 kShieldSlamEffectId = 2485 + IG_SHIELD_SLAM; // 9094
constexpr int32 kShieldSlamDurationMs = 700; // ปรับเพิ่ม/ลดได้หากเอฟเฟคตัดเร็วหรือช้าไป

std::unordered_map<int32, int32> shieldslam_effect_timers;

	TIMER_FUNC(shieldslam_remove_effect_timer) {
		auto it = shieldslam_effect_timers.find(id);
		if (it != shieldslam_effect_timers.end() && it->second == tid) {
			shieldslam_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kShieldSlamEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillShieldSlam::SkillShieldSlam() : SkillImplRecursiveDamageSplash(IG_SHIELD_SLAM) {
}

void SkillShieldSlam::modifyDamageData(Damage& dmg, const block_list& src, const block_list& target, uint16 skill_lv) const {
	const status_change* sc = status_get_sc(&src);

	// หากมีบัฟ Holy Shield (SC_HOLY_S) คิดเป็นกายภาพระยะไกล หากไม่มีคิดเป็นกายภาพระยะใกล้
	if (sc != nullptr && sc->hasSCE(SC_HOLY_S)) {
		dmg.flag = (dmg.flag & ~BF_SHORT) | BF_LONG;
	} else {
		dmg.flag = (dmg.flag & ~BF_LONG) | BF_SHORT;
	}
}

void SkillShieldSlam::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const map_session_data* sd = BL_CAST(BL_PC, src);
	const status_data* sstatus = status_get_status_data(*src);
	uint8 shield_mastery_lv = (sd != nullptr) ? pc_checkskill(sd, IG_SHIELD_MASTERY) : 0;

	// [Lv 1..5] : 5000 / 9000 / 13000 / 17000 / 21000 + (IG_SHIELD_MASTERY Lv x 300)%
	skillratio += -100 + 1000 + 4000 * skill_lv;
	skillratio += shield_mastery_lv * 300;
	skillratio += 5 * sstatus->pow;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillShieldSlam::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	uint8 dir = DIR_NORTHEAST;

	if (target->x != src->x || target->y != src->y)
		dir = map_calc_dir(target, src->x, src->y);

	// พุ่งเข้าไปยืน 1 ช่องด้านหน้าเป้าหมายก่อนโจมตีกระจาย 7x7
	if (skill_check_unit_movepos(5, src, target->x + dirx[dir], target->y + diry[dir], 0, 1))
		clif_blown(src);

	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = shieldslam_effect_timers.find(target->id); it != shieldslam_effect_timers.end()) {
			delete_timer(it->second, shieldslam_remove_effect_timer);
			shieldslam_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kShieldSlamEffectId, AREA, target);
		clif_specialeffect(target, kShieldSlamEffectId, AREA);
		shieldslam_effect_timers[target->id] = add_timer(gettick() + kShieldSlamDurationMs, shieldslam_remove_effect_timer, target->id, 0);
	}

	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillShieldSlam::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคตที่รองรับเอฟเฟค IG_SHIELD_SLAM โดยตรง
//	uint8 dir = DIR_NORTHEAST;
//
//	if (target->x != src->x || target->y != src->y)
//		dir = map_calc_dir(target, src->x, src->y);
//
//	if (skill_check_unit_movepos(5, src, target->x + dirx[dir], target->y + diry[dir], 0, 1))
//		clif_blown(src);
//
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//}