#pragma once

namespace slavetats_ng
{

	namespace synchronizer
	{

		struct sync_task
		{
			RE::FormID  _actor_id;
			uint32_t    _retry_num = 0;
			std::vector<RE::VMStackID> _waiters;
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
			void schedule(RE::FormID a_actor_id, size_t a_frame_delay, std::optional<RE::VMStackID> a_stack_id);
			void process_frame();

			// SKSE serialization:
			void clear();
			bool save(SKSE::SerializationInterface* a_serde);
			int32_t load(SKSE::SerializationInterface* a_serde);
		};

	}

}
