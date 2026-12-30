#include "vm_hook.h"
#include "nioverride.h"

namespace slavetats_ng
{
	namespace nioverride
	{
		namespace detail
		{
			void init()
			{
				get_num_body_overlays.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "GetNumBodyOverlays");
				release_assert(get_num_body_overlays.address);
				get_num_face_overlays.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "GetNumFaceOverlays");
				release_assert(get_num_face_overlays.address);
				get_num_hand_overlays.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "GetNumHandOverlays");
				release_assert(get_num_hand_overlays.address);
				get_num_feet_overlays.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "GetNumFeetOverlays");
				release_assert(get_num_feet_overlays.address);

				add_overlays.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "AddOverlays");
				release_assert(add_overlays.address);
				apply_node_overrides.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "ApplyNodeOverrides");
				release_assert(apply_node_overrides.address);

				add_node_override_float.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "AddNodeOverrideFloat");
				release_assert(add_node_override_float.address);
				add_node_override_int.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "AddNodeOverrideInt");
				release_assert(add_node_override_int.address);
				add_node_override_string.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "AddNodeOverrideString");
				release_assert(add_node_override_string.address);

				get_node_override_float.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "GetNodeOverrideFloat");
				release_assert(get_node_override_float.address);
				get_node_override_int.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "GetNodeOverrideInt");
				release_assert(get_node_override_int.address);
				get_node_override_string.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "GetNodeOverrideString");
				release_assert(get_node_override_string.address);

				has_node_override.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "HasNodeOverride");
				release_assert(has_node_override.address);
				has_overlays.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "HasOverlays");
				release_assert(has_overlays.address);

				remove_node_override.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "RemoveNodeOverride");
				release_assert(remove_node_override.address);
				remove_overlays.address = (void*)slavetats_ng::vm::get_script_function("NiOverride", "RemoveOverlays");
				release_assert(remove_overlays.address);
			}
		}
	}

