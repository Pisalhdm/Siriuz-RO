#include "npcwideallstatdown.hpp"

#include "map/battle.hpp"
#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/mob.hpp"
#include "map/pc.hpp"
#include "map/status.hpp"

SkillNpcWideAllStatDown::SkillNpcWideAllStatDown() : SkillImpl(NPC_WIDE_ALL_STAT_DOWN) {
}

void SkillNpcWideAllStatDown::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	if (flag & 1) {
		// ข้ามเป้าหมายที่ติดสถานะอมตะ
		if (status_isimmune(target))
			return;

		map_session_data* dstsd = BL_CAST(BL_PC, target);
		mob_data* dstmd = BL_CAST(BL_MOB, target);
		status_change *tsc = status_get_sc(target);

		// 1. แสดงเอฟเฟกต์ Dispell ที่เป้าหมาย
		clif_skill_nodamage(src, *target, SA_DISPELL, 1);

		// 2. ล้างโบนัสสคริปต์ (Dispell 100%)
		if (dstsd)
			pc_bonus_script_clear(dstsd, BSF_REM_ON_DISPELL);
		else if (dstmd)
			mob_unlocktarget(dstmd, tick);

		// 3. ลบล้างสถานะบัพทั้งหมดที่สามารถ Dispell ได้ (โอกาส 100%)
		if (tsc != nullptr && !tsc->empty()) {
			for (const auto &it : status_db) {
				sc_type status = static_cast<sc_type>(it.first);

				if (!tsc->getSCE(status))
					continue;

				if (it.second->flag[SCF_NODISPELL])
					continue;

				switch (status) {
					case SC_WHISTLE:    case SC_ASSNCROS:    case SC_POEMBRAGI:
					case SC_APPLEIDUN:  case SC_HUMMING:     case SC_DONTFORGETME:
					case SC_FORTUNE:    case SC_SERVICE4U:
						if (!battle_config.dispel_song || tsc->getSCE(status)->val4 == 0)
							continue;
						break;
					case SC_ASSUMPTIO:
						if (target->type == BL_MOB)
							continue;
						break;
				}

				if (status == SC_BERSERK || status == SC_SATURDAYNIGHTFEVER)
					tsc->getSCE(status)->val2 = 0;

				status_change_end(target, status);
			}
		}

		// 4. ให้สถานะ ALL_STAT_DOWN ตามปกติ
		status_change_start(src, target, SC_ALL_STAT_DOWN, 10000, skill_lv, 0, 0, 0, skill_get_time(getSkillId(), skill_lv), SCSTART_NOAVOID | SCSTART_NOTICKDEF | SCSTART_NORATEDEF);
	} else {
		map_foreachinallrange(skill_area_sub, target, skill_get_splash(getSkillId(), skill_lv), BL_CHAR, src, getSkillId(), skill_lv, tick, flag | BCT_ENEMY | 1, skill_castend_nodamage_id);
		clif_skill_nodamage(src, *src, IQ_OLEUM_SANCTUM, skill_lv);
	}
}