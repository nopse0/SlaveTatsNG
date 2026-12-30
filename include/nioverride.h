#pragma once

#include "skee-modders-resource-v0-4-19-16/SKEE_IPluginInterface.h"

namespace slavetats_ng
{
	namespace nioverride
	{
		namespace detail
		{
			inline bool IsRaceMenu05OrNewer()
			{
				static const bool cachedResult = []() {
					HMODULE hMod = GetModuleHandleA("skee64.dll");
					if (!hMod)
						return false;

					char path[MAX_PATH];
					GetModuleFileNameA(hMod, path, MAX_PATH);

					DWORD handle = 0;
					DWORD size = GetFileVersionInfoSizeA(path, &handle);
					if (size == 0)
						return false;

					std::vector<uint8_t> data(size);
					if (!GetFileVersionInfoA(path, handle, size, data.data()))
						return false;

					VS_FIXEDFILEINFO* fileInfo = nullptr;
					UINT              len = 0;
					if (VerQueryValueA(data.data(), "\\", reinterpret_cast<LPVOID*>(&fileInfo), &len)) {
						uint16_t major = HIWORD(fileInfo->dwFileVersionMS);
						uint16_t minor = LOWORD(fileInfo->dwFileVersionMS);
						return (major > 0) || (major == 0 && minor >= 5);
					}
					return false;
				}();
				return cachedResult;
			}

			// Hilfsstruktur zur automatischen Typ-Umwandlung für die alte SKSE-ABI
			template <typename T>
			struct OldArgType
			{
				using type = T;
				static constexpr T Convert(T val) { return val; }
			};

			// Spezialisierung: RE::BSFixedString -> const char* für RaceMenu < 0.5.0
			template <>
			struct OldArgType<RE::BSFixedString>
			{
				using type = const char*;
				static const char* Convert(const RE::BSFixedString& val) { return val.c_str(); }
			};

			// Generischer Funktions-Wrapper
			template <typename Ret, typename... Args>
			class NativeFunc
			{
			public:
				using NewSig = Ret (*)(void*, Args...);
				using OldSig = Ret (*)(void*, typename OldArgType<std::decay_t<Args>>::type...);

				void* address = nullptr;

				Ret operator()(Args... args) const
				{
					if (!address) {
						if constexpr (!std::is_void_v<Ret>) {
							return Ret{};
						} else {
							return;
						}
					}

					if (IsRaceMenu05OrNewer()) {
						return reinterpret_cast<NewSig>(address)(nullptr, std::forward<Args>(args)...);
					} else {
						return reinterpret_cast<OldSig>(address)(
							nullptr,
							OldArgType<std::decay_t<Args>>::Convert(std::forward<Args>(args))...);
					}
				}

				explicit operator bool() const noexcept { return address != nullptr; }
			};

			void init();

			inline NativeFunc<int32_t> get_num_body_overlays;
			inline NativeFunc<int32_t> get_num_face_overlays;
			inline NativeFunc<int32_t> get_num_hand_overlays;
			inline NativeFunc<int32_t> get_num_feet_overlays;

			inline NativeFunc<void, RE::TESObjectREFR*> add_overlays;
			inline NativeFunc<void, RE::Actor*>         apply_node_overrides;
			inline NativeFunc<bool, RE::TESObjectREFR*> has_overlays;
			inline NativeFunc<void, RE::TESObjectREFR*> remove_overlays;

			inline NativeFunc<void, RE::TESObjectREFR*, bool, RE::BSFixedString, int32_t, int32_t, float, bool>             add_node_override_float;
			inline NativeFunc<void, RE::TESObjectREFR*, bool, RE::BSFixedString, int32_t, int32_t, int32_t, bool>           add_node_override_int;
			inline NativeFunc<void, RE::TESObjectREFR*, bool, RE::BSFixedString, int32_t, int32_t, RE::BSFixedString, bool> add_node_override_string;

			inline NativeFunc<float, RE::TESObjectREFR*, bool, RE::BSFixedString, int32_t, int32_t>             get_node_override_float;
			inline NativeFunc<int32_t, RE::TESObjectREFR*, bool, RE::BSFixedString, int32_t, int32_t>           get_node_override_int;
			inline NativeFunc<RE::BSFixedString, RE::TESObjectREFR*, bool, RE::BSFixedString, int32_t, int32_t> get_node_override_string;

			inline NativeFunc<bool, RE::TESObjectREFR*, bool, RE::BSFixedString, int32_t, int32_t> has_node_override;
			inline NativeFunc<void, RE::TESObjectREFR*, bool, RE::BSFixedString, int32_t, int32_t> remove_node_override;
		}

		inline int32_t GetNumBodyOverlays()
		{
			return detail::get_num_body_overlays();
		}
		inline int32_t GetNumFaceOverlays()
		{
			return detail::get_num_face_overlays();
		}
		inline int32_t GetNumHandOverlays()
		{
			return detail::get_num_hand_overlays();
		}
		inline int32_t GetNumFeetOverlays()
		{
			return detail::get_num_feet_overlays();
		}

		inline void AddOverlays(RE::TESObjectREFR* a_ref)
		{
			detail::add_overlays(a_ref);
		}
		inline void ApplyNodeOverrides(RE::Actor* a_actor)
		{
			detail::apply_node_overrides(a_actor);
		}

