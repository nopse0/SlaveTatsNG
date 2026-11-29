#pragma once

namespace slavetats_ng
{

	namespace synchronizer
	{
		enum class task_t
		{
			Sync = 0,
			Add = 1
		};

		struct add_task_t
		{
			int32_t                      _tattoo_id = 0;                 // needed for add_and_get_tattoo_internal
			int32_t                      _slot = 0;                      // needed for add_and_get_tattoo_internal
			int32_t                      _ignore_tattoo_locked = false;  // needed for add_and_get_tattoo_internal
			std::optional<RE::VMStackID> _papyrus_stack = 0;             // Papyrus call stack
			bool                         _return_tattoo = false;         // if the tattoo shall be returned, or an error code (bool)
		};

		struct sync_task
		{
			RE::FormID                 _actor_id;
			uint32_t                   _retry_num = 0;
			std::vector<RE::VMStackID> _sync_waiters;
			std::vector<add_task_t>    _add_tasks;
			bool                       _sync = false;
		};

		class synchronizer : public singleton<synchronizer>
		{
			static constexpr size_t frames_count = 6;
			static constexpr size_t max_tries = 3;
			
			size_t                  frame_index = 0;
			size_t                  max_tasks_per_frame = 5;
			std::atomic_bool        _enabled{ false };
			mutable std::recursive_mutex _mutex;
			std::array<std::vector<sync_task>, frames_count> frames;

			void enqueue(sync_task a_task, size_t a_frame_delay);
			sync_task* find_task(RE::FormID a_actor_id);

		public:
			inline bool is_enabled() { return _enabled.load(std::memory_order_acquire); }
			inline void set_enabled(bool a_enabled) { _enabled.store(a_enabled, std::memory_order_relaxed); }
			bool is_scheduled(RE::FormID a_actor_id) const;
			void schedule_sync(RE::FormID a_actor_id, size_t a_frame_delay, std::optional<RE::VMStackID> a_stack_id);
			fail_t schedule_add(RE::FormID a_actor_id, size_t a_frame_delay, add_task_t a_add_task);
			void process_frame();

			// SKSE serialization:
			void clear();
			bool save(SKSE::SerializationInterface* a_serde);
			int32_t load(SKSE::SerializationInterface* a_serde);
		};

	}

}
