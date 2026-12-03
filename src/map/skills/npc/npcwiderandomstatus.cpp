#include "npcwiderandomstatus.hpp"

#include <algorithm>
#include <vector>
#include <common/random.hpp>

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/status.hpp"

SkillNpcWideRandomStatus::SkillNpcWideRandomStatus() : SkillImpl(NPC_WIDE_RANDOM_STATUS) {
}

// แมปปิ้งครบทั้ง 19 สถานะตามระบบ rAthena
static const sc_type status_pool[] = {
	SC_BLEEDING,       // Eff_Bleeding
	SC_BLIND,          // Eff_Blind
	SC_BURNING,        // Eff_Burning
	SC_CONFUSION,      // Eff_Confusion
	SC_CRYSTALIZE,     // Eff_Crystalize
	SC_CURSE,          // Eff_Curse
	SC_DPOISON,        // Eff_DPoison
	SC_FEAR,           // Eff_Fear
	SC_FREEZE,         // Eff_Freeze
	SC_POISON,         // Eff_Poison
	SC_SILENCE,        // Eff_Silence
	SC_SLEEP,          // Eff_Sleep
	SC_STONEWAIT,      // Eff_Stone
	SC_STUN,           // Eff_Stun
	SC_FREEZING,       // Eff_Freezing
	SC_BURNT,          // Eff_Heat
	SC_DEEPSLEEP,      // Eff_Deepsleep
	SC_WHITEIMPRISON,  // Eff_WhiteImprison
	SC_HALLUCINATION   // Eff_Hallucination
};

void SkillNpcWideRandomStatus::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	// เวลาคงอยู่ 30 วินาที ที่เลเวล 1 และเพิ่ม 10 วินาทีทุกเลเวล (Lv 1=30s, Lv 2=40s, Lv 3=50s ...)
	t_tick duration = 20000 + (t_tick)skill_lv * 10000;

	if (flag & 1) {
		// นำ Bitmask สถานะที่สุ่มได้จากการร่ายครั้งนี้มาแจกจ่ายให้เป้าหมาย
		uint32 mask = (uint32)skill_area_temp[0];
		for (size_t i = 0; i < ARRAYLENGTH(status_pool); i++) {
			if (mask & (1 << i)) {
				sc_start(src, target, status_pool[i], 100, skill_lv, duration);
			}
		}
	} else {
		// สุ่มเลือกสถานะ skill_lv ชนิดแบบไม่ซ้ำกันต่อการร่าย 1 ครั้ง (Lv 1 ได้ 1 อย่าง, Lv 2 ได้ 2 อย่าง...)
		uint32 mask = 0;
		int32 picked = 0;
		int32 max_pick = std::min<int32>(skill_lv, (int32)ARRAYLENGTH(status_pool));

		while (picked < max_pick) {
			int32 idx = rnd() % ARRAYLENGTH(status_pool);
			if (!(mask & (1 << idx))) {
				mask |= (1 << idx);
				picked++;
			}
		}
		skill_area_temp[0] = mask;

		// กระจายผลรอบตัวและแสดงเอฟเฟกต์ SR_HOWLINGOFLION
		map_foreachinallrange(skill_area_sub, target, skill_get_splash(getSkillId(), skill_lv), BL_CHAR, src, getSkillId(), skill_lv, tick, flag | BCT_ENEMY | 1, skill_castend_nodamage_id);
		clif_skill_nodamage(src, *src, SR_HOWLINGOFLION, skill_lv);
	}
}