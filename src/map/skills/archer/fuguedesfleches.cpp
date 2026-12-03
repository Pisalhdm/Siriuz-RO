// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "fuguedesfleches.hpp"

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
constexpr int32 kFugueDesFlechesEffectId = 2485 + TR_FUGUE_DES_FLECHES; // 9115
constexpr int32 kFugueDesFlechesDurationMs = 1600; // 100 frames @ 60 fps (ถ้าใช้ min_ เปลี่ยนเป็น 720)

std::unordered_map<int32, int32> fuguedesfleches_effect_timers;

	TIMER_FUNC(fuguedesfleches_remove_effect_timer) {
		auto it = fuguedesfleches_effect_timers.find(id);
		if (it != fuguedesfleches_effect_timers.end() && it->second == tid) {
			fuguedesfleches_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kFugueDesFlechesEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff


SkillFugueDesFleches::SkillFugueDesFleches() : SkillImplRecursiveDamageSplash(TR_FUGUE_DES_FLECHES) {
}

void SkillFugueDesFleches::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const map_session_data* sd = BL_CAST(BL_PC, src);
	const status_change* sc = status_get_sc(src);
	const status_data* sstatus = status_get_status_data(*src);

	// คำนวณความเสียหายพื้นฐานต่อ 1 ครั้ง (1회당 ATK)
	if (sc != nullptr && sc->hasSCE(SC_MYSTIC_SYMPHONY)) {
		// เมื่ออยู่ในสถานะ Mystic Symphony (TR_MYSTIC_SYMPHONY)
		// [Lv 1]: 550%, [Lv 2]: 900%, [Lv 3]: 1250%, [Lv 4]: 1600%, [Lv 5]: 1950%
		// สูตรคำนวณ: 200 + (350 * skill_lv) %
		skillratio += -100 + 200 + 350 * skill_lv;
	} else {
		// สถานะปกติ
		// [Lv 1]: 550%, [Lv 2]: 800%, [Lv 3]: 1050%, [Lv 4]: 1300%, [Lv 5]: 1550%
		// สูตรคำนวณ: 300 + (250 * skill_lv) %
		skillratio += -100 + 300 + 250 * skill_lv;
	}

	// เพิ่มความเสียหายตามค่า CON เมื่อเรียนรู้สกิล Stage Manner (TR_STAGE_MANNER)
	if (sd != nullptr && pc_checkskill(sd, TR_STAGE_MANNER) > 0)
		skillratio += 5 * sstatus->con;

	// เพิ่มความเสียหายตาม Base Level ของผู้ร่าย
	RE_LVL_DMOD(100);
}

//HetEff
void SkillFugueDesFleches::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	// แบบที่ 1: เอฟเฟกต์จริงของสกิล TR_FUGUE_DES_FLECHES
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = fuguedesfleches_effect_timers.find(target->id); it != fuguedesfleches_effect_timers.end()) {
			delete_timer(it->second, fuguedesfleches_remove_effect_timer);
			fuguedesfleches_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kFugueDesFlechesEffectId, AREA, target);
		clif_specialeffect(target, kFugueDesFlechesEffectId, AREA);
		fuguedesfleches_effect_timers[target->id] = add_timer(gettick() + kFugueDesFlechesDurationMs, fuguedesfleches_remove_effect_timer, target->id, 0);
	}

	// กระจายความเสียหายรอบตัวเป้าหมาย (Splash Area: 5x5 ใน Lv 1-2 และ 7x7 ใน Lv 3-5)
	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillFugueDesFleches::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	// =========================================================================
//	// การส่งแพ็กเก็ตเอฟเฟกต์สกิลไปยัง Client (ทำเป็น 2 แบบตามที่กำหนด):
//	// =========================================================================
//
//	// แบบที่ 1: เอฟเฟกต์จริงของสกิล TR_FUGUE_DES_FLECHES (ปิด // ไว้ รอตัวเกม EXE รองรับในอนาคต)
//	//clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	// แบบที่ 2: เอฟเฟกต์จำลองชั่วคราว (ยืมเอฟเฟกต์ของสกิล TR_RHYTHMICAL_WAVE รหัส 6521 มาแสดงผลแทนในตอนนี้)
//	clif_skill_nodamage(src, *target, TR_RHYTHMICAL_WAVE, skill_lv);
//
//	// กระจายความเสียหายรอบตัวเป้าหมาย (Splash Area: 5x5 ใน Lv 1-2 และ 7x7 ใน Lv 3-5)
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//}

