// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "lexexpiatrix.hpp"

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
constexpr int32 kLexExpiatrixEffectId = 2485 + CD_LEX_EXPIATRIX; // 9107
constexpr int32 kLexExpiatrixDurationMs = 500; // ปรับเพิ่ม/ลดได้หากเอฟเฟคตัดเร็วหรือช้าไป

std::unordered_map<int32, int32> lexexpiatrix_effect_timers;

	TIMER_FUNC(lexexpiatrix_remove_effect_timer) {
		auto it = lexexpiatrix_effect_timers.find(id);
		if (it != lexexpiatrix_effect_timers.end() && it->second == tid) {
			lexexpiatrix_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kLexExpiatrixEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillLexExpiatrix::SkillLexExpiatrix() : SkillImpl(CD_LEX_EXPIATRIX) {
}

void SkillLexExpiatrix::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const map_session_data* sd = BL_CAST(BL_PC, src);
	const status_change* sc = status_get_sc(src);
	const status_data* sstatus = status_get_status_data(*src);
	uint8 fidus_lv = (sd != nullptr) ? pc_checkskill(sd, CD_FIDUS_ANIMUS) : 0;

	if (sc != nullptr && sc->hasSCE(SC_COMPETENTIA)) {
		// เมื่อมีบัฟ Competentia (SC_COMPETENTIA): 2850 / 4200 / 5550 / 6900 / 8250% ต่อฮิต
		skillratio += -100 + 1500 + 1350 * skill_lv;
	} else {
		// สถานะปกติ: 2500 / 3500 / 4500 / 5500 / 6500% ต่อฮิต
		skillratio += -100 + 1500 + 1000 * skill_lv;
	}

	skillratio += fidus_lv * 50;
	skillratio += 5 * sstatus->spl;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillLexExpiatrix::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = lexexpiatrix_effect_timers.find(target->id); it != lexexpiatrix_effect_timers.end()) {
			delete_timer(it->second, lexexpiatrix_remove_effect_timer);
			lexexpiatrix_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kLexExpiatrixEffectId, AREA, target);
		clif_specialeffect(target, kLexExpiatrixEffectId, AREA);
		lexexpiatrix_effect_timers[target->id] = add_timer(gettick() + kLexExpiatrixDurationMs, lexexpiatrix_remove_effect_timer, target->id, 0);
	}

	skill_attack(BF_MAGIC, src, src, target, getSkillId(), skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillLexExpiatrix::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคตที่รองรับเอฟเฟค CD_LEX_EXPIATRIX โดยตรง
//	skill_attack(BF_MAGIC, src, src, target, getSkillId(), skill_lv, tick, flag);
//}