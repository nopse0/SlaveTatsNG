#pragma once

#include "skee-modders-resource-v0-4-19-16/SKEE_IPluginInterface.h"

namespace slavetats_ng
{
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


}
