// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "punitio.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/pc.hpp"
#include "map/status.hpp"
#include "map/unit.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

#include "map/skill.hpp"

namespace {
constexpr int32 kPunitioEffectId = 2485 + CD_PUNITIO; // 9106
constexpr int32 kPunitioDurationMs = 700; // ปรับเพิ่ม/ลดได้หากเอฟเฟคตัดเร็วหรือช้าไป

std::unordered_map<int32, int32> punitio_effect_timers;

	TIMER_FUNC(punitio_remove_effect_timer) {
		auto it = punitio_effect_timers.find(id);
		if (it != punitio_effect_timers.end() && it->second == tid) {
			punitio_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kPunitioEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillPunitio::SkillPunitio() : WeaponSkillImpl(CD_PUNITIO) {
}

void SkillPunitio::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const map_session_data* sd = BL_CAST(BL_PC, src);
	const status_data* sstatus = status_get_status_data(*src);
	uint8 mace_book_lv = (sd != nullptr) ? pc_checkskill(sd, CD_MACE_BOOK_M) : 0;

	// [Lv 1..5] : 1550 / 2100 / 2650 / 3200 / 3750 + (CD_MACE_BOOK_M Lv x 35)% ต่อฮิต
	skillratio += -100 + 1000 + 550 * skill_lv;
	skillratio += mace_book_lv * 35;
	skillratio += 5 * sstatus->pow;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillPunitio::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	uint8 dir = DIR_NORTHEAST;

	if (target->x != src->x || target->y != src->y)
		dir = map_calc_dir(target, src->x, src->y);

	// พุ่งเข้าไปยืน 1 ช่องด้านหน้าเป้าหมายก่อนโจมตี
	if (skill_check_unit_movepos(5, src, target->x + dirx[dir], target->y + diry[dir], 0, 1))
		clif_blown(src);

	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = punitio_effect_timers.find(target->id); it != punitio_effect_timers.end()) {
			delete_timer(it->second, punitio_remove_effect_timer);
			punitio_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kPunitioEffectId, AREA, target);
		clif_specialeffect(target, kPunitioEffectId, AREA);
		punitio_effect_timers[target->id] = add_timer(gettick() + kPunitioDurationMs, punitio_remove_effect_timer, target->id, 0);
	}

	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillPunitio::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคตที่รองรับเอฟเฟค CD_PUNITIO โดยตรง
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
//	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
//}