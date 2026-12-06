// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "primedtrap.hpp"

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
constexpr int32 kPrimedTrapEffectId = 2485 + WH_PRIMED_TRAP; // 9110
constexpr int32 kPrimedTrapDurationMs = 1080; // primed_trap.str = 65 frames @ 60 fps

// เวลาแสดงเอฟเฟกต์ระเบิดของกับดักแต่ละธาตุ (53 frames @ 60 fps = ~880 ms)
constexpr int32 kSolidTrapAtkDurationMs     = 880;
constexpr int32 kDeepBlindTrapAtkDurationMs = 880;
constexpr int32 kSwiftTrapAtkDurationMs     = 880;
constexpr int32 kFlameTrapAtkDurationMs     = 880;

std::unordered_map<int32, int32> primedtrap_buff_timers;
std::unordered_map<int64, int32> primedtrap_atk_timers;

	int64 make_primedtrap_key(int32 bl_id, int32 effect_id) {
		return (static_cast<int64>(bl_id) << 16) | (effect_id & 0xFFFF);
	}

	int32 get_primedtrap_atk_duration_ms(e_skill skill_id) {
		switch (skill_id) {
			case WH_SOLIDTRAP_ATK:     return kSolidTrapAtkDurationMs;
			case WH_DEEPBLINDTRAP_ATK: return kDeepBlindTrapAtkDurationMs;
			case WH_SWIFTTRAP_ATK:     return kSwiftTrapAtkDurationMs;
			case WH_FLAMETRAP_ATK:     return kFlameTrapAtkDurationMs;
			default:                   return 880;
		}
	}

	TIMER_FUNC(primedtrap_buff_remove_timer) {
		auto it = primedtrap_buff_timers.find(id);
		if (it != primedtrap_buff_timers.end() && it->second == tid) {
			primedtrap_buff_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kPrimedTrapEffectId, AREA, bl);
		}
		return 0;
	}

	TIMER_FUNC(primedtrap_atk_remove_timer) {
		int32 effect_id = static_cast<int32>(data);
		int64 key = make_primedtrap_key(id, effect_id);
		auto it = primedtrap_atk_timers.find(key);
		if (it != primedtrap_atk_timers.end() && it->second == tid) {
			primedtrap_atk_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, effect_id, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillPrimedTrap::SkillPrimedTrap() : StatusSkillImpl(WH_PRIMED_TRAP) {
}

//HetEff
void SkillPrimedTrap::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	sc_type type = skill_get_sc(getSkillId());
	if (type == SC_NONE)
		return;

	if (!clif_skill_nodamage(src, *target, getSkillId(), skill_lv, sc_start(src, target, type, 100, skill_lv, skill_get_time(getSkillId(), skill_lv))))
		return;

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = primedtrap_buff_timers.find(target->id); it != primedtrap_buff_timers.end()) {
			delete_timer(it->second, primedtrap_buff_remove_timer);
			primedtrap_buff_timers.erase(it);
		}
		clif_specialeffect_remove(target, kPrimedTrapEffectId, AREA, target);
		clif_specialeffect(target, kPrimedTrapEffectId, AREA);
		primedtrap_buff_timers[target->id] = add_timer(gettick() + kPrimedTrapDurationMs, primedtrap_buff_remove_timer, target->id, 0);
	}
} //HetEff

//EffOG
//void SkillPrimedTrap::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	StatusSkillImpl::castendNoDamageId(src, target, skill_lv, tick, flag);
//}

SkillPrimedTrapAtk::SkillPrimedTrapAtk(e_skill skill_id) : SkillImplRecursiveDamageSplash(skill_id) {
}

void SkillPrimedTrapAtk::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const map_session_data* sd = BL_CAST(BL_PC, src);
	const status_data* sstatus = status_get_status_data(*src);

	// [Lv 1..5]: ATK 3950 / 7900 / 11850 / 15800 / 19750% + (Advanced Trap Lv x 50)%
	skillratio += -100 + 3950 * skill_lv;
	skillratio += 50 * pc_checkskill(sd, WH_ADVANCED_TRAP);
	skillratio += 5 * sstatus->con;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillPrimedTrapAtk::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		int32 effect_id = 2485 + getSkillId(); // 9111..9114
		int64 key = make_primedtrap_key(target->id, effect_id);
		if (auto it = primedtrap_atk_timers.find(key); it != primedtrap_atk_timers.end()) {
			delete_timer(it->second, primedtrap_atk_remove_timer);
			primedtrap_atk_timers.erase(it);
		}
		clif_specialeffect_remove(target, effect_id, AREA, target);
		clif_specialeffect(target, effect_id, AREA);
		int32 duration_ms = get_primedtrap_atk_duration_ms(getSkillId());
		primedtrap_atk_timers[key] = add_timer(gettick() + duration_ms, primedtrap_atk_remove_timer, target->id, effect_id);
	}

	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillPrimedTrapAtk::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//}