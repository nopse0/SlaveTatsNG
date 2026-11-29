#include "overlays.h"
#include "synchronizer.h"

namespace slavetats_ng
{

	namespace synchronizer
	{

		void synchronizer::clear()
		{
			set_enabled(false);   // will be enabled again in kLoadGame/kNewGame
			{
				std::scoped_lock lock(_mutex);
				frame_index = 0;
				for (auto& slot : frames) {
					slot.clear();
				}
				frame_index = 0;
			}
		}

		static bool save_add_task(SKSE::SerializationInterface* a_serde, const add_task_t& a_task)
		{
			if (!a_serde->WriteRecordData(&a_task._tattoo_id, sizeof(a_task._tattoo_id))) return false;
			if (!a_serde->WriteRecordData(&a_task._slot, sizeof(a_task._slot))) return false;
			uint8_t locked = a_task._ignore_tattoo_locked;
			if (!a_serde->WriteRecordData(&locked, sizeof(locked))) return false;
			uint8_t has_stack = a_task._papyrus_stack.has_value();
			if (!a_serde->WriteRecordData(&has_stack, sizeof(has_stack))) return false;
			if (has_stack) {
				auto stack = a_task._papyrus_stack.value(); 
				if (!a_serde->WriteRecordData(&stack, sizeof(stack))) return false;
			}
			uint8_t return_tattoo = a_task._return_tattoo;
			if (!a_serde->WriteRecordData(&return_tattoo, sizeof(return_tattoo))) return false;
			return true;
		}

		static int32_t load_add_task(SKSE::SerializationInterface* a_serde, add_task_t& a_task) {
			int32_t  read_bytes = 0;
			uint32_t current_read = 0;
			current_read = a_serde->ReadRecordData(&a_task._tattoo_id, sizeof(a_task._tattoo_id));    // _tattoo_id
			if (current_read != sizeof(a_task._tattoo_id)) return -1; else read_bytes += current_read;
			current_read = a_serde->ReadRecordData(&a_task._slot, sizeof(a_task._slot));              // _slot
			if (current_read != sizeof(a_task._slot)) return -1; else read_bytes += current_read;
			uint8_t ignore_locked = 0;
			current_read = a_serde->ReadRecordData(&ignore_locked, sizeof(ignore_locked));
			if (current_read != sizeof(ignore_locked)) return -1; else read_bytes += current_read;
			a_task._ignore_tattoo_locked = ignore_locked != 0;                                       // _ignore_tattoo_locked
			uint8_t has_stack = false;
			a_task._papyrus_stack.reset();                                                           // _papyrus_stack (empty)
			current_read = a_serde->ReadRecordData(&has_stack, sizeof(has_stack));
			if (current_read != sizeof(has_stack)) return -1; else read_bytes += current_read;
			if (has_stack) {
				uint32_t stack = 0;
				current_read = a_serde->ReadRecordData(&stack, sizeof(stack));
				if (current_read != sizeof(stack)) return -1; else read_bytes += current_read;
				a_task._papyrus_stack = stack;                                                       // _papyrus_stack (set)
			}
			uint8_t return_tattoo = false;
			current_read = a_serde->ReadRecordData(&return_tattoo, sizeof(return_tattoo));
			if (current_read != sizeof(return_tattoo)) return -1; else read_bytes += current_read;
			a_task._return_tattoo = (return_tattoo != 0);                                            // _return_tattoo
			return read_bytes;
		}


		static bool save_task(SKSE::SerializationInterface* a_serde, const sync_task& a_task)
		{
			if (!a_serde->WriteRecordData(&a_task._actor_id, sizeof(a_task._actor_id))) return false;
			if (!a_serde->WriteRecordData(&a_task._retry_num, sizeof(a_task._retry_num))) return false;
			const auto waiter_count = static_cast<std::uint32_t>(a_task._sync_waiters.size());
			if (!a_serde->WriteRecordData(&waiter_count, sizeof(waiter_count))) return false;
			for (auto stack_id : a_task._sync_waiters) {
				if (!a_serde->WriteRecordData(&stack_id, sizeof(stack_id))) return false;
			}
			const auto add_task_count = static_cast<std::uint32_t>(a_task._add_tasks.size());
			if (!a_serde->WriteRecordData(&add_task_count, sizeof(add_task_count))) return false;
			for (auto i = 0; i < a_task._add_tasks.size(); i++) {
				if (!save_add_task(a_serde, a_task._add_tasks[i])) return false;
			}
			uint8_t flag = a_task._sync;
			if (!a_serde->WriteRecordData(&flag, sizeof(flag))) return false;
			return true;
		}



