// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "venomignition.hpp"

#include <unordered_map>

#include <common/timer.hpp>

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/skill.hpp"
#include "map/status.hpp"

namespace {
constexpr int32 kVenomIgnitionEffectId = 2485 + SHC_VENOMIGNITION; // 9097
constexpr int32 kVenomIgnitionDurationMs = 1100; // venomignition.str = 72 frames @ 60 fps

std::unordered_map<int32, int32> venomignition_effect_timers;

TIMER_FUNC(venomignition_remove_effect_timer) {
	auto it = venomignition_effect_timers.find(id);
	if (it != venomignition_effect_timers.end() && it->second == tid) {
		venomignition_effect_timers.erase(it);
	}

	block_list* bl = map_id2bl(id);
	if (bl != nullptr && bl->prev != nullptr) {
		clif_specialeffect_remove(bl, kVenomIgnitionEffectId, AREA, bl);
	}
	return 0;
}
} // namespace

SkillVenomIgnition::SkillVenomIgnition() : StatusSkillImpl(SHC_VENOMIGNITION) {
}

void SkillVenomIgnition::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	// =========================================================================
	// แบบที่ 1 (Official): ปิด // ไว้ — เปิดใช้บรรทัดนี้เมื่อได้ตัวเกม EXE ใหม่
	// =========================================================================
	//StatusSkillImpl::castendNoDamageId(src, target, skill_lv, tick, flag);
	//return;

	// =========================================================================
	// แบบที่ 2 (สำหรับ EXE เก่า): ปิดหรือลบทิ้งทั้งบล็อกนี้เมื่อได้ตัวเกม EXE ใหม่
	// =========================================================================
	sc_type type = skill_get_sc(getSkillId());
	if (type == SC_NONE) {
		return;
	}

	if (!clif_skill_nodamage(src, *target, getSkillId(), skill_lv, sc_start(src, target, type, 100, skill_lv, skill_get_time(getSkillId(), skill_lv)))) {
		return;
	}

	if (target == nullptr || target->prev == nullptr) {
		return;
	}

	if (auto it = venomignition_effect_timers.find(target->id); it != venomignition_effect_timers.end()) {
		delete_timer(it->second, venomignition_remove_effect_timer);
		venomignition_effect_timers.erase(it);
	}

	clif_specialeffect_remove(target, kVenomIgnitionEffectId, AREA, target);
	clif_specialeffect(target, kVenomIgnitionEffectId, AREA);
	venomignition_effect_timers[target->id] = add_timer(
		gettick() + kVenomIgnitionDurationMs,
		venomignition_remove_effect_timer,
		target->id,
		0
	);
}