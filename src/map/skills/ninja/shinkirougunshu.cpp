// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "shinkirougunshu.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/path.hpp"
#include "map/pc.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"
#include "map/unit.hpp"

SkillShinkirouGunshu::SkillShinkirouGunshu() : SkillImpl(SS_SHINKIROU_GUNSHU) {
}

void SkillShinkirouGunshu::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	static constexpr int16 kMirageOffsets[3][2] = { { 0, 2 }, { -2, -1 }, { 2, -1 } };
	map_session_data* sd = BL_CAST(BL_PC, src);

	// ตรวจสอบสิ่งกีดขวางทั้ง 3 ตำแหน่งก่อนวางร่างเงา
	for (const auto& off : kMirageOffsets) {
		int16 mx = src->x + off[0];
		int16 my = src->y + off[1];
		if (map_getcell(src->m, mx, my, CELL_CHKNOPASS) || !path_search(nullptr, src->m, src->x, src->y, mx, my, 1, CELL_CHKNOREACH)) {
			if (sd != nullptr)
				clif_skill_fail(*sd, getSkillId());
			return;
		}
	}

	// ลบร่างเงา Mirage (SS_SHINKIROU) ที่มีอยู่เดิมทั้งหมดออกก่อน
	if (unit_data* ud = unit_bl2ud(src); ud != nullptr) {
		bool deleted = false;
		for (auto it = ud->skillunits.begin(); it != ud->skillunits.end(); (deleted ? it = ud->skillunits.begin() : it++), deleted = false) {
			if ((*it)->skill_id == SS_SHINKIROU) {
				skill_delunitgroup(*it);
				deleted = true;
			}
		}
	}

	clif_skill_nodamage(src, *src, getSkillId(), skill_lv);
	sc_start(src, src, SC_SHINKIROU_CALL, 100, 1, skill_get_time(getSkillId(), skill_lv));

	// วางร่างเงา Mirage ทั้ง 3 ร่างรอบตัวผู้ใช้พร้อมกัน (ใช้ยูนิต SS_SHINKIROU เพื่อให้แสดงผลและซิงก์สกิลตามต้นฉบับ)
	for (const auto& off : kMirageOffsets) {
		skill_unitsetting(src, SS_SHINKIROU, 1, src->x + off[0], src->y + off[1], 0);
	}
}