		static int32_t load_task(SKSE::SerializationInterface* a_serde, sync_task& a_task)
		{
			int32_t  read_bytes = 0;
			uint32_t current_read = 0; 
			current_read = a_serde->ReadRecordData(&a_task._actor_id, sizeof(a_task._actor_id));      // _actor_id
			if (current_read != sizeof(a_task._actor_id)) return -1; else read_bytes += current_read;
			current_read = a_serde->ReadRecordData(&a_task._retry_num, sizeof(a_task._retry_num));    // _retry_num
			if (current_read != sizeof(a_task._retry_num)) return -1; else read_bytes += current_read;
			
			uint32_t waiter_count = 0;
			current_read = a_serde->ReadRecordData(&waiter_count, sizeof(waiter_count));
			if (current_read != sizeof(waiter_count)) return -1; else read_bytes += current_read;
			std::vector<RE::VMStackID> waiters(waiter_count);
			for (std::uint32_t w = 0; w < waiter_count; ++w) {
				current_read = a_serde->ReadRecordData(&(waiters[w]), sizeof(waiters[w]));
				if (current_read != sizeof(waiters[w])) return -1; else read_bytes += current_read;
			}
			a_task._sync_waiters = std::move(waiters);                                               // _sync_waiters

			uint32_t add_task_count = 0;
			current_read = a_serde->ReadRecordData(&add_task_count, sizeof(add_task_count));
			if (current_read != sizeof(add_task_count)) return -1; else read_bytes += current_read;
			std::vector<add_task_t> add_tasks(add_task_count);
			for (std::uint32_t a = 0; a < add_task_count; ++a) {
				current_read = load_add_task(a_serde, add_tasks[a]);
				if (current_read < 0) return -1; else read_bytes += current_read;
			}
			a_task._add_tasks = std::move(add_tasks);                                               // _add_tasks

			uint8_t flag = 0;
			current_read = a_serde->ReadRecordData(&flag, sizeof(flag));
			if (current_read != sizeof(flag)) return -1; else read_bytes += current_read;
			a_task._sync = flag != 0;                                                               // _sync
			
			return read_bytes;
		}

		bool synchronizer::save(SKSE::SerializationInterface* a_serde)
		{
			if (!a_serde->OpenRecord('NGST', 1))
				return false;

			set_enabled(false);
			{
				std::scoped_lock lock(_mutex);

				if (!a_serde->WriteRecordData(&frame_index, sizeof(frame_index))) return false;

				for (const auto& slot : frames) {
					uint32_t task_count = slot.size();
					if (!a_serde->WriteRecordData(&task_count, sizeof(task_count))) return false;
					for (const auto& task : slot) {
						if (!save_task(a_serde, task))
							return false;
					}
				}
			}
			set_enabled(true);
			return true;
		}

		int32_t synchronizer::load(SKSE::SerializationInterface* a_serde)
		{
			// set_enabled(false);  // already set in clear()

			std::uint32_t type = 0;
			std::uint32_t version = 0;
			std::uint32_t length = 0;
			while (a_serde->GetNextRecordInfo(type, version, length)) {
				if (type == 'NGST' && version == 1) {   // SlaveTatsNG record
					std::scoped_lock lock(_mutex);
					int32_t  read_bytes = 0;
					uint32_t current_read = 0;

					current_read = a_serde->ReadRecordData(&frame_index, sizeof(frame_index));
					if (current_read != sizeof(frame_index)) return -1; else read_bytes += current_read;

					for (auto i = 0; i < frames_count; i++) {
						uint32_t task_count = 0;
						current_read = a_serde->ReadRecordData(&task_count, sizeof(task_count));
						if (current_read != sizeof(task_count)) return -1; else read_bytes += current_read;
						std::vector<sync_task> tasks;
						for (auto j = 0; j < task_count; j++) {
							sync_task task;
							current_read = load_task(a_serde, task);
							if (current_read < 0) return -1; else read_bytes += current_read;
							RE::FormID resolved_actor_id = 0;
							if (a_serde->ResolveFormID(task._actor_id, resolved_actor_id)) {   // Resolve form id
								task._actor_id = resolved_actor_id;
								tasks.push_back(std::move(task));
							} else {
								SKSE::GetTaskInterface()->AddTask([task] {  // Notify Papyrus callers, that form id couldn't be resolved
									if (auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton()) {
										for (auto stack_id : task._sync_waiters) {      // Notify Papyrus synchronize callers, that form id couldn't be resolved
											vm->ReturnLatentResult(stack_id, static_cast<std::int32_t>(-1));
										}
										for (auto& a : task._add_tasks) {            // Notify Papyrus add_tattoo callers, that form id couldn't be resolved
											if (a._papyrus_stack.has_value()) {
												vm->ReturnLatentResult(a._papyrus_stack.value(), static_cast<std::int32_t>(0));
											}
										}
									}	
									});
							}
						}
						frames[i] = std::move(tasks);
					}
					return read_bytes;
				}
			}
			return 0;  // No SlaveTatsNG record, new game (?)
		}
	

	}
}
