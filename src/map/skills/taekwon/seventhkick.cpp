// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "seventhkick.hpp"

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
constexpr int32 kSeventhKickEffectId = 2485 + SKE_SEVENTH_KICK;     // 9120
constexpr int32 kSeventhKickSEffectId = 2485 + SKE_SEVENTH_KICK_S;  // 9121
constexpr int32 kSeventhKickDurationMs = 1200;  // seventh_kick.str = 80 frames @ 60 fps
constexpr int32 kSeventhKickSDurationMs = 1750; // seventh_kick_s.str = 110 frames @ 60 fps

// เอฟเฟกต์ดาวบริวารรอบตัวผู้ใช้ 7 ขั้น (HAT_EF_SKE_SEVENTH_KICK_ORB1..7 = 6901..6907)
constexpr int32 kSeventhKickOrbBaseHatId = 6901;
constexpr int32 kSeventhKickOrbDurationMs = 10000;

struct SeventhKickOrbVisual {
	int32 timer_id;
	int32 effect_id;
};

std::unordered_map<int64, int32> seventhkick_hit_timers;
std::unordered_map<int32, SeventhKickOrbVisual> seventhkick_orb_visuals;

	int64 make_seventhkick_key(int32 bl_id, int32 effect_id) {
		return (static_cast<int64>(bl_id) << 16) | (effect_id & 0xFFFF);
	}

	TIMER_FUNC(seventhkick_hit_remove_timer) {
		int32 effect_id = static_cast<int32>(data);
		int64 key = make_seventhkick_key(id, effect_id);
		auto it = seventhkick_hit_timers.find(key);
		if (it != seventhkick_hit_timers.end() && it->second == tid) {
			seventhkick_hit_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, effect_id, AREA, bl);
		}
		return 0;
	}

	TIMER_FUNC(seventhkick_orb_remove_timer) {
		int32 effect_id = static_cast<int32>(data);
		auto it = seventhkick_orb_visuals.find(id);
		if (it != seventhkick_orb_visuals.end() && it->second.timer_id == tid) {
			seventhkick_orb_visuals.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, effect_id, AREA, bl);
		}
		return 0;
	}

	void play_seventhkick_hit_effect(block_list* target, int32 effect_id, int32 duration_ms) {
		if (target == nullptr || target->prev == nullptr)
			return;
		int64 key = make_seventhkick_key(target->id, effect_id);
		if (auto it = seventhkick_hit_timers.find(key); it != seventhkick_hit_timers.end()) {
			delete_timer(it->second, seventhkick_hit_remove_timer);
			seventhkick_hit_timers.erase(it);
		}
		clif_specialeffect_remove(target, effect_id, AREA, target);
		clif_specialeffect(target, effect_id, AREA);
		seventhkick_hit_timers[key] = add_timer(gettick() + duration_ms, seventhkick_hit_remove_timer, target->id, effect_id);
	}

	void clear_seventhkick_orb_visual(block_list* bl) {
		if (bl == nullptr)
			return;
		auto it = seventhkick_orb_visuals.find(bl->id);
		if (it != seventhkick_orb_visuals.end()) {
			delete_timer(it->second.timer_id, seventhkick_orb_remove_timer);
			if (bl->prev != nullptr) {
				clif_specialeffect_remove(bl, it->second.effect_id, AREA, bl);
			}
			seventhkick_orb_visuals.erase(it);
		}
	}

	void set_seventhkick_orb_visual(block_list* bl, int32 stage, t_tick duration_ms) {
		if (bl == nullptr || bl->prev == nullptr || stage < 1 || stage > 7)
			return;
		clear_seventhkick_orb_visual(bl);
		int32 effect_id = 2485 + kSeventhKickOrbBaseHatId + (stage - 1);
		clif_specialeffect(bl, effect_id, AREA);
		int32 tid = add_timer(gettick() + (duration_ms > 0 ? duration_ms : kSeventhKickOrbDurationMs), seventhkick_orb_remove_timer, bl->id, effect_id);
		seventhkick_orb_visuals[bl->id] = { tid, effect_id };
	}
} //HetEff