#if 0
	namespace nioverride
	{
		namespace detail
		{
			using get_num_body_overlays_t = int32_t (*)(void*);
			get_num_body_overlays_t get_num_body_overlays = nullptr;
			using get_num_face_overlays_t = int32_t (*)(void*);
			get_num_face_overlays_t get_num_face_overlays = nullptr;
			using get_num_hand_overlays_t = int32_t (*)(void*);
			get_num_hand_overlays_t get_num_hand_overlays = nullptr;
			using get_num_feet_overlays_t = int32_t (*)(void*);
			get_num_feet_overlays_t get_num_feet_overlays = nullptr;

			using add_overlays_t = void (*)(void*, RE::TESObjectREFR* a_ref);
			add_overlays_t add_overlays = nullptr;
			using apply_node_overrides_t = void (*)(void*, RE::Actor* a_ref);
			apply_node_overrides_t apply_node_overrides = nullptr;

			using add_node_override_float_t = void (*)(void*, RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, float a_value, bool a_persist);
			add_node_override_float_t add_node_override_float = nullptr;
			using add_node_override_int_t = void (*)(void*, RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, int32_t a_value, bool a_persist);
			add_node_override_int_t add_node_override_int = nullptr;
			using add_node_override_string_t = void (*)(void*, RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, RE::BSFixedString a_value, bool a_persist);
			add_node_override_string_t add_node_override_string = nullptr;

			using get_node_override_float_t = float (*)(void*, RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index);
			get_node_override_float_t get_node_override_float = nullptr;
			using get_node_override_int_t = int32_t (*)(void*, RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index);
			get_node_override_int_t get_node_override_int = nullptr;
			using get_node_override_string_t = RE::BSFixedString (*)(void*, RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index);
			get_node_override_string_t get_node_override_string = nullptr;

			using has_node_override_t = bool (*)(void*, RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index);
			has_node_override_t has_node_override = nullptr;
			using has_overlays_t = bool (*)(void*, RE::TESObjectREFR* a_ref);
			has_overlays_t has_overlays = nullptr;

			using remove_node_override_t = void (*)(void*, RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index);
			remove_node_override_t remove_node_override = nullptr;
			using remove_overlays_t = void (*)(void*, RE::TESObjectREFR* a_ref);
			remove_overlays_t remove_overlays = nullptr;

			void init()
			{
				get_num_body_overlays = (get_num_body_overlays_t)slavetats_ng::vm::get_script_function("NiOverride", "GetNumBodyOverlays");
				release_assert(get_num_body_overlays);
				get_num_face_overlays = (get_num_face_overlays_t)slavetats_ng::vm::get_script_function("NiOverride", "GetNumFaceOverlays");
				release_assert(get_num_face_overlays);
				get_num_hand_overlays = (get_num_hand_overlays_t)slavetats_ng::vm::get_script_function("NiOverride", "GetNumHandOverlays");
				release_assert(get_num_hand_overlays);
				get_num_feet_overlays = (get_num_feet_overlays_t)slavetats_ng::vm::get_script_function("NiOverride", "GetNumFeetOverlays");
				release_assert(get_num_feet_overlays);

				add_overlays = (add_overlays_t)slavetats_ng::vm::get_script_function("NiOverride", "AddOverlays");
				release_assert(add_overlays);
				apply_node_overrides = (apply_node_overrides_t)slavetats_ng::vm::get_script_function("NiOverride", "ApplyNodeOverrides");
				release_assert(apply_node_overrides);

				add_node_override_float = (add_node_override_float_t)slavetats_ng::vm::get_script_function("NiOverride", "AddNodeOverrideFloat");
				release_assert(add_node_override_float);
				add_node_override_int = (add_node_override_int_t)slavetats_ng::vm::get_script_function("NiOverride", "AddNodeOverrideInt");
				release_assert(add_node_override_int);
				add_node_override_string = (add_node_override_string_t)slavetats_ng::vm::get_script_function("NiOverride", "AddNodeOverrideString");
				release_assert(add_node_override_string);

				get_node_override_float = (get_node_override_float_t)slavetats_ng::vm::get_script_function("NiOverride", "GetNodeOverrideFloat");
				release_assert(get_node_override_float);
				get_node_override_int = (get_node_override_int_t)slavetats_ng::vm::get_script_function("NiOverride", "GetNodeOverrideInt");
				release_assert(get_node_override_int);
				get_node_override_string = (get_node_override_string_t)slavetats_ng::vm::get_script_function("NiOverride", "GetNodeOverrideString");
				release_assert(get_node_override_string);

				has_node_override = (has_node_override_t)slavetats_ng::vm::get_script_function("NiOverride", "HasNodeOverride");
				release_assert(has_node_override);
				has_overlays = (has_overlays_t)slavetats_ng::vm::get_script_function("NiOverride", "HasOverlays");
				release_assert(has_overlays);

				remove_node_override = (remove_node_override_t)slavetats_ng::vm::get_script_function("NiOverride", "RemoveNodeOverride");
				release_assert(remove_node_override);
				remove_overlays = (remove_overlays_t)slavetats_ng::vm::get_script_function("NiOverride", "RemoveOverlays");
				release_assert(remove_overlays);
			}
		}

		int32_t GetNumBodyOverlays()
		{
			return detail::get_num_body_overlays(nullptr);
		}
		int32_t GetNumFaceOverlays()
		{
			return detail::get_num_face_overlays(nullptr);
		}
		int32_t GetNumHandOverlays()
		{
			return detail::get_num_hand_overlays(nullptr);
		}
		int32_t GetNumFeetOverlays()
		{
			return detail::get_num_feet_overlays(nullptr);
		}

		void AddOverlays(RE::TESObjectREFR* a_ref)
		{
			detail::add_overlays(nullptr, a_ref);
		}
		void ApplyNodeOverrides(RE::Actor* a_actor)
		{
			detail::apply_node_overrides(nullptr, a_actor);
		}

		void AddNodeOverrideFloat(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, float a_value, bool a_persist)
		{
			detail::add_node_override_float(nullptr, a_ref, a_female, a_node, a_key, a_index, a_value, a_persist);
		}
		void AddNodeOverrideInt(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, int32_t a_value, bool a_persist)
		{
			detail::add_node_override_int(nullptr, a_ref, a_female, a_node, a_key, a_index, a_value, a_persist);
		}
		void AddNodeOverrideString(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, RE::BSFixedString a_value, bool a_persist)
		{
			detail::add_node_override_string(nullptr, a_ref, a_female, a_node, a_key, a_index, a_value, a_persist);
		}

		float GetNodeOverrideFloat(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index)
		{
			return detail::get_node_override_float(nullptr, a_ref, a_female, a_node, a_key, a_index);
		}
		int32_t GetNodeOverrideInt(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index)
		{
			return detail::get_node_override_int(nullptr, a_ref, a_female, a_node, a_key, a_index);
		}
		RE::BSFixedString GetNodeOverrideString(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index)
		{
			return detail::get_node_override_string(nullptr, a_ref, a_female, a_node, a_key, a_index);
		}

		bool HasNodeOverride(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index)
		{
			return detail::has_node_override(nullptr, a_ref, a_female, a_node, a_key, a_index);
		}
		bool HasOverlays(RE::TESObjectREFR* a_ref)
		{
			return detail::has_overlays(nullptr, a_ref);
		}

		void RemoveNodeOverride(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index)
		{
			detail::remove_node_override(nullptr, a_ref, a_female, a_node, a_key, a_index);
		}
		void RemoveOverlays(RE::TESObjectREFR* a_ref)
		{
			detail::remove_overlays(nullptr, a_ref);
		}


	}

	namespace skee
	{
		namespace detail
		{
			skee_ns::IInterfaceMap* get_interface_map()
			{
				skee_ns::InterfaceExchangeMessage msg;
				auto sender = skee_ns::InterfaceExchangeMessage::kMessage_ExchangeInterface;
				auto intfc = SKSE::GetMessagingInterface();
				intfc->Dispatch(sender, (void*)&msg, sizeof(skee_ns::InterfaceExchangeMessage*), "SKEE");
				return msg.interfaceMap ? msg.interfaceMap : nullptr;
			}

			skee_ns::IOverlayInterface* get_overlay_interface(skee_ns::IInterfaceMap* a_map)
			{
				auto intfc = a_map->QueryInterface("Overlay");
				return static_cast<skee_ns::IOverlayInterface*>(intfc);
			}

			skee_ns::IOverrideInterface* get_override_interface(skee_ns::IInterfaceMap* a_map)
			{
				auto intfc = a_map->QueryInterface("Override");
				return static_cast<skee_ns::IOverrideInterface*>(intfc);
			}

			void init()
			{
				if (auto iMap = get_interface_map()) {
					override_interface = get_override_interface(iMap);
					overlay_interface = get_overlay_interface(iMap);
				}
			}
		}
	}
#endif
}
