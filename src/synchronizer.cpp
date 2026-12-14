#include "overlays.h"
#include "slots.h"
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

		void synchronizer::schedule_sync(RE::FormID a_actor_id, size_t a_frame_delay, std::optional<RE::VMStackID> a_stack_id)
		{
			std::scoped_lock lock(_mutex);
			if (auto* existing = find_task(a_actor_id)) {
				if (a_stack_id) {
					existing->_sync_waiters.push_back(*a_stack_id);
				}
				// A task queued by schedule_add has _sync = false: without this, the sync
				// asked for here never runs and a latent caller waits forever.
				existing->_sync = true;
				return;
			}

			sync_task task{ a_actor_id, 0, {}, {}, true };
			if (a_stack_id) {
				task._sync_waiters.push_back(*a_stack_id);
			}
			enqueue(std::move(task), a_frame_delay);
		}

		// Returns an error, if it is tried to apply the same tattoo twice
		fail_t synchronizer::schedule_add(RE::FormID a_actor_id, size_t a_frame_delay, add_task_t a_add_task) {
			std::scoped_lock lock(_mutex);
			if (auto* existing = find_task(a_actor_id)) {
				auto existing_add = std::find_if(existing->_add_tasks.begin(), existing->_add_tasks.end(), [a_add_task](const add_task_t& t) { return t._tattoo_id == a_add_task._tattoo_id; });
				if (existing_add != existing->_add_tasks.end()) {
					return true;  // add_tattoo for this tattoo is already scheduled
				}
				existing->_add_tasks.push_back(std::move(a_add_task));  // add add_task to add_tasks of existing task
				return false;                                           // done
			}
			sync_task task{ a_actor_id, 0, {}, {}, false };
			task._add_tasks.push_back(std::move(a_add_task));
			enqueue(std::move(task), a_frame_delay);
			return false;
		}

		void synchronizer::process_frame()
		{
			if (!is_enabled())
				return;

			struct completed_call
			{
				std::vector<RE::VMStackID>       waiters;
				std::variant<std::int32_t, bool> result;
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
					if (actor)
						processed++;

					bool to_be_continued = false;
					fail_t err = add_overlays_internal(actor, &to_be_continued);
					if (!actor || err || (to_be_continued && task._retry_num >= max_tries)) {
						if (!task._sync_waiters.empty()) {
							completed.push_back({ std::move(task._sync_waiters), true });  // return error
						}
						if (!task._add_tasks.empty()) {
							std::vector<RE::VMStackID> tattoo_waiters;
							std::vector<RE::VMStackID> error_waiters;
							for (const auto& a : task._add_tasks) {
								if (!a._papyrus_stack.has_value()) {
									continue;
								}
								if (a._return_tattoo) {
									tattoo_waiters.push_back(a._papyrus_stack.value());
								} else {
									error_waiters.push_back(a._papyrus_stack.value());
								}
							}
							if (!tattoo_waiters.empty()) {
								completed.push_back({ std::move(tattoo_waiters), std::int32_t{ 0 } });  // return 0 (int: no tattoo added)
							}
							if (!error_waiters.empty()) {
								completed.push_back({ std::move(error_waiters), true });  // return true (bool: error)
							}
						}
						continue;
					}
					if (to_be_continued) {
						task._retry_num++;
						enqueue(std::move(task), 3);
						continue;
					}
					
					// add tattoo tasks
					for (auto& a : task._add_tasks) {
						int32_t result = slots::add_and_get_tattoo_internal(actor, a._tattoo_id, a._slot, a._ignore_tattoo_locked);
						if (a._papyrus_stack.has_value()) {
							if (a._return_tattoo)
								completed.push_back({ { a._papyrus_stack.value() }, result });
							else
								completed.push_back({ { a._papyrus_stack.value() }, 0 == result });  // tattoo = 0 => error (bool)
						}
					}
					task._add_tasks.clear();

					// synchronize tattoo task
					if (!task._sync)
						continue;					
					
					to_be_continued = false;
					err = synchronize_tattoos_internal(actor, &to_be_continued);
					if (err || (to_be_continued && task._retry_num >= max_tries)) {
						if (!task._sync_waiters.empty()) {
							completed.push_back({ std::move(task._sync_waiters), true });  // error
						}
					} else {
						if (to_be_continued) {
							task._retry_num++;
							enqueue(std::move(task), 3);
						} else {
							if (!task._sync_waiters.empty()) {
								completed.push_back({ std::move(task._sync_waiters), false });  // success
							}
						}
					}
					
				} // end while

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
							std::visit([vm, stack_id](const auto& val) {
								vm->ReturnLatentResult(stack_id, val);
							}, item.result);
						}
					}
				}
			}
		}


	}

}
