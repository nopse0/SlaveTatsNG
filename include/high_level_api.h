#pragma once

namespace slavetats_ng
{
	fail_t simple_add_tattoo_ng(RE::Actor* a_target, RE::BSFixedString a_section, RE::BSFixedString a_name, int a_color,
		bool a_last, float a_alpha, std::optional<RE::VMStackID> a_stack_id);

	bool simple_remove_tattoo_ng(RE::Actor* a_target, RE::BSFixedString a_section, RE::BSFixedString a_name,
		bool a_last);
}
