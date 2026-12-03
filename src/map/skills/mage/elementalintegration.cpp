// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "elementalintegration.hpp"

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
constexpr int32 kElementalIntegrationEffectId = 2485 + EM_ELEMENTAL_INTEGRATION; // 9100
constexpr int32 kElementalIntegrationDurationMs = 900; // เวลาแสดงเอฟเฟกต์ตอนกดบัฟ (ms)

// เวลาแสดงเอฟเฟกต์ของสกิลออโต้แต่ละเลเวล (หน่วย ms: 1000 = 1 วินาที)
constexpr int32 kBurningFlameDurationMs = 600;  // Lv.1 EM_BURNING_FLAME (ไฟ)
constexpr int32 kFrozenHailDurationMs   = 400;  // Lv.2 EM_FROZEN_HAIL (น้ำ)
constexpr int32 kStormRiseDurationMs    = 800;  // Lv.3 EM_STORM_RISE (ลม)
constexpr int32 kTerraBurstDurationMs   = 400;  // Lv.4 EM_TERRA_BURST (ดิน)
constexpr int32 kVenomBombardDurationMs = 900;  // Lv.5 EM_VENOM_BOMBARD (พิษ)

	int32 get_elem_sub_duration_ms(e_skill skill_id) {
		switch (skill_id) {
			case EM_BURNING_FLAME: return kBurningFlameDurationMs;
			case EM_FROZEN_HAIL:   return kFrozenHailDurationMs;
			case EM_STORM_RISE:    return kStormRiseDurationMs;
			case EM_TERRA_BURST:   return kTerraBurstDurationMs;
			case EM_VENOM_BOMBARD: return kVenomBombardDurationMs;
			default:               return 900;
		}
	}

std::unordered_map<int32, int32> elem_integration_effect_timers;
std::unordered_map<int64, int32> elem_sub_effect_timers;

	int64 make_elem_sub_key(int32 bl_id, int32 effect_id) {
		return (static_cast<int64>(bl_id) << 16) | (effect_id & 0xFFFF);
	}

	TIMER_FUNC(elem_integration_remove_effect_timer) {
		auto it = elem_integration_effect_timers.find(id);
		if (it != elem_integration_effect_timers.end() && it->second == tid) {
			elem_integration_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kElementalIntegrationEffectId, AREA, bl);
		}
		return 0;
	}

	TIMER_FUNC(elem_sub_remove_effect_timer) {
		int32 effect_id = static_cast<int32>(data);
		int64 key = make_elem_sub_key(id, effect_id);
		auto it = elem_sub_effect_timers.find(key);
		if (it != elem_sub_effect_timers.end() && it->second == tid) {
			elem_sub_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, effect_id, AREA, bl);
		}
		return 0;
	}
} //HetEff

SkillElementalIntegration::SkillElementalIntegration() : StatusSkillImpl(EM_ELEMENTAL_INTEGRATION) {
}

//HetEff
void SkillElementalIntegration::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	sc_type type = skill_get_sc(getSkillId());
	if (type == SC_NONE)
		return;

	if (!clif_skill_nodamage(src, *target, getSkillId(), skill_lv, sc_start(src, target, type, 100, skill_lv, skill_get_time(getSkillId(), skill_lv))))
		return;

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = elem_integration_effect_timers.find(target->id); it != elem_integration_effect_timers.end()) {
			delete_timer(it->second, elem_integration_remove_effect_timer);
			elem_integration_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kElementalIntegrationEffectId, AREA, target);
		clif_specialeffect(target, kElementalIntegrationEffectId, AREA);
		elem_integration_effect_timers[target->id] = add_timer(gettick() + kElementalIntegrationDurationMs, elem_integration_remove_effect_timer, target->id, 0);
	}
} //HetEff

//EffOG
//void SkillElementalIntegration::castendNoDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	StatusSkillImpl::castendNoDamageId(src, target, skill_lv, tick, flag);
//}

SkillElementalIntegrationSub::SkillElementalIntegrationSub(e_skill skill_id) : SkillImplRecursiveDamageSplash(skill_id) {
}

void SkillElementalIntegrationSub::calculateSkillRatio(const Damage* wd, const block_list* src, const block_list* target, uint16 skill_lv, int32& skillratio, int32 mflag) const {
	const status_change* sc = status_get_sc(src);
	const status_data* sstatus = status_get_status_data(*src);

	bool has_matching_spirit = false;
	if (sc != nullptr) {
		switch (getSkillId()) {
			case EM_BURNING_FLAME:
				has_matching_spirit = sc->hasSCE(SC_SUMMON_ELEMENTAL_ARDOR);
				break;
			case EM_FROZEN_HAIL:
				has_matching_spirit = sc->hasSCE(SC_SUMMON_ELEMENTAL_DILUVIO);
				break;
			case EM_STORM_RISE:
				has_matching_spirit = sc->hasSCE(SC_SUMMON_ELEMENTAL_PROCELLA);
				break;
			case EM_TERRA_BURST:
				has_matching_spirit = sc->hasSCE(SC_SUMMON_ELEMENTAL_TERREMOTUS);
				break;
			case EM_VENOM_BOMBARD:
				has_matching_spirit = sc->hasSCE(SC_SUMMON_ELEMENTAL_SERPENS);
				break;
			default:
				break;
		}
	}

	if (has_matching_spirit) {
		// เมื่ออัญเชิญภูตระดับสูงธาตุเดียวกัน: 5500 / 5900 / 6300 / 6700 / 7100% ต่อฮิต
		skillratio += -100 + 5100 + 400 * skill_lv;
	} else {
		// สถานะปกติ: 4800 / 5200 / 5600 / 6000 / 6400% ต่อฮิต
		skillratio += -100 + 4400 + 400 * skill_lv;
	}

	skillratio += 5 * sstatus->spl;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillElementalIntegrationSub::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		int32 effect_id = 2485 + getSkillId(); // 9101..9105
		int64 key = make_elem_sub_key(target->id, effect_id);
		if (auto it = elem_sub_effect_timers.find(key); it != elem_sub_effect_timers.end()) {
			delete_timer(it->second, elem_sub_remove_effect_timer);
			elem_sub_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, effect_id, AREA, target);
		clif_specialeffect(target, effect_id, AREA);
		int32 duration_ms = get_elem_sub_duration_ms(getSkillId());
		elem_sub_effect_timers[key] = add_timer(gettick() + duration_ms, elem_sub_remove_effect_timer, target->id, effect_id);
	}

	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
} //HetEff

//EffOG
//void SkillElementalIntegrationSub::splashSearch(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32 flag) const {
//	// แบบปกติสำหรับตัวเกม EXE ใหม่ในอนาคต
//	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//
//	SkillImplRecursiveDamageSplash::splashSearch(src, target, skill_lv, tick, flag);
//}