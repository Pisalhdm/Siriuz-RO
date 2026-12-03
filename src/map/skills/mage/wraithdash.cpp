// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "wraithdash.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/pc.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"
#include "map/unit.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

#include "map/map.hpp"

namespace {
constexpr int32 kWraithDashEffectId = 2485 + AG_WRAITH_DASH; // 9099
constexpr int32 kWraithDashDurationMs = 1200; // 80 frames @ 60 fps

std::unordered_map<int32, int32> wraithdash_effect_timers;

	TIMER_FUNC(wraithdash_remove_effect_timer) {
		auto it = wraithdash_effect_timers.find(id);
		if (it != wraithdash_effect_timers.end() && it->second == tid) {
			wraithdash_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kWraithDashEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillWraithDash::SkillWraithDash() : SkillImplRecursiveDamageSplash(AG_WRAITH_DASH) {
}

void SkillWraithDash::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	// =========================================================================
	// การส่งแพ็กเก็ตเอฟเฟกต์สกิลไปยัง Client (ทำเป็น 2 แบบตามที่กำหนด):
	// =========================================================================

	// แบบที่ 1: เอฟเฟกต์จริงของสกิล AG_WRAITH_DASH (ปิด // ไว้ รอตัวเกม EXE ใหม่ในอนาคต)
	//clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
	// แบบที่ 2: เอฟเฟกต์จำลองชั่วคราว (ยืมเอฟเฟกต์ของสกิล SKE_DAWN_BREAK มาแสดงผลแทนในตอนนี้)
	//clif_skill_nodamage(src, *target, SKE_DAWN_BREAK, skill_lv);
	
	//HetEff
	if (target != nullptr && target->prev != nullptr) {
		if (auto it = wraithdash_effect_timers.find(target->id); it != wraithdash_effect_timers.end()) {
			delete_timer(it->second, wraithdash_remove_effect_timer);
			wraithdash_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kWraithDashEffectId, AREA, target);
		clif_specialeffect(target, kWraithDashEffectId, AREA);
		wraithdash_effect_timers[target->id] = add_timer(gettick() + kWraithDashDurationMs, wraithdash_remove_effect_timer, target->id, 0);
	} //HetEff

	// 1. สร้างความเสียหายเวทมนตร์ธาตุวิญญาณรอบตัว 9x9 ช่อง (Splash Area: 4)
	skill_castend_damage_id(src, target, getSkillId(), skill_lv, tick, flag);
	// 2. พุ่งไปข้างหน้า 7 ช่อง ตามทิศทางที่ตัวละครกำลังหันหน้าอยู่
	int16 blew_count = skill_get_blewcount(getSkillId(), skill_lv);
	if (blew_count <= 0)
		blew_count = 7;
	uint8 dir = (unit_getdir(src) + 4) % 8; // กลับทิศทางจากด้านหลังเป็นพุ่งไปข้างหน้า
	skill_blown(src, target, blew_count, dir, BLOWN_IGNORE_NO_KNOCKBACK);
}

void SkillWraithDash::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	// [Lv 1]: MATK 7000%
	// [Lv 2]: MATK 11000%
	// [Lv 3]: MATK 15000%
	// สูตรคำนวณ: 3000 + (4000 * skill_lv) %
	skillratio += -100 + 3000 + 4000 * skill_lv;
	RE_LVL_DMOD(100);
}