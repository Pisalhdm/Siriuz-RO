#include "npcdualdefense.hpp"

#include "map/clif.hpp"
#include "map/status.hpp"

SkillNpcDualDefense::SkillNpcDualDefense() : SkillImpl(NPC_DUAL_DEFENSE) {
}

void SkillNpcDualDefense::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	bool success = sc_start2(src, target, skill_get_sc(getSkillId()), 100, skill_lv, getSkillId(), skill_get_time(getSkillId(), skill_lv));
	
	// เปลี่ยนมาใช้เอฟเฟกต์แสงโล่ศักดิ์สิทธิ์ของสกิล IQ_FIRST_FAITH_POWER
	clif_skill_nodamage(src, *target, IQ_FIRST_FAITH_POWER, skill_lv, success);
}