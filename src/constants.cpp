#include "nioverride.h"
namespace NiOverride = slavetats_ng::nioverride;

namespace slavetats_ng
{
	RE::BSFixedString VERSION()
	{
		return "2.0.0";
	}

	RE::BSFixedString ROOT()
	{
		return "Data\\Textures\\";
	}

	RE::BSFixedString PREFIX()
	{
		return "Actors\\Character\\slavetats\\";
	}

	int SLOTS(RE::BSFixedString a_area)
	{
		if (a_area == "Body")
			return NiOverride::GetNumBodyOverlays();
		else if (a_area == "Face")
			return NiOverride::GetNumFaceOverlays();
		else if (a_area == "Hands")
			return NiOverride::GetNumHandOverlays();
		else if (a_area == "Feet")
			return NiOverride::GetNumFeetOverlays();
		else
			return 0;
	}
}