		inline void AddNodeOverrideFloat(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, float a_value, bool a_persist)
		{
			detail::add_node_override_float(a_ref, a_female, a_node, a_key, a_index, a_value, a_persist);
		}
		inline void AddNodeOverrideInt(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, int32_t a_value, bool a_persist)
		{
			detail::add_node_override_int(a_ref, a_female, a_node, a_key, a_index, a_value, a_persist);
		}
		inline void AddNodeOverrideString(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, RE::BSFixedString a_value, bool a_persist)
		{
			detail::add_node_override_string(a_ref, a_female, a_node, a_key, a_index, a_value, a_persist);
		}

		inline float GetNodeOverrideFloat(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index)
		{
			return detail::get_node_override_float(a_ref, a_female, a_node, a_key, a_index);
		}
		inline int32_t GetNodeOverrideInt(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index)
		{
			return detail::get_node_override_int(a_ref, a_female, a_node, a_key, a_index);
		}
		inline RE::BSFixedString GetNodeOverrideString(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index)
		{
			return detail::get_node_override_string(a_ref, a_female, a_node, a_key, a_index);
		}

		inline bool HasNodeOverride(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index)
		{
			return detail::has_node_override(a_ref, a_female, a_node, a_key, a_index);
		}
		inline bool HasOverlays(RE::TESObjectREFR* a_ref)
		{
			return detail::has_overlays(a_ref);
		}

		inline void RemoveNodeOverride(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index)
		{
			detail::remove_node_override(a_ref, a_female, a_node, a_key, a_index);
		}
		inline void RemoveOverlays(RE::TESObjectREFR* a_ref)
		{
			detail::remove_overlays(a_ref);
		}

	}



#if 0
	// Functions retrieved from Papyrus bindings
	namespace nioverride
	{
		namespace detail
		{
			void init();
		}


		int32_t GetNumBodyOverlays();
		int32_t GetNumFaceOverlays();
		int32_t GetNumHandOverlays();
		int32_t GetNumFeetOverlays();

		void AddOverlays(RE::TESObjectREFR* a_ref);
		void ApplyNodeOverrides(RE::Actor* a_actor);

		void AddNodeOverrideFloat(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, float a_value, bool a_persist);
		void AddNodeOverrideInt(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, int32_t a_value, bool a_persist);
		void AddNodeOverrideString(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index, RE::BSFixedString a_value, bool a_persist);

		float GetNodeOverrideFloat(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index);
		int32_t GetNodeOverrideInt(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index);
		RE::BSFixedString GetNodeOverrideString(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index);

		bool HasNodeOverride(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index);
		bool HasOverlays(RE::TESObjectREFR* a_ref);
		
		void RemoveNodeOverride(RE::TESObjectREFR* a_ref, bool a_female, RE::BSFixedString a_node, int32_t a_key, int32_t a_index);
		void RemoveOverlays(RE::TESObjectREFR* a_ref);
	}

	// Modern c++ interface of RaceMenu
	namespace skee
	{
		inline skee_ns::IOverrideInterface* override_interface = nullptr;
		inline skee_ns::IOverlayInterface*  overlay_interface = nullptr;

		namespace detail
		{
			void init();

			skee_ns::IInterfaceMap* get_interface_map();
			skee_ns::IOverlayInterface* get_overlay_interface(skee_ns::IInterfaceMap* a_map);
			skee_ns::IOverrideInterface* get_override_interface(skee_ns::IInterfaceMap* a_map);
		}

		// Variant class which can be used with the interfaces
		class variant : public slavetats_ng::skee_ns::IOverrideInterface::SetVariant, public slavetats_ng::skee_ns::IOverrideInterface::GetVariant
		{
		public:
			typedef slavetats_ng::skee_ns::IOverrideInterface::SetVariant::Type Type;
			
			variant() :
				_type(Type::None) {}
			variant(int32_t a_i) :
				_type(Type::Int), _u{ a_i } {}
			variant(float a_f) :
				_type(Type::Float), _u{ ._flt = a_f } {}
			variant(const char* a_str) :
				_type(Type::String), _u{ ._str = a_str } {}
			variant(bool a_b) :
				_type(Type::Bool), _u{ ._bool = a_b } {}
			variant(const RE::BGSTextureSet* a_texset) :
				_type(Type::TextureSet), _u{ ._texset = a_texset } {}

			virtual Type               GetType() override { return _type; }
			virtual int32_t            Int() override { return _u._int; }
			virtual float              Float() override { return _u._flt; }
			virtual const char*        String() override { return _u._str; }
			virtual bool               Bool() override { return _u._bool; }
			virtual RE::BGSTextureSet* TextureSet() override { return const_cast<RE::BGSTextureSet*>(_u._texset); }

			virtual void Int(const int32_t i) override
			{
				_type = Type::Int;
				_u._int = i;
			}
			virtual void Float(const float f) override
			{
				_type = Type::Float;
				_u._flt = f;
			}
			virtual void String(const char* str) override
			{
				_type = Type::String;
				_u._str = str;
			}
			virtual void Bool(const bool b) override
			{
				_type = Type::Bool;
				_u._bool = b;
			}
			virtual void TextureSet(const RE::BGSTextureSet* textureSet) override
			{
				_type = Type::TextureSet;
				_u._texset = textureSet;
			}

		private:
			Type _type;
			union _u_t
			{
				int32_t                  _int;
				float                    _flt;
				bool                     _bool;
				const char*              _str;
				const RE::BGSTextureSet* _texset;
			} _u;
		};

	}

#endif
}
