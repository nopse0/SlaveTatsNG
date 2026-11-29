#include "high_level_api.h"
#include "papyrus_high_level_api.h"

namespace slavetats_ng
{
	namespace high_level_api
	{
		namespace papyrus
		{
			namespace ng = slavetats_ng;

			RE::BSScript::LatentStatus simple_add_tattoo_ng(
				RE::BSScript::Internal::VirtualMachine* a_vm,
				RE::VMStackID                           a_stack_id,
				RE::StaticFunctionTag*,
				RE::Actor*        a_target,
				RE::BSFixedString a_section,
				RE::BSFixedString a_name,
				int               a_color,
				bool              a_last,
				bool              a_silent,
				float             a_alpha)
			{
				auto err = ng::simple_add_tattoo_ng(a_target, a_section, a_name, a_color, a_last, a_stack_id, a_stack_id);
				if (!err) {
					return RE::BSScript::LatentStatus::kStarted;
				} else {
					a_vm->ReturnLatentResult(a_stack_id, true);  // error, return true
					return RE::BSScript::LatentStatus::kStarted;
				}
			}

			bool simple_remove_tattoo_ng(RE::StaticFunctionTag*, RE::Actor* a_target, RE::BSFixedString a_section, RE::BSFixedString a_name, bool a_last,
				bool a_silent)
			{
				fail_t result = ng::simple_remove_tattoo_ng(a_target, a_section, a_name, a_last);
				return result;
			}			

			void register_functions(const char* clazz, RE::BSScript::IVirtualMachine* vm)
			{
				vm->RegisterLatentFunction<fail_t>("simple_add_tattoo", clazz, simple_add_tattoo_ng);
				vm->RegisterFunction("simple_remove_tattoo", clazz, simple_remove_tattoo_ng);
			}

		}
	}
}
