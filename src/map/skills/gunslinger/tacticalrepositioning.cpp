// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "tacticalrepositioning.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/pc.hpp"
#include "map/status.hpp"
#include "map/unit.hpp"

SkillTacticalRepositioning::SkillTacticalRepositioning() : SkillImpl(NW_TACTICAL_REPOSITIONING) {
}

void SkillTacticalRepositioning::castendPos2(block_list* src, int32 x, int32 y, uint16 skill_lv, t_tick tick, int32& flag) const {
	map_session_data* sd = BL_CAST(BL_PC, src);
	status_change* sc = status_get_sc(src);

	status_change_entry* sce_aim = (sc != nullptr) ? sc->getSCE(SC_INTENSIVE_AIM) : nullptr;
	status_change_entry* sce_cnt = (sc != nullptr) ? sc->getSCE(SC_INTENSIVE_AIM_COUNT) : nullptr;

	if (sce_aim == nullptr || sce_cnt == nullptr || sce_cnt->val1 < 1) {
		if (sd != nullptr)
			clif_skill_fail(*sd, getSkillId(), USESKILL_FAIL_CONDITION, 0);
		return;
	}

	if (unit_movepos(src, x, y, 2, 1)) {
		clif_snap(src, src->x, src->y);

		int32 remain = sce_cnt->val1 - 1;
		sce_aim->val4 = max(0, remain);
		if (remain <= 0) {
			status_change_end(src, SC_INTENSIVE_AIM_COUNT);
		} else {
			sc_start(src, src, SC_INTENSIVE_AIM_COUNT, 100, remain, INFINITE_TICK);
		}
	} else if (sd != nullptr) {
		clif_skill_fail(*sd, getSkillId());
	}
}