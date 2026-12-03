// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "metallicfury.hpp"

#include <config/core.hpp>

#include "map/battle.hpp"
#include "map/clif.hpp"
#include "map/pc.hpp"
#include "map/status.hpp"

SkillMetallicFury::SkillMetallicFury() : SkillImplRecursiveDamageSplash(TR_METALIC_FURY) {
}

void SkillMetallicFury::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const map_session_data* sd = BL_CAST(BL_PC, src);
	const status_change* tsc = status_get_sc(target);
	const status_data* sstatus = status_get_status_data(*src);

	skillratio += -100 + 3850 * skill_lv;

	if (sd && pc_checkskill(sd, TR_STAGE_MANNER) > 0) {
		skillratio += 5 * pc_checkskill(sd, TR_STAGE_MANNER) * sstatus->spl;
	}

	// เงื่อนไขเฉพาะเมื่อเป้าหมายติดสถานะ SC_SOUNDBLEND
	if (tsc && tsc->getSCE(SC_SOUNDBLEND)) {
		skillratio += 800 * skill_lv;
	}
	RE_LVL_DMOD(100);
}

void SkillMetallicFury::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	if (flag & 1) {
		SkillImplRecursiveDamageSplash::castendDamageId(src, target, skill_lv, tick, flag);
		return;
	}

	map_session_data* sd = BL_CAST(BL_PC, src);
	if (sd) {
		// หักลูกธนูออกตามจำนวนที่กำหนดใน skill_db.yml
		battle_consume_ammo(sd, getSkillId(), skill_lv);
	}

	// ส่ง Packet บอก Client ให้แสดง Visual Effect ของสกิล
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	SkillImplRecursiveDamageSplash::castendDamageId(src, target, skill_lv, tick, flag);
}