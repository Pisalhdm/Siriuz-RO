#include "npcwidestrip.hpp"

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/status.hpp"

SkillNpcWideStrip::SkillNpcWideStrip() : SkillImpl(NPC_WIDE_STRIP) {
}

void SkillNpcWideStrip::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	if (flag & 1) {
		status_change *tsc = status_get_sc(target);
		if (!tsc || (tsc->option & OPTION_MADOGEAR))
			return;

		t_tick time = skill_get_time(getSkillId(), skill_lv);
		if (!time) time = 30000;

		bool strip_helm   = (skill_lv == 1 || skill_lv >= 4);
		bool strip_shield = (skill_lv == 1 || skill_lv >= 4);
		bool strip_armor  = (skill_lv == 1 || skill_lv >= 4);
		bool strip_weapon = (skill_lv == 1 || skill_lv >= 4);
		bool strip_acc    = (skill_lv == 2 || skill_lv >= 4);
		bool strip_shadow = (skill_lv == 3 || skill_lv >= 4);

		if (strip_helm && !tsc->getSCE(SC_CP_HELM))
			sc_start(src, target, SC_STRIPHELM, 100, skill_lv, time);
		if (strip_shield && !tsc->getSCE(SC_CP_SHIELD))
			sc_start(src, target, SC_STRIPSHIELD, 100, skill_lv, time);
		if (strip_armor && !tsc->getSCE(SC_CP_ARMOR))
			sc_start(src, target, SC_STRIPARMOR, 100, skill_lv, time);
		if (strip_weapon && !tsc->getSCE(SC_CP_WEAPON))
			sc_start(src, target, SC_STRIPWEAPON, 100, skill_lv, time);
		if (strip_acc)
			sc_start(src, target, SC__STRIPACCESSORY, 100, skill_lv, time);
		if (strip_shadow && !tsc->getSCE(SC_PROTECTSHADOWEQUIP))
			sc_start(src, target, SC_SHADOW_STRIP, 100, skill_lv, time);
	} else {
		map_foreachinallrange(skill_area_sub, target, skill_get_splash(getSkillId(), skill_lv), BL_CHAR, src, getSkillId(), skill_lv, tick, flag | BCT_ENEMY | 1, skill_castend_nodamage_id);
		clif_skill_nodamage(src, *src, IQ_MASSIVE_F_BLASTER, skill_lv);
	}
}