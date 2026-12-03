// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "rampantvine.hpp"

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
constexpr int32 kRampantVineEffectId = 2485 + BO_RAMPANT_VINE; // 9096
constexpr int32 kRampantVineDurationMs = 700; // 40 frames @ 60 fps

std::unordered_map<int32, int32> rampantvine_effect_timers;

	TIMER_FUNC(rampantvine_remove_effect_timer) {
		auto it = rampantvine_effect_timers.find(id);
		if (it != rampantvine_effect_timers.end() && it->second == tid) {
			rampantvine_effect_timers.erase(it);
		}
		block_list* bl = map_id2bl(id);
		if (bl != nullptr && bl->prev != nullptr) {
			clif_specialeffect_remove(bl, kRampantVineEffectId, AREA, bl);
		}
		return 0;
	}

} //HetEff

SkillRampantVine::SkillRampantVine() : WeaponSkillImpl(BO_RAMPANT_VINE) {
}

void SkillRampantVine::modifyDamageData(Damage& dmg, const block_list& src, const block_list& target, uint16 skill_lv) const {
	const status_change *sc = status_get_sc(&src);

	// ถ้าผู้เล่นอยู่ในสถานะเรียก Creeper (SC_BIONIC_CREEPER) ให้โจมตี 5 ครั้ง ถ้าไม่อยู่ให้โจมตี 2 ครั้ง
	if (sc != nullptr && sc->hasSCE(SC_BIONIC_CREEPER))
		dmg.div_ = 5;
	else
		dmg.div_ = 2;
}

void SkillRampantVine::calculateSkillRatio(const Damage *wd, const block_list *src, const block_list *target, uint16 skill_lv, int32 &skillratio, int32 mflag) const {
	const status_data* sstatus = status_get_status_data(*src);
	const map_session_data* sd = BL_CAST(BL_PC, src);

	// ดึงเลเวลของสกิล Bionics Mastery (BO_BIONICS_M) ของผู้ใช้
	uint8 bionic_mastery = sd != nullptr ? pc_checkskill(sd, BO_BIONICS_M) : 0;

	// [Lv 1] : 1회당 ATK 1700 + (Bionics Mastery Lv x 40)%
	// [Lv 2] : 1회당 ATK 2400 + (Bionics Mastery Lv x 40)%
	// [Lv 3] : 1회당 ATK 3100 + (Bionics Mastery Lv x 40)%
	// [Lv 4] : 1회당 ATK 3800 + (Bionics Mastery Lv x 40)%
	// [Lv 5] : 1회당 ATK 4500 + (Bionics Mastery Lv x 40)%
	// สูตรพื้นฐาน: 1000 + (700 * skill_lv) + (bionic_mastery * 40)
	skillratio += -100 + (1000 + 700 * skill_lv) + (bionic_mastery * 40);
	skillratio += 5 * sstatus->pow;
	RE_LVL_DMOD(100);
}

//HetEff
void SkillRampantVine::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
	// แบบที่ 1: เอฟเฟกต์จริงของสกิล BO_RAMPANT_VINE
	clif_skill_nodamage(src, *target, getSkillId(), skill_lv);

	if (target != nullptr && target->prev != nullptr) {
		if (auto it = rampantvine_effect_timers.find(target->id); it != rampantvine_effect_timers.end()) {
			delete_timer(it->second, rampantvine_remove_effect_timer);
			rampantvine_effect_timers.erase(it);
		}
		clif_specialeffect_remove(target, kRampantVineEffectId, AREA, target);
		clif_specialeffect(target, kRampantVineEffectId, AREA);
		rampantvine_effect_timers[target->id] = add_timer(gettick() + kRampantVineDurationMs, rampantvine_remove_effect_timer, target->id, 0);
	}

	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
} //HetEff


//EffOG
//void SkillRampantVine::castendDamageId(block_list* src, block_list* target, uint16 skill_lv, t_tick tick, int32& flag) const {
//	// ส่งแพ็กเก็ตแสดงเอฟเฟกต์ของสกิลไปยัง Client
//	//clif_skill_nodamage(src, *target, getSkillId(), skill_lv);
//	
//	// ส่งแพ็กเก็ตแสดงเอฟเฟกต์ของสกิล BO_MAYHEMIC_THORNS ไปยัง Client
//	clif_skill_nodamage(src, *target, BO_MAYHEMIC_THORNS, skill_lv);
//
//	WeaponSkillImpl::castendDamageId(src, target, skill_lv, tick, flag);
//}
//