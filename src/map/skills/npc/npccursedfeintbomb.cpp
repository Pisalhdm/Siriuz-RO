// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

#include "npccursedfeintbomb.hpp"

#include "map/clif.hpp"
#include "map/map.hpp"
#include "map/mob.hpp"
#include "map/status.hpp"
#include "map/unit.hpp"

SkillNpcCursedFeintBomb::SkillNpcCursedFeintBomb() : SkillImpl(NPC_CURSED_FEINTBOMB) {
}

void SkillNpcCursedFeintBomb::castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const {
	t_tick hide_time = skill_get_time(getSkillId(), skill_lv);
	if (hide_time <= 0)
		hide_time = 1500;

	t_tick delay_time = skill_get_time2(getSkillId(), skill_lv);
	if (delay_time <= 0)
		delay_time = 1000;

	if (flag & 1) {
		if (target == src)
			return;
		// ถ้าไม่อยากให้มอนสเตอร์ระดับ Boss ตัวอื่นถูกแข็ง ให้เปิดบรรทัดนี้:
		// if (status_get_class_(target) == CLASS_BOSS) return;

		// ใส่ flag บังคับติด 100% และไม่ถูกลดเวลา (ตั้งเวลาสำรองเผื่อไว้)
		if (status_change_start(src, target, SC_CURSEDCIRCLE_TARGET, 10000, skill_lv, src->id, 0, 0,
			delay_time + hide_time + 2000, SCSTART_NOAVOID | SCSTART_NOTICKDEF | SCSTART_NORATEDEF)) {
			if (target->type == BL_MOB)
				mob_unlocktarget(BL_CAST(BL_MOB, target), tick);
			clif_bladestop(*src, target->id, true);
		}
		return;
	}

	// 1) แข็งผู้เล่นและ MOB รอบตัวตามระยะ SplashArea ใน skill_db.yml
	clif_skill_damage(*src, *target, tick, status_get_amotion(src), 0, DMGVAL_IGNORE, 1, getSkillId(), skill_lv, DMG_SINGLE);
	map_foreachinallrange(skill_area_sub, src, skill_get_splash(getSkillId(), skill_lv), BL_CHAR,
		src, getSkillId(), skill_lv, tick, flag | BCT_ALL | 1, skill_castend_nodamage_id);

	// 2) แช่แข็ง/หยุดตัวผู้ร่ายเองด้วย (ป้องกันมอนตีต่อระหว่างรอ Duration2)
	status_change_start(src, src, SC_CURSEDCIRCLE_TARGET, 10000, skill_lv, src->id, 0, 0,
		delay_time + 500, SCSTART_NOAVOID | SCSTART_NOTICKDEF | SCSTART_NORATEDEF);
	if (mob_data* md = BL_CAST(BL_MOB, src))
		mob_unlocktarget(md, tick);
	unit_stop_walking(src, USW_NONE);
	unit_stop_attack(src);
	if (unit_data* ud = unit_bl2ud(src)) {
		ud->canmove_tick = tick + delay_time;
		ud->canact_tick = tick + delay_time;
	}

	// 3) ฮีลผู้ร่ายด้วย NPC_ALLHEAL (Lv 1–5 ปิดฮีล / Lv 6–10 เปิดฮีล)
	if (skill_lv >= 6) {
		int32 heal = status_percent_heal(src, 100, 0);
		clif_skill_nodamage(nullptr, *src, AL_HEAL, heal);
		// ถ้าอยากรีเซ็ตดาเมจ MVP ด้วยให้เปิด 2 บรรทัดล่าง:
		// if (mob_data* md = BL_CAST(BL_MOB, src))
		//     md->dmglog.clear();
	}

	// 4) แสดงเอฟเฟค KG_KAGEHUMI (EFST_KG_KAGEHUMI) แค่ 200 ms หลังใช้งาน
	// สำคัญ: พารามิเตอร์ target ของ skill_addtimerskill ต้องเป็น 0 เพื่อเข้ากิ่ง else ใน skill_timerskill()
	clif_status_change_sub(src, src->id, EFST_KG_KAGEHUMI, 1, 200, 1, 0, 0, AREA);
	skill_addtimerskill(src, tick + 200, 0, 0, 0, getSkillId(), skill_lv, 1, 0);

	// 5) รอตาม Duration2 (1000 ms) แล้วค่อยย้ายตำแหน่ง + หายตัว + คลายแข็ง
	skill_addtimerskill(src, tick + delay_time, 0, 0, 0, getSkillId(), skill_lv, 2, 0);
}