SkillSeventhKick::SkillSeventhKick() : WeaponSkillImpl(SKE_SEVENTH_KICK) {
}

void SkillSeventhKick::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const status_data* sstatus = status_get_status_data(*src);

	// [Lv 1..5]: ATK 7000 / 14000 / 21000 / 28000 / 35000%
	skillratio += -100 + 7000 * skill_lv;
	skillratio += 5 * sstatus->pow;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillSeventhKick::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	status_change* sc = status_get_sc(src);

	// เมื่อดาวบริวารทั้ง 7 ส่องแสงครบแล้ว (SC_SEVENTH_KICK_MAX) จะใช้ท่าเสริมพลัง SKE_SEVENTH_KICK_S แทน
	if (sc != nullptr && sc->hasSCE(SC_SEVENTH_KICK_MAX)) {
		status_change_end(src, SC_SEVENTH_KICK_MAX);
		clear_seventhkick_orb_visual(src);
		skill_castend_damage_id(src, target, SKE_SEVENTH_KICK_S, skill_lv, tick, flag);
		return;
	}

	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
	play_seventhkick_hit_effect(target, kSeventhKickEffectId, kSeventhKickDurationMs);

	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);

	if (src != nullptr && !status_isdead(*src)) {
		int32 next_orb = 1;
		if (sc != nullptr) {
			if (const status_change_entry* sce = sc->getSCE(SC_SEVENTH_KICK_SKILLORB); sce != nullptr) {
				next_orb = sce->val1 + 1;
			}
		}

		t_tick orb_duration = skill_get_time(getSkillId(), skill_lv);
		if (orb_duration <= 0)
			orb_duration = 10000;

		if (next_orb >= 7) {
			status_change_end(src, SC_SEVENTH_KICK_SKILLORB);
			sc_start(src, src, SC_SEVENTH_KICK_MAX, 100, 7, orb_duration);
			set_seventhkick_orb_visual(src, 7, orb_duration);
		} else {
			sc_start(src, src, SC_SEVENTH_KICK_SKILLORB, 100, next_orb, orb_duration);
			set_seventhkick_orb_visual(src, next_orb, orb_duration);
		}
	}
} //HetEff

//EffOG
//void SkillSeventhKick::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	status_change* sc = status_get_sc(src);
//
//	if (sc != nullptr && sc->hasSCE(SC_SEVENTH_KICK_MAX)) {
//		status_change_end(src, SC_SEVENTH_KICK_MAX);
//		skill_castend_damage_id(src, target, SKE_SEVENTH_KICK_S, skill_lv, tick, flag);
//		return;
//	}
//
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
//
//	if (src != nullptr && !status_isdead(*src)) {
//		int32 next_orb = 1;
//		if (sc != nullptr) {
//			if (const status_change_entry* sce = sc->getSCE(SC_SEVENTH_KICK_SKILLORB); sce != nullptr) {
//				next_orb = sce->val1 + 1;
//			}
//		}
//
//		t_tick orb_duration = skill_get_time(getSkillId(), skill_lv);
//		if (orb_duration <= 0)
//			orb_duration = 10000;
//
//		if (next_orb >= 7) {
//			status_change_end(src, SC_SEVENTH_KICK_SKILLORB);
//			sc_start(src, src, SC_SEVENTH_KICK_MAX, 100, 7, orb_duration);
//		} else {
//			sc_start(src, src, SC_SEVENTH_KICK_SKILLORB, 100, next_orb, orb_duration);
//		}
//	}
//}

SkillSeventhKickS::SkillSeventhKickS() : WeaponSkillImpl(SKE_SEVENTH_KICK_S) {
}

void SkillSeventhKickS::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const status_data* sstatus = status_get_status_data(*src);

	// [Lv 1..5]: ATK 15540 / 23310 / 31080 / 38850 / 46620%
	skillratio += -100 + 7770 * (skill_lv + 1);
	skillratio += 5 * sstatus->pow;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillSeventhKickS::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
	play_seventhkick_hit_effect(target, kSeventhKickSEffectId, kSeventhKickSDurationMs);

	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillSeventhKickS::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
//}