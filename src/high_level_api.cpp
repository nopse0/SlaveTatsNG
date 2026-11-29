#include "jcontainers_wrapper.h"
#include "primary_api.h"
#include "tattoo.h"
#include "overlays.h"

using namespace slavetats_ng::jcwrapper;
using std::string;

namespace slavetats_ng
{
	// Returns the opposite than SlaveTats.simple_add_tattoo does (true on error, and false on success), otherwise I can't use
	// my existing latent 'add_tattoo' function for this 
	fail_t simple_add_tattoo_ng(RE::Actor* a_target, RE::BSFixedString a_section, RE::BSFixedString a_name, int a_color,
		bool a_last, float a_alpha, std::optional<RE::VMStackID> a_stack_id)
	{
		if (!a_target) {
			logger::info("a_target is null");
			return true;
		}

		int a_template = JValue::addToPool(JMap::object(), "SlaveTatsHighLevel");
		int matches = JValue::addToPool(JArray::object(), "SlaveTatsHighLevel");
		int tattoo = 0;

		JMap::setStr(a_template, "section", a_section);
		JMap::setStr(a_template, "name", a_name);

		if (query_available_tattoos(a_template, matches)) {
			JValue::cleanPool("SlaveTatsHighLevel");
			return true;
		}

		tattoo = JValue::addToPool(JArray::getObj(matches, 0), "SlaveTatsHighLevel");
		JMap::setInt(tattoo, "color", a_color);
		JMap::setFlt(tattoo, "invertedAlpha", 1.0f - a_alpha);

		JArray::clear(matches);

		if (query_applied_tattoos(a_target, a_template, matches)) {
			JValue::cleanPool("SlaveTatsHighLevel");
			return true;
		}

		if (JArray::count(matches) > 0) {
			JValue::cleanPool("SlaveTatsHighLevel");
			return true;
		}

		JValue::cleanPool("SlaveTatsHighLevel");

		if (a_last) {
			if (synchronize_tattoos(a_target, std::nullopt)) {
				return true;
			}
		}
		
		if (add_tattoo(a_target, tattoo, -1, false, a_stack_id)) {
			return true;  // error
		}

		return false;  // no error
	}

	// This also returns true on error, so that everything is consistent
	bool simple_remove_tattoo_ng(RE::Actor* a_target, RE::BSFixedString a_section, RE::BSFixedString a_name,
		bool a_last)
	{
		if (!a_target) {
			logger::info("a_target is null");
			return true;
		}

		int a_template = JValue::addToPool(JMap::object(), "SlaveTatsHighLevel");
		int matches = JValue::addToPool(JArray::object(), "SlaveTatsHighLevel");
		int tattoo = 0;

		JMap::setStr(a_template, "section", a_section);
		JMap::setStr(a_template, "name", a_name);

		if (query_applied_tattoos(a_target, a_template, matches)) {
			JValue::cleanPool("SlaveTatsHighLevel");
			return true;
		}

		if (JArray::count(matches) == 0) {
			JValue::cleanPool("SlaveTatsHighLevel");
			return true;
		}

		tattoo = JValue::addToPool(JArray::getObj(matches, 0), "SlaveTatsHighLevel");

		if (remove_tattoos(a_target, tattoo, true)) {
			JValue::cleanPool("SlaveTatsHighLevel");
			return true;
		}

		if (a_last) {
			if (synchronize_tattoos(a_target, std::nullopt)) {
				JValue::cleanPool("SlaveTatsHighLevel");
				return true;
			}
		}

		JValue::cleanPool("SlaveTatsHighLevel");
		return false;
	}

}
