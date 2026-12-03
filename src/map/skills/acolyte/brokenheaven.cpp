// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "brokenheaven.hpp"

#include <algorithm>

#include <config/core.hpp>

#include "map/clif.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"

//HetEff
#include <unordered_map>

#include <common/timer.hpp>

#include "map/map.hpp"
//HetEff

namespace {
int64 brokenheaven_absorbed_hp = 0;

//HetEff
constexpr int32 kBrokenHeavenEffectId = 2485 + IQ_BROKENHEAVEN; // 9108
constexpr int32 kBrokenHeavenDurationMs = 800; // ปรับเพิ่ม/ลดได้หากเอฟเฟคตัดเร็วหรือช้าไป

std::unordered_map<int32, int32> brokenheaven_effect_timers;

	TIMER_FUNC(brokenheaven_remove_effect_timer) {
		auto it = brokenheaven_effect_timers.find(id);
		if (it != brokenheaven_effect_timers.end() && it->second == tid) {
			brokenheaven_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kBrokenHeavenEffectId, AREA, bl);
		}
		return 0;
	}
//HetEff
}

SkillBrokenHeaven::SkillBrokenHeaven() : SkillImplRecursiveDamageSplash(IQ_BROKENHEAVEN) {
}

void SkillBrokenHeaven::modifyDamageData(Damage& dmg, const block_list& src, const block_list& target, uint16 skill_lv) const {
	const status_change* sc = status_get_sc(&src);

	if (sc != nullptr) {
		if (sc->hasSCE(SC_THIRD_EXOR_FLAME))
			dmg.div_ = 2; // Third Exorcism Flame: 2 ฮิต
		else if (sc->hasSCE(SC_SECOND_JUDGE))
			dmg.div_ = 4; // Judge: 4 ฮิต
		else if (sc->hasSCE(SC_FIRST_FAITH_POWER))
			dmg.div_ = 3; // First Faith Power: 3 ฮิต
	}
}

void SkillBrokenHeaven::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const status_data* sstatus = status_get_status_data(*src);

	// [Lv 1..5] : 3550 / 4650 / 5750 / 6850 / 7950% ต่อฮิต
	skillratio += -100 + 2450 + 1100 * skill_lv;
	skillratio += 5 * sstatus->pow;
	RE_LVL_DMOD(100);
}

void SkillBrokenHeaven::applyAdditionalEffects(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 attack_type, enum damage_lv dmg_lv) const {
	// แปะสถานะ Judgement Brand (SC_SECOND_BRAND) นาน 5 วินาที
	sc_start(src, target, SC_SECOND_BRAND, 100, skill_lv, skill_get_time(getSkillId(), skill_lv));
}

int64 SkillBrokenHeaven::splashDamage(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	int64 damage = SkillImplRecursiveDamageSplash::splashDamage(src, target, skill_lv, tick, flag);

	if (damage > 0 && target->type != BL_SKILL) {
		const status_change* sc = status_get_sc(src);
		if (sc != nullptr && sc->hasSCE(SC_THIRD_EXOR_FLAME)) {
			int64 heal = damage * (3 * skill_lv) / 100;
			brokenheaven_absorbed_hp = std::min<int64>(50000, brokenheaven_absorbed_hp + heal);
		}
	}

	return damage;
}

//HetEff
void SkillBrokenHeaven::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	brokenheaven_absorbed_hp = 0;

	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = brokenheaven_effect_timers.find(target->id); it != brokenheaven_effect_timers.end()) {
			delete_timer(it->second, brokenheaven_remove_effect_timer);
			brokenheaven_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kBrokenHeavenEffectId, AREA, target);
		clif_specialeffect(target, kBrokenHeavenEffectId, AREA);
		brokenheaven_effect_timers[target->id] = add_timer(gettick() + kBrokenHeavenDurationMs, brokenheaven_remove_effect_timer, target->id, 0);
	}

	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);

	if (brokenheaven_absorbed_hp > 0) {
		status_heal(src, brokenheaven_absorbed_hp, 0, 0, 2);
		brokenheaven_absorbed_hp = 0;
	}
} //HetEff

//EffOG
//void SkillBrokenHeaven::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคตที่รองรับเอฟเฟค IQ_BROKENHEAVEN โดยตรง
//	brokenheaven_absorbed_hp = 0;
//
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//
//	if (brokenheaven_absorbed_hp > 0) {
//		status_heal(src, brokenheaven_absorbed_hp, 0, 0, 2);
//		brokenheaven_absorbed_hp = 0;
//	}
//}