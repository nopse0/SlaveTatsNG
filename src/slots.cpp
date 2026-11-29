#include "jcontainers_wrapper.h"
#include "tattoo.h"
#include "constants.h"
#include "logging.h"

using namespace slavetats_ng::jcwrapper;

namespace slavetats_ng
{

	namespace slots
	{

		int add_and_get_tattoo_internal(RE::Actor* a_target, int a_tattoo, int a_slot, bool a_ignore_tattoo_lock) {
			if (!a_target) return 0;

			RE::BSFixedString area = JMap::getStr(a_tattoo, "area");
			RE::BSFixedString texture = JMap::getStr(a_tattoo, "texture");

			// logger::info("add_and_get_tattoo_internal a_target = {}, a_tattoo = {}, a_slot = {}, area = {}, texture = {}", (void*)a_target, a_tattoo, a_slot, area, texture);

			if (a_slot == -1 && JMap::hasKey(a_tattoo, "slot")) {
				a_slot = JMap::getInt(a_tattoo, "slot");
			}

			if (a_slot == -1) {
				a_slot = _available_slot(a_target, area);
			}
			if (a_slot == -1) {
				return 0;
			}

			if (remove_tattoo_from_slot(a_target, area, a_slot, a_ignore_tattoo_lock)) {
				return 0;
			}

			if (texture == "") {
				return a_tattoo;
			}

			// logger::info("add_and_get_tattoo_internal position #1");

			const std::string path = std::string(ROOT()) + std::string(PREFIX()) + texture.c_str();
			RE::BSResourceNiBinaryStream stream(path.c_str() + 5);  // skip "Data\"
			if (!stream.good()) {
				return 0;
			}

			// logger::info("add_and_get_tattoo_internal position #2");

			RE::BSFixedString exclusion = JMap::getStr(a_tattoo, "excluded_by");
			if (exclusion != "") {
				if (has_applied_tattoos_with_attribute(a_target, exclusion, "", -1)) {
					return 0;
				}
			}

			// logger::info("add_and_get_tattoo_internal position #3");

			RE::BSFixedString requirement = JMap::getStr(a_tattoo, "requires");
			if (requirement != "") {
				if (!has_applied_tattoos_with_attribute(a_target, requirement, "", -1)) {
					return 0;
				}
			}

			// logger::info("add_and_get_tattoo_internal position #4");

			int applied = JFormDB::getObj(a_target, ".SlaveTats.applied");
			if (applied == 0) {
				applied = JValue::addToPool(JArray::object(), "SlaveTats-_add_and_get_tattoo");
				JFormDB::setObj(a_target, ".SlaveTats.applied", applied);
			}

			// logger::info("add_and_get_tattoo_internal position #5");

			int apply_tattoo = JValue::addToPool(JValue::shallowCopy(a_tattoo), "SlaveTats-_add_and_get_tattoo");
			JMap::setInt(apply_tattoo, "slot", a_slot);
			JArray::addObj(applied, apply_tattoo);

			JFormDB::setInt(a_target, ".SlaveTats.updated", 1);

			JValue::cleanPool("SlaveTats-_add_and_get_tattoo");

			// _log_jcontainer(applied, "");
			// log_tattoo("apply_tattoo:", apply_tattoo);

			// logger::info("add_and_get_tattoo_internal apply_tattoo = {}", apply_tattoo);

			return apply_tattoo;
		}


	}

}
