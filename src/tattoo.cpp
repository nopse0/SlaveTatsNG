#include "jcontainers_wrapper.h"
#include "constants.h"
#include "overlays.h"
#include "skse64_native_papyrus.h"
#include "primary_api.h"
#include "query.h"
#include "logging.h"
#include "synchronizer.h"
#include <cstring>
#include "tattoo.h"

#include "nioverride.h"
namespace NiOverride = slavetats_ng::nioverride;


//using namespace slavetats_ng::skee_wrapper;
using namespace slavetats_ng::jcwrapper;
namespace StringUtil = skse64_native_papyrus;
using std::string;
using std::to_string;

namespace slavetats_ng
{
	fail_t external_slots(RE::Actor* a_target, RE::BSFixedString a_area, int a_matches)
	{
		if (!a_target) {
			logger::info("a_target is null");
			return true;
		}

		RE::TESNPC* npc = a_target->GetActorBase();
		bool isFemale = (bool)(npc->GetSex() == 1);

		RE::BSFixedString prefix = PREFIX();
		RE::BSFixedString suffix = "default.dds";

		int prefix_length = (int)prefix.length();
		int suffix_length = (int)suffix.length();

		int i = SLOTS(a_area);
		while (i > 0) {
			i -= 1;
			RE::BSFixedString nodeName = string(a_area) + " [Ovl" + to_string(i) + "]";
			RE::BSFixedString overlay_path = NiOverride::GetNodeOverrideString(a_target, isFemale, nodeName.c_str(), 9, 0);
			RE::BSFixedString suffixWithSep(string("\\") + suffix.c_str());

			if (overlay_path != "" &&
				StringUtil::SubString(overlay_path, 0, prefix_length) != prefix.c_str() &&
				overlay_path != suffix &&
				StringUtil::SubString(overlay_path, (int)overlay_path.length() - suffix_length - 1) != suffixWithSep)
			{
				JArray::addInt(a_matches, i);
			} else {
				overlay_path = NiOverride::GetNodeOverrideString(a_target, isFemale, nodeName.c_str(), 9, 6);
				if (overlay_path != "" &&
					StringUtil::SubString(overlay_path, 0, prefix_length) != prefix.c_str() &&
					overlay_path != suffix &&
					StringUtil::SubString(overlay_path, (int)overlay_path.length() - suffix_length - 1) != suffixWithSep) {
					JArray::addInt(a_matches, i);
				}
			}
		}
		return false;
	}

	fail_t get_applied_tattoos_by_area(RE::Actor* a_target, int a_on_body, int a_on_face, int a_on_hands, int a_on_feet)
	{
		if (!a_target) {
			logger::info("a_target is null");
			return true;
		}

		int applied = JFormDB::getObj(a_target, ".SlaveTats.applied");
		// logger::info("get_applied_tattoos_by_area, applied={}", applied);
		// _log_jcontainer(applied, "  ");
		if (applied == 0) {
			return false;
		}

		int i = JArray::count(applied);
		while (i > 0) {
			i -= 1;

			int entry = JArray::getObj(applied, i);
			RE::BSFixedString area = JMap::getStr(entry, "area");

			if (area == "Body")
				JArray::addObj(a_on_body, entry);
			else if (area == "Face")
				JArray::addObj(a_on_face, entry);
			else if (area == "Hands")
				JArray::addObj(a_on_hands, entry);
			else if (area == "Feet")
				JArray::addObj(a_on_feet, entry);
			else {
				logger::error("Applied tattoo {} has unknown area {}", JMap::getStr(entry, "name").c_str(), area.c_str());
			}
		}

		return false;
	}

	int get_applied_tattoo_in_slot(RE::Actor* a_target, RE::BSFixedString a_area, int a_slot)
	{
		if (!a_target) {
			logger::info("a_target is null");
			return 0;
		}

		int a_template = JValue::addToPool(JMap::object(), "SlaveTats-get_applied_tattoo_in_slot");

		JMap::setStr(a_template, "area", a_area);
		JMap::setInt(a_template, "slot", a_slot);

		int matches = JValue::addToPool(JArray::object(), "SlaveTats-get_applied_tattoo_in_slot");

		if (query_applied_tattoos(a_target, a_template, matches))
		{
			JValue::cleanPool("SlaveTats-get_applied_tattoo_in_slot");
			return 0;
		}

		if (JArray::count(matches) == 0) {
			JValue::cleanPool("SlaveTats-get_applied_tattoo_in_slot");
			return 0;
		}

		int tattoo = JArray::getObj(matches, 0);

		JValue::cleanPool("SlaveTats-get_applied_tattoo_in_slot");
		return tattoo;
	}

