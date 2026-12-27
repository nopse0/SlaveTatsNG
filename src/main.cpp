#include "jcontainers_wrapper.h"
#include "nioverride.h"
#include "papyrus_interface.h"
#include "config.h"
#include "threading.h"
#include "utility.h"
#include "cache.h"
#include "overlays.h"
#include "spdlog/cfg/helpers.h"
#include "spdlog/sinks/sink.h"
#include "synchronizer.h"
#include "glaze/glaze.hpp"

#include "SlaveTatsNG_InterFace.h"

namespace slavetats
{
	extern Addresses addresses_instance;
}

namespace slavetats_ng
{
	const char* const config_file = "data/skse/plugins/SlaveTatsNG/SlaveTatsNG.json";
}

namespace main_loop
{
	void install();
}

namespace
{
	// Clean start, don't load data from save game (this is only guaranteed to work, if the player was in the idle state, when saving the game, otherwise
	// ai packages may already have been assigned to npcs, which are not removed, if starting in the idle state)
	bool ModReset = false;

	// 2. Erstelle den Event Sink 
	class NiNodeUpdateEventSink : public RE::BSTEventSink<SKSE::NiNodeUpdateEvent>, public singleton<NiNodeUpdateEventSink>
	{
	public:
		RE::BSEventNotifyControl ProcessEvent(const SKSE::NiNodeUpdateEvent* a_event, RE::BSTEventSource<SKSE::NiNodeUpdateEvent>* a_eventSource) override
		{
			if (!a_event || !a_event->reference) {
				return RE::BSEventNotifyControl::kContinue;
			}
			RE::Actor* actor = skyrim_cast<RE::Actor*>(a_event->reference);
			if (actor) {
				int applied = slavetats_ng::jcwrapper::JFormDB::getObj(actor, ".SlaveTats.applied");
				if (applied == 0) {
					return RE::BSEventNotifyControl::kContinue;
				}
				slavetats_ng::jcwrapper::JFormDB::setInt(actor, ".SlaveTats.updated", 1);
				auto formId = actor->GetFormID();
				slavetats_ng::synchronizer::synchronizer::get_instance().schedule_sync(formId, 3, std::nullopt);
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	void RegisterNiNodeSink()
	{
		auto eventSource = SKSE::GetNiNodeUpdateEventSource();
		if (eventSource) {
			eventSource->AddEventSink(&NiNodeUpdateEventSink::get_instance());
		}
	}


	void InitializePapyrus()
	{
		SKSE::GetPapyrusInterface()->Register(
			[](RE::BSScript::IVirtualMachine* vm) { return slavetats_ng::papyrus::register_functions(vm, 
				slavetats_ng::config::Config::get_instance().data.vmHook); });
	}

	void InitializeLoggers(const slavetats_ng::config::ConfigData& cfg)
	{
		spdlog::set_pattern(cfg.logPatternFormat);

		std::string cfg_string = cfg.logLevel;
		for (const auto& [logger_name, level] : cfg.logLevels) {
			cfg_string += std::format(",{}={}", logger_name, level);
		}

		spdlog::cfg::helpers::load_levels(cfg_string);

		// Flush level
		auto flush_level = spdlog::level::from_str(cfg.logFlushLevel);
		spdlog::flush_on(flush_level);

		logger::info("Log level of global logger: '{}', flush level of all loggers: '{}'",
			spdlog::level::to_string_view(spdlog::default_logger()->level()),
			spdlog::level::to_string_view(spdlog::default_logger()->flush_level()));
	}

	std::string getJContainersPluginName()
	{
		auto patchVersion = REL::Module::get().version().patch();

		std::string pluginName{ "JContainers64" };
		if (REL::Module::IsVR()) {
			pluginName = "JContainersVR";
		} else if (patchVersion == 659 || patchVersion == 1179) {
			pluginName = "JContainersGOG";
		}

		return pluginName;
	}

	void InitializeSerialization(bool a_reset)
	{
		auto serialization = SKSE::GetSerializationInterface();
		release_assert(serialization);

		serialization->SetUniqueID('NGST');

		serialization->SetRevertCallback([](SKSE::SerializationInterface*) {
			slavetats_ng::synchronizer::synchronizer::get_instance().clear();
		});

		serialization->SetSaveCallback([](SKSE::SerializationInterface* a_serde) {
			slavetats_ng::synchronizer::synchronizer::get_instance().save(a_serde);
		});

		if (a_reset) {
			logger::info("Clean start, save game data ignored");
		} else {
			serialization->SetLoadCallback([](SKSE::SerializationInterface* a_serde) {
				slavetats_ng::synchronizer::synchronizer::get_instance().load(a_serde);
			});
		}
	}

	void messagingHook(SKSE::MessagingInterface::Message* a_message)
	{
		switch (a_message->type) {
		case SKSE::MessagingInterface::kPostLoad:
			{
				std::string pluginName = getJContainersPluginName();
				logger::info("JContainers Plugin Name seems to be: {}", pluginName);

				SKSE::GetMessagingInterface()->RegisterListener(pluginName.c_str(), [](SKSE::MessagingInterface::Message* a_msg) {
					logger::info("a_msg={}, msgtype={}, message_root_interface={}", (void*)a_msg, a_msg ? a_msg->type : -1, (int)jc::message_root_interface);
					if (a_msg && a_msg->type == jc::message_root_interface) {
						const jc::root_interface* root = jc::root_interface::from_void(a_msg->data);
						logger::info("root_interface={}", (void*)root);
						if (root)
							// Seems to be a deadlock or so here, so we defer the actual JContainers initialization
							slavetats_ng::jcwrapper::JCWrapper::get_instance().PreInit(root);
					}
				});
			}
			break;

		case SKSE::MessagingInterface::kPostPostLoad:
			// publish C++ interface	
			SKSE::GetMessagingInterface()->Dispatch(slavetats::MessageType::Interface, (void*)&slavetats::addresses_instance, sizeof(void*), nullptr);
			break;

		case SKSE::MessagingInterface::kDataLoaded:
			{
				slavetats_ng::jcwrapper::JCWrapper::get_instance().Init();
				slavetats_ng::nioverride::detail::init();
				main_loop::install();
				RegisterNiNodeSink();
				InitializeSerialization(ModReset);
			}
			break;

		case SKSE::MessagingInterface::kSaveGame:
			{
				auto system = &slavetats_ng::utility::System::get_instance();
				system->set_last_save_time();
			}
			break;

		
		case SKSE::MessagingInterface::kNewGame:
			slavetats_ng::synchronizer::synchronizer::get_instance().set_enabled(true);
			break;

		case SKSE::MessagingInterface::kPostLoadGame:
			{
				// Force SlaveTats to update it's cache of installed tattoos
				auto areas = slavetats_ng::compile_cache();
				logger::info("kPostLoadGame: Recompiled SlaveTats cache, cache id: {}", areas);

				slavetats_ng::synchronizer::synchronizer::get_instance().set_enabled(true);
			}
			break;

		default:
			break;
		}
	}
}

bool load_config(const std::string& path, slavetats_ng::config::ConfigData& cfg)
{
	const std::filesystem::path config_path{ path };
	std::error_code             fs_error;

	if (!std::filesystem::exists(config_path, fs_error)) {
		if (fs_error) {
			logger::error("Failed to check config file {}: {}", path, fs_error.message());
			return false;
		}

		// cfg enthält hier die Standardwerte aus ConfigData.
		if (!config_path.parent_path().empty()) {
			std::filesystem::create_directories(config_path.parent_path(), fs_error);
			if (fs_error) {
				logger::error("Failed to create config directory for {}: {}", path, fs_error.message());
				return true;  // Standardwerte trotzdem verwenden
			}
		}

		std::string         buffer;
		constexpr glz::opts write_options{
			.prettify = true
		};

		if (auto ec = glz::write_file_json<write_options>(cfg, path, buffer); ec) {
			logger::error("Failed to write default config {}: {}", path, glz::format_error(ec, buffer));
		} else {
			logger::info("Created default config: {}", path);
		}

		return true;
	}

	std::string         buffer;
	constexpr glz::opts read_options{
		.comments = true,
		.error_on_unknown_keys = false
	};

	if (auto ec = glz::read_file_json<read_options>(cfg, path, buffer); ec) {
		logger::error("Failed to parse {}: {}", path, glz::format_error(ec, buffer));
		return false;
	}

	return true;
}


extern "C" __declspec(dllexport) bool SKSEPlugin_Load(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse, SKSE::InitInfo{ .logRotate = 2 });

	slavetats_ng::config::ConfigData cfg;
	if (load_config(slavetats_ng::config_file, cfg))
		slavetats_ng::config::Config::get_instance().data = cfg;
	else
		logger::error("Parsing failed, using default configuration");

	InitializeLoggers(slavetats_ng::config::Config::get_instance().data);
	InitializePapyrus();

	logger::info("Game version : {}", a_skse->RuntimeVersion().string());

	const auto messaging = SKSE::GetMessagingInterface();
	messaging->RegisterListener(messagingHook);

	// Memory for hooks
	SKSE::AllocTrampoline(1400);

	return true;
}
