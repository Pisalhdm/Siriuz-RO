// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "windcutterturbo.hpp"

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
constexpr int32 kWindCutterTurboEffectId = 2485 + HN_WIND_CUTTER_TURBO; // 9123
constexpr int32 kWindCutterTurboDurationMs = 750; // 45 frames @ 60 fps

std::unordered_map<int32, int32> windcutterturbo_effect_timers;

	TIMER_FUNC(windcutterturbo_remove_effect_timer) {
		auto it = windcutterturbo_effect_timers.find(id);
		if (it != windcutterturbo_effect_timers.end() && it->second == tid) {
			windcutterturbo_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kWindCutterTurboEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff


SkillWindCutterTurbo::SkillWindCutterTurbo() : SkillImplRecursiveDamageSplash(HN_WIND_CUTTER_TURBO) {
}

void SkillWindCutterTurbo::modifyDamageData(Damage& dmg, const block_list& src, const block_list& target, uint16 skill_lv) const {
	// บังคับให้การโจมตีเป็นประเภทกายภาพระยะไกล (Ranged Physical) เสมอ แม้จะยืนชิดกับเป้าหมาย
	dmg.flag |= BF_LONG;
	dmg.flag &= ~BF_SHORT;
}

void SkillWindCutterTurbo::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const map_session_data* sd = BL_CAST(BL_PC, src);
	const status_data* sstatus = status_get_status_data(*src);

	// ความเสียหายต่อ 1 ครั้ง: [Lv 1] 550% ~ [Lv 10] 5500% (สูตร: 550 * skill_lv)
	skillratio += -100 + (550 * skill_lv);

	// เพิ่มความเสียหายตามเลเวลของสกิล 독학-전투학 (HN_SELFSTUDY_TATICS) x 15%
	if (sd != nullptr)
		skillratio += pc_checkskill(sd, HN_SELFSTUDY_TATICS) * 15;

	// เพิ่มความเสียหายตามค่า POW ของผู้ร่าย
	skillratio += 5 * sstatus->pow;

	// เพิ่มความเสียหายตาม Base Level ของผู้ร่าย
	RE_LVL_DMOD(100);
}
//HetEff
void SkillWindCutterTurbo::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	// แบบที่ 1: เอฟเฟกต์จริงของสกิล HN_WIND_CUTTER_TURBO
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = windcutterturbo_effect_timers.find(target->id); it != windcutterturbo_effect_timers.end()) {
			delete_timer(it->second, windcutterturbo_remove_effect_timer);
			windcutterturbo_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kWindCutterTurboEffectId, AREA, target);
		clif_specialeffect(target, kWindCutterTurboEffectId, AREA);
		windcutterturbo_effect_timers[target->id] = add_timer(gettick() + kWindCutterTurboDurationMs, windcutterturbo_remove_effect_timer, target->id, 0);
	}

	// กระจายความเสียหายรอบตัวเป้าหมาย 7x7 ช่อง (Splash Area: 3)
	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
} //HetEff

//EFFOG
//void SkillWindCutterTurbo::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	// =========================================================================
//	// การส่งแพ็กเก็ตเอฟเฟกต์สกิลไปยัง Client (ทำเป็น 2 แบบตามที่กำหนด):
//	// =========================================================================
//
//	// แบบที่ 1: เอฟเฟกต์จริงของสกิล HN_WIND_CUTTER_TURBO (ปิด // ไว้ รอตัวเกม EXE ใหม่ในอนาคต)
//	//clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	// แบบที่ 2: เอฟเฟกต์จำลองชั่วคราว (ยืมเอฟเฟกต์ของสกิล RK_WINDCUTTER รหัส 2005 มาแสดงผลแทนในตอนนี้)
//	clif_skill_nodamage(src, *target, RK_WINDCUTTER, skill_lv);
//
//	// กระจายความเสียหายรอบตัวเป้าหมาย 7x7 ช่อง (Splash Area: 3)
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//}