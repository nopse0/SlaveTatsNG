#pragma once

namespace slavetats_ng
{
	namespace config
	{
		struct ConfigData
		{
			std::string logLevel = "info";
			std::string logFlushLevel = "info";
			std::string logPatternFormat = "[%T.%f] [%=5t] [%n] [%L] [%s:%#] %v";
			std::map<std::string, std::string> logLevels;
			std::string skeeDllName = "skee64.dll";
			std::string blankTextureName = R"(textures\actors\character\overlays\default.dds)";
			int         modReset = 0;
			bool        vmHook = false;
		};

		class Config : public singleton<Config>
		{
		public:
			ConfigData  data;
		};

	}
}