	int _available_slot(RE::Actor* a_target, RE::BSFixedString a_area)
	{
		if (!a_target) {
			logger::info("a_target is null");
			return -1;
		}

		int external = JValue::addToPool(JArray::object(), "SlaveTats-_available_slot");

		if (external_slots(a_target, a_area, external)) {
			JValue::cleanPool("SlaveTats-_available_slot");
			return -1;
		}

		int total = SLOTS(a_area);
		int i = 0;
		while (i < total) {
			if (JArray::findInt(external, i) == -1) {
				if (get_applied_tattoo_in_slot(a_target, a_area, i) == 0) {
					JValue::cleanPool("SlaveTats-_available_slot");
					return i;
				}
			}
			i += 1;
		}

		JValue::cleanPool("SlaveTats-_available_slot");
		return -1;
	}

	fail_t _remove_tattoos(RE::Actor* a_target, int a_template, bool a_ignore_lock)
	{
		if (!a_target) {
			logger::info("a_target is null");
			return true;
		}

		int applied = JFormDB::getObj(a_target, ".SlaveTats.applied");
		if (applied == 0)
			return false;
		
		bool failed = false;

		int i = JArray::count(applied);
		while (i > 0) {
			i -= 1;

			int entry = JArray::getObj(applied, i);
			if (tattoo_matches(a_template, entry)) {
				if (JMap::getInt(entry, "locked") > 0 && !a_ignore_lock) {
					// TODO notify
					failed = true;
				} else {
					JArray::eraseIndex(applied, i);
					JFormDB::setInt(a_target, ".SlaveTats.updated", 1);
				}
			}
		}

		return failed;
	}

	fail_t remove_tattoos(RE::Actor* a_target, int a_template, bool a_ignore_lock)
	{
		if (!a_target) {
			logger::info("a_target is null");
			return true;
		}

		log_tattoo("Asked to remove matching tattoos ", a_template);

		if (upgrade_tattoos(a_target)) {
			return true;
		}

		return _remove_tattoos(a_target, a_template, a_ignore_lock);
	}

	fail_t remove_tattoo_from_slot(RE::Actor* a_target, RE::BSFixedString a_area, int a_slot, bool a_ignore_lock) 
	{
		if (!a_target) {
			logger::info("a_target is null");
			return true;
		}

		int a_template = JValue::addToPool(JMap::object(), "SlaveTats-remove_tattoo_from_slot");

		JMap::setStr(a_template, "area", a_area);
		JMap::setInt(a_template, "slot", a_slot);

		if (_remove_tattoos(a_target, a_template, a_ignore_lock)) {
			JValue::cleanPool("SlaveTats-remove_tattoo_from_slot");
			return true;
		}

		JValue::cleanPool("SlaveTats-remove_tattoo_from_slot");
		return false;
	}

	fail_t query_applied_tattoos_with_attribute(RE::Actor* a_target, RE::BSFixedString a_attrib, int a_matches,
		RE::BSFixedString a_except_area, int a_except_slot)
	{
		if (!a_target) {
			logger::info("a_target is null");
			return true;
		}

		int a_template = JValue::addToPool(JMap::object(), "SlaveTats-query_available_tattoos_with_attribute");
		JMap::setStr(a_template, a_attrib, "ANY");
		bool result = query_applied_tattoos(a_target, a_template, a_matches, a_except_area, a_except_slot);

		JValue::cleanPool("SlaveTats-query_available_tattoos_with_attribute");
		return result;
	}

	bool has_applied_tattoos_with_attribute(RE::Actor* a_target, RE::BSFixedString a_attrib, RE::BSFixedString a_except_area,
		int a_except_slot) {
		if (!a_target) {
			logger::info("a_target is null");
			return false;
		}

		int matches = JValue::addToPool(JArray::object(), "SlaveTats-has_applied_tattoos_with_attribute");
		if (query_applied_tattoos_with_attribute(a_target, a_attrib, matches, a_except_area, a_except_slot)) {
			// Log query failed
		}
		
		bool result = JArray::count(matches);
		// if (result) {
		//  Log first matching tattoo	
		//}

		JValue::cleanPool("SlaveTats-has_applied_tattoos_with_attribute"); 
		return (bool)result;
	}

	fail_t add_and_get_tattoo(RE::Actor* a_target, int a_tattoo, int a_slot, bool a_ignore_lock, std::optional<RE::VMStackID> a_stack_id)
	{
		if (!a_target) {
			return true;
		}
		synchronizer::add_task_t task{ a_tattoo, a_slot, a_ignore_lock, a_stack_id, true };
		return synchronizer::synchronizer::get_instance().schedule_add(a_target->GetFormID(), 0, task);
	}

	fail_t add_tattoo(RE::Actor* a_target, int a_tattoo, int a_slot, bool a_ignore_lock, std::optional<RE::VMStackID> a_stack_id)
	{
		if (!a_target) {
			return true;
		}
		synchronizer::add_task_t task{ a_tattoo, a_slot, a_ignore_lock, a_stack_id, false };
		return synchronizer::synchronizer::get_instance().schedule_add(a_target->GetFormID(), 0, task);
	}

}
