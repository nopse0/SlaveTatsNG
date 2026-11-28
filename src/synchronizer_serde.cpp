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

		static bool save_task(SKSE::SerializationInterface* a_serde, const sync_task& a_task)
		{
			if (!a_serde->WriteRecordData(&a_task._actor_id, sizeof(a_task._actor_id))) return false;
			if (!a_serde->WriteRecordData(&a_task._retry_num, sizeof(a_task._retry_num))) return false;
			const auto waiter_count = static_cast<std::uint32_t>(a_task._waiters.size());
			if (!a_serde->WriteRecordData(&waiter_count, sizeof(waiter_count))) return false;
			for (auto stack_id : a_task._waiters) {
				if (!a_serde->WriteRecordData(&stack_id, sizeof(stack_id))) return false;
			}
			return true;
		}

		static int32_t load_task(SKSE::SerializationInterface* a_serde, sync_task& a_task)
		{
			int32_t  read_bytes = 0;
			uint32_t current_read = 0; 
			current_read = a_serde->ReadRecordData(&a_task._actor_id, sizeof(a_task._actor_id));
			if (current_read != sizeof(a_task._actor_id)) return -1; else read_bytes += current_read;
			current_read = a_serde->ReadRecordData(&a_task._retry_num, sizeof(a_task._retry_num));
			if (current_read != sizeof(a_task._retry_num)) return -1; else read_bytes += current_read;
			
			uint32_t waiter_count = 0;
			current_read = a_serde->ReadRecordData(&waiter_count, sizeof(waiter_count));
			if (current_read != sizeof(waiter_count)) return -1; else read_bytes += current_read;

			std::vector<RE::VMStackID> waiters(waiter_count);
			for (std::uint32_t w = 0; w < waiter_count; ++w) {
				current_read = a_serde->ReadRecordData(&(waiters[w]), sizeof(waiters[w]));
				if (current_read != sizeof(waiters[w])) return -1; else read_bytes += current_read;
			}
			a_task._waiters = std::move(waiters);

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
										for (auto stack_id : task._waiters) {
											vm->ReturnLatentResult(stack_id, static_cast<std::int32_t>(-1));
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
