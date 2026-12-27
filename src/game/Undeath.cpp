#include "game/Undeath.h"
#include "game/Patches.h"

namespace Raven
{
	namespace
	{
		constexpr auto kPlugin = "Undeath.esp"sv;
		constexpr RE::FormID kTrackingQuest = 0x014F8E;  ///< NecroTrackingQuest
		constexpr RE::FormID kRegenTimer = 0x3326D2;     ///< NecroPerkPhylacteryRegenTimer: the game day the phylactery works again
		constexpr RE::FormID kRegenPerk = 0x3326D5;      ///< NecroPhylacteryRegenPerk

		/// @brief Whether a reference alias of a_quest holds a_player.
		bool InAlias(RE::TESQuest* a_quest, RE::PlayerCharacter* a_player)
		{
			for (auto* alias : a_quest->aliases) {
				if (alias && alias->GetVMTypeID() == RE::BGSRefAlias::VMTYPEID) {
					if (static_cast<RE::BGSRefAlias*>(alias)->GetActorReference() == a_player) {
						return true;
					}
				}
			}
			return false;
		}
	}

	bool Undeath::TakesFall()
	{
		if (!Patches::Has(Patches::kUndeath)) {
			return false;
		}
		auto* data = RE::TESDataHandler::GetSingleton();
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* calendar = RE::Calendar::GetSingleton();
		auto* quest = data ? data->LookupForm<RE::TESQuest>(kTrackingQuest, kPlugin) : nullptr;
		auto* timer = data ? data->LookupForm<RE::TESGlobal>(kRegenTimer, kPlugin) : nullptr;
		auto* perk = data ? data->LookupForm<RE::BGSPerk>(kRegenPerk, kPlugin) : nullptr;
		if (!player || !calendar || !quest || !timer || !perk) {
			return false;
		}
		return player->HasPerk(perk) && timer->value < calendar->GetDaysPassed() && InAlias(quest, player);
	}
}
