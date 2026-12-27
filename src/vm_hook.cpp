#include "vm_hook.h"
#include "VMTHook.h"

namespace slavetats_ng
{

	//namespace vm_hook
	//{
	//
	//	void vm_hook::install(RE::BSScript::IVirtualMachine* a_vm)
	//	{
	//		logger::info("[vm_hook] installing hook");
	//		bind_native_function = (bind_native_function_t)HookMethod((LPVOID)a_vm, (PVOID)bind_native_function_hook, 24 * sizeof(void*));
	//	}

	//	bool vm_hook::bind_native_function_hook([[maybe_unused]] RE::BSScript::IVirtualMachine* self, RE::BSScript::IFunction* a_fn)
	//	{
	//		bool result;
	//		//std::thread t1{
	//		//	[&] {
	//				auto addr = (char*)&(*a_fn) + 0x50;
	//				const auto callback = *reinterpret_cast<std::uintptr_t*>(addr);
	//				logger::info("[vm_hook] object: {}, name: {}, callback: {}", a_fn->GetObjectTypeName(), a_fn->GetName(), callback);
	//				result = bind_native_function(self, a_fn);
	//		//	}
	//		//};
	//		//t1.join();
	//		return result;
	//	}

	//	vm_hook::bind_native_function_t vm_hook::bind_native_function = nullptr;
	//	

	//}

	namespace vm
	{
		/*
		std::uintptr_t get_script_function(
			const RE::BSFixedString& a_script_name,
			const RE::BSFixedString& a_function_name)
		{
			RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo> typeInfo;
			auto                                              vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (vm && vm->GetScriptObjectType(a_script_name, typeInfo) && typeInfo) {
				auto funcIter = typeInfo->GetGlobalFuncIter();
				auto numFuncs = typeInfo->GetNumGlobalFuncs();
				for (std::uint32_t i = 0; i < numFuncs; ++i, ++funcIter) {
					auto func = funcIter->func;
					if (func && func->GetIsNative()) {
						if (func->GetName() == a_function_name) {
							auto           nativeFnAddr = reinterpret_cast<char*>(func.get());
							char*          stdFunctionAddr = nativeFnAddr + 0x50;
							std::uintptr_t rawFunctionAddress = *reinterpret_cast<std::uintptr_t*>(stdFunctionAddr);
							if (rawFunctionAddress > 0x00010000) {  // simple validity check
								logger::debug("vm::get_script_function: Found {}.{} at: {:X}", a_script_name, a_function_name, rawFunctionAddress);
								return rawFunctionAddress;
							} else {
								logger::error("vm::get_script_function: {}.{} address is invalid: {:X}", a_script_name, a_function_name, rawFunctionAddress);
								return 0;
							}
						}
					}
				}
			}
			logger::error("vm::get_script_function: script object {} not found", a_script_name);
			return 0;
		}
		*/

		namespace
		{
			bool is_executable_address(std::uintptr_t a_addr)
			{
				if (a_addr <= 0x00010000) {
					return false;
				}
				MEMORY_BASIC_INFORMATION mbi{};
				if (VirtualQuery(reinterpret_cast<LPCVOID>(a_addr), &mbi, sizeof(mbi)) == 0) {
					return false;
				}
				constexpr DWORD execFlags = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
				return (mbi.State == MEM_COMMIT) && ((mbi.Protect & execFlags) != 0);
			}
		}

		std::uintptr_t get_script_function(
			const RE::BSFixedString& a_script_name,
			const RE::BSFixedString& a_function_name)
		{
			RE::BSTSmartPointer<RE::BSScript::ObjectTypeInfo> typeInfo;
			auto                                              vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (vm && vm->GetScriptObjectType(a_script_name, typeInfo) && typeInfo) {
				auto funcIter = typeInfo->GetGlobalFuncIter();
				auto numFuncs = typeInfo->GetNumGlobalFuncs();
				for (std::uint32_t i = 0; i < numFuncs; ++i, ++funcIter) {
					auto func = funcIter->func;
					if (func && func->GetIsNative()) {
						if (func->GetName() == a_function_name) {
							auto           nativeFnAddr = reinterpret_cast<std::uintptr_t>(func.get());
							std::uintptr_t addrAt50 = *reinterpret_cast<std::uintptr_t*>(nativeFnAddr + 0x50);

							// 1. Altes Layout (SKSE NativeFunctionX): Roher Funktionszeiger direkt bei +0x50
							if (is_executable_address(addrAt50)) {
								logger::debug("vm::get_script_function: Found {}.{} (legacy layout) at: {:X}", a_script_name, a_function_name, addrAt50);
								return addrAt50;
							}

							// 2. Neues Layout (CommonLibSSE-NG std::function): VTable bei +0x50, Funktionszeiger bei +0x58
							if (addrAt50 > 0x00010000) {
								std::uintptr_t addrAt58 = *reinterpret_cast<std::uintptr_t*>(nativeFnAddr + 0x58);
								if (is_executable_address(addrAt58)) {
									logger::debug("vm::get_script_function: Found {}.{} (std::function layout) at: {:X}", a_script_name, a_function_name, addrAt58);
									return addrAt58;
								}
							}

							logger::error("vm::get_script_function: {}.{} address is invalid (0x50={:X})", a_script_name, a_function_name, addrAt50);
							return 0;
						}
					}
				}
			}
			logger::error("vm::get_script_function: script object {} not found", a_script_name);
			return 0;
		}

	}

}
