// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "phantomdagger.hpp"

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/pc.hpp"
#include "map/status.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

#include "map/map.hpp"
#include "map/skill.hpp"

namespace {
constexpr int32 kPhantomDaggerEffectId = 2485 + ABC_PHANTOM_DAGGER; // 9098
constexpr int32 kPhantomDaggerDurationMs = 700; // ปรับเพิ่ม/ลดได้หากเอฟเฟคตัดเร็วหรือช้าไป

std::unordered_map<int32, int32> phantomdagger_effect_timers;

	TIMER_FUNC(phantomdagger_remove_effect_timer) {
		auto it = phantomdagger_effect_timers.find(id);
		if (it != phantomdagger_effect_timers.end() && it->second == tid) {
			phantomdagger_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kPhantomDaggerEffectId, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillPhantomDagger::SkillPhantomDagger() : WeaponSkillImpl(ABC_PHANTOM_DAGGER) {
}

void SkillPhantomDagger::modifyDamageData(Damage& dmg, const block_list& src, const block_list& target, uint16 skill_lv) const {
	// โจมตีพื้นฐาน 3 ครั้ง และมีโอกาส (15 * skill_lv)% ที่จะโจมตี 4 ครั้ง (15% / 30% / 45% / 60% / 75%)
	if (rnd_chance(15 * skill_lv, 100))
		dmg.div_ = 4;
	else
		dmg.div_ = 3;
}

void SkillPhantomDagger::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const status_data* sstatus = status_get_status_data(*src);

	// [Lv 1]: 8150%, [Lv 2]: 9300%, [Lv 3]: 10450%, [Lv 4]: 11600%, [Lv 5]: 12750% ต่อฮิต
	skillratio += -100 + 7000 + 1150 * skill_lv;
	skillratio += 5 * sstatus->pow;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillPhantomDagger::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = phantomdagger_effect_timers.find(target->id); it != phantomdagger_effect_timers.end()) {
			delete_timer(it->second, phantomdagger_remove_effect_timer);
			phantomdagger_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kPhantomDaggerEffectId, AREA, target);
		clif_specialeffect(target, kPhantomDaggerEffectId, AREA);
		phantomdagger_effect_timers[target->id] = add_timer(gettick() + kPhantomDaggerDurationMs, phantomdagger_remove_effect_timer, target->id, 0);
	}

	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillPhantomDagger::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคตที่รองรับเอฟเฟค ABC_PHANTOM_DAGGER โดยตรง
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
//}