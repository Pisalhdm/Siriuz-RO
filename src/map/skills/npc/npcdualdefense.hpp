#pragma once

#include "../skill_impl.hpp"

class SkillNpcDualDefense : public SkillImpl {
public:
	SkillNpcDualDefense();

	void castendNoDamageId(block_list *src, block_list *target, uint16 skill_lv, t_tick tick, int32& flag) const override;
};