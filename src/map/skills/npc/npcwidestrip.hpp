#pragma once

#include "../skill_impl.hpp"

class SkillNpcWideStrip : public SkillImpl {
public:
	SkillNpcWideStrip();

	void castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const override;
};