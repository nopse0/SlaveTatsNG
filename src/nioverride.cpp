#include "vm_hook.h"
#include "nioverride.h"

namespace slavetats_ng
{
	namespace nioverride
	{
		namespace detail
		{
			bool IsRaceMenu05OrNewer()
			{
				static const bool cachedResult = []() {
					HMODULE hMod = GetModuleHandleA("skee64.dll");
					if (!hMod) {
						hMod = GetModuleHandleA("skeevr.dll");
					}
					if (!hMod)
						return false;

					auto* dosHeader = reinterpret_cast<PIMAGE_DOS_HEADER>(hMod);
					auto* ntHeaders = reinterpret_cast<PIMAGE_NT_HEADERS>(
						reinterpret_cast<uint8_t*>(hMod) + dosHeader->e_lfanew);

					auto*                      section = IMAGE_FIRST_SECTION(ntHeaders);
					constexpr std::string_view needle = "versionlib-";

					for (WORD i = 0; i < ntHeaders->FileHeader.NumberOfSections; ++i, ++section) {
						if (std::strncmp(reinterpret_cast<const char*>(section->Name), ".rdata", 6) == 0) {
							const char* start = reinterpret_cast<const char*>(hMod) + section->VirtualAddress;
							const char* end = start + section->Misc.VirtualSize;

							auto it = std::search(start, end, needle.begin(), needle.end());
							if (it != end) {
								logger::info("CommonLibSSE-NG (RaceMenu 0.5.0+) detected !!!");
								return true;  // CommonLibSSE-NG (RaceMenu 0.5.0+)
							}
						}
					}
					logger::info("Legacy SKSE64 / SKSEVR (RaceMenu 0.4.x) detected !!!");
					return false;  // Legacy SKSE64 / SKSEVR (RaceMenu 0.4.x)
				}();
				return cachedResult;
			}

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

}
