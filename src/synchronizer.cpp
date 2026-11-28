#include "overlays.h"
#include "synchronizer.h"

namespace slavetats_ng
{

	namespace synchronizer
	{

		void synchronizer::enqueue(sync_task a_task, size_t a_frame_delay)
		{
			if (a_frame_delay >= frames_count) {
				a_frame_delay = frames_count - 1;
			}
			size_t target_slot = (frame_index + a_frame_delay) % frames_count;
			frames[target_slot].push_back(a_task);
		}

		sync_task* synchronizer::find_task(RE::FormID a_actor_id)
		{
			for (auto& slot : frames) {
				auto it = std::find_if(slot.begin(), slot.end(), [a_actor_id](const sync_task& t) {
					return t._actor_id == a_actor_id;
				});
				if (it != slot.end()) {
					return &(*it);
				}
			}
			return nullptr;
		}

		bool synchronizer::is_scheduled(RE::FormID a_actor_id) const
		{
			std::scoped_lock lock(_mutex);
			return const_cast<synchronizer*>(this)->find_task(a_actor_id) != nullptr;
		}

		void synchronizer::schedule(RE::FormID a_actor_id, size_t a_frame_delay, std::optional<RE::VMStackID> a_stack_id)
		{
			std::scoped_lock lock(_mutex);
			if (auto* existing = find_task(a_actor_id)) {
				if (a_stack_id) {
					existing->_waiters.push_back(*a_stack_id);
				}
				return;
			}

			sync_task task{ a_actor_id, 0, {} };
			if (a_stack_id) {
				task._waiters.push_back(*a_stack_id);
			}
			enqueue(std::move(task), a_frame_delay);
		}

		void synchronizer::process_frame()
		{
			if (!is_enabled())
				return;

			struct completed_call
			{
				std::vector<RE::VMStackID> waiters;
				std::int32_t               result;
			};
			std::vector<completed_call> completed;

			{
				std::scoped_lock lock(_mutex);
				auto&            slot = frames[frame_index];
				size_t           processed = 0;

				while (processed < max_tasks_per_frame && !slot.empty()) {
					auto task = std::move(slot.back());
					slot.pop_back();

					auto* actor = RE::TESForm::LookupByID<RE::Actor>(task._actor_id);
					if (!actor) {
						if (!task._waiters.empty()) {
							completed.push_back({ std::move(task._waiters), -1 }); // actor doesn't exist anymore
						}
						continue;
					}
					processed++;

					bool to_be_continued = false;
					auto err = synchronize_tattoos_internal(actor, &to_be_continued);

					if (!err && to_be_continued) {  // synchronize_tattoos_internal hasn't finished yet
						if (task._retry_num < max_tries) {
							task._retry_num++;
							enqueue(std::move(task), 3);
							continue;
						}
						if (!task._waiters.empty()) {  // max_tries exceeded
							completed.push_back({ std::move(task._waiters), -2 });
						}
					} else {
						if (!task._waiters.empty()) {
							completed.push_back({ std::move(task._waiters), static_cast<std::int32_t>(err) });  // return code of synchronize_tattoos
						}
					}
				}

				if (slot.empty()) {
					frame_index = (frame_index + 1) % frames_count;
				}
			}  // _mutex is unlocked here

			// VM may call synchronously here again, that's why we return the latent results after the loop!
			// Also, this may trigger calls from tasklets, so it must be outside the scoped_lock, otherwise
			// deadlock between my lock and the VM lock is possible (though this is of no concern here,
			// because 'synchronize_tattoos_internal' can crash the game, if executed concurrently to the main
			// thread, so 'callableFromTasklets' has to be 'false' anyway)

			if (!completed.empty()) {
				if (auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton()) {
					for (const auto& item : completed) {
						for (auto stack_id : item.waiters) {
							vm->ReturnLatentResult(stack_id, item.result);  
						}
					}
				}
			}
		}


	}

}
