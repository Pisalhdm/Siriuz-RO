// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "highmagnumbreak.hpp"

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
constexpr int32 kHighMagnumBreakEffectId = 2485 + HN_HIGH_MAGNUM_BREAK; // 9124
constexpr int32 kHighMagnumBreakDurationMs = 630; // 40 frames @ 60 fps

std::unordered_map<int32, int32> highmagnumbreak_effect_timers;

	TIMER_FUNC(highmagnumbreak_remove_effect_timer) {
		auto it = highmagnumbreak_effect_timers.find(id);
		if (it != highmagnumbreak_effect_timers.end() && it->second == tid) {
			highmagnumbreak_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kHighMagnumBreakEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff



SkillHighMagnumBreak::SkillHighMagnumBreak() : SkillImplRecursiveDamageSplash(HN_HIGH_MAGNUM_BREAK) {
}


void SkillHighMagnumBreak::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const map_session_data* sd = BL_CAST(BL_PC, src);
	const status_data* sstatus = status_get_status_data(*src);

	// ความเสียหายพื้นฐาน: [Lv 1] 1600% ~ [Lv 10] 16000%
	skillratio += -100 + (1600 * skill_lv);

	// เพิ่มความเสียหายตามเลเวลของสกิล 독학-전투학 (HN_SELFSTUDY_TATICS) x 15%
	if (sd != nullptr)
		skillratio += pc_checkskill(sd, HN_SELFSTUDY_TATICS) * 15;

	// เพิ่มความเสียหายตามค่า POW ของผู้ร่าย
	skillratio += 5 * sstatus->pow;

	// เพิ่มความเสียหายตาม Base Level ของผู้ร่าย
	RE_LVL_DMOD(100);
}

//HetEff
void SkillHighMagnumBreak::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	// แบบที่ 1: เอฟเฟกต์จริงของสกิล HN_HIGH_MAGNUM_BREAK
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = highmagnumbreak_effect_timers.find(target->id); it != highmagnumbreak_effect_timers.end()) {
			delete_timer(it->second, highmagnumbreak_remove_effect_timer);
			highmagnumbreak_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kHighMagnumBreakEffectId, AREA, target);
		clif_specialeffect(target, kHighMagnumBreakEffectId, AREA);
		highmagnumbreak_effect_timers[target->id] = add_timer(gettick() + kHighMagnumBreakDurationMs, highmagnumbreak_remove_effect_timer, target->id, 0);
	}

	// สร้างความเสียหายรอบตัว 9x9 ช่อง (Splash Area: 4)
	skill_castend_damage_id(src, target, getSkillId(), skill_lv, tick, flag);
} //HetEff

//EFFOG
//void SkillHighMagnumBreak::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// =========================================================================
//	// การส่งแพ็กเก็ตเอฟเฟกต์สกิลไปยัง Client (ทำเป็น 2 แบบตามที่กำหนด):
//	// =========================================================================
//
//	// แบบที่ 1: เอฟเฟกต์จริงของสกิล HN_HIGH_MAGNUM_BREAK (ปิด // ไว้ รอตัวเกม EXE ใหม่ในอนาคต)
//	//clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	// แบบที่ 2: เอฟเฟกต์จำลองชั่วคราว (ยืมเอฟเฟกต์ของสกิล SM_MAGNUM รหัส 7 มาแสดงผลแทนในตอนนี้)
//	clif_skill_nodamage(src, *target, SM_MAGNUM, skill_lv);
//
//	// สร้างความเสียหายรอบตัว 9x9 ช่อง (Splash Area: 4)
//	skill_castend_damage_id(src, target, getSkillId(), skill_lv, tick, flag);
//}
