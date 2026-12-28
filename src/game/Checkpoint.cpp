#include "game/Checkpoint.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "core/Types.h"
#include "game/Patches.h"
#include "vendor/SKSEMenuFramework.h"

namespace Raven
{
	namespace
	{
		constexpr RE::FormID kRavenBonfire = 0x83B;                              ///< Raven.esp: RavenBonfire
		constexpr RE::FormID kCampFireList = 0x02899F;                           ///< Campfire.esm: _Camp_HeatSources_Fire
		constexpr std::array<RE::FormID, 3> kCampHeatLists{ kCampFireList, 0x028F03, 0x028F06 };  ///< Campfire.esm: _Camp_HeatSources_Fire, _Fire_Medium, _All
		constexpr RE::FormID kSmiWarmUpList = 0x8AA;                             ///< ccQDRSSE001-SurvivalMode.esl: Survival_WarmUpObjectsList
		constexpr std::array<RE::FormID, 2> kCampSeats{ 0x0536E7, 0x07BEA2 };    ///< Campfire.esm: _Camp_CampfireSitMarkerPlayer, ..PlayerVR
	}

	void Checkpoint::Register()
	{
		static Checkpoint sink;
		if (auto* input = RE::BSInputDeviceManager::GetSingleton()) {
			input->AddEventSink<RE::InputEvent*>(&sink);
			Log::Info("Checkpoint key registered");
		}
		if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton()) {
			holder->AddEventSink<RE::TESFurnitureEvent>(&sink);
		}
		if (auto* ui = RE::UI::GetSingleton()) {
			ui->AddEventSink<RE::MenuOpenCloseEvent>(&sink);
		}
		AddFireToHeatSources();
	}

	void Checkpoint::AddFireToHeatSources()
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		auto* fire = data ? data->LookupForm(kRavenBonfire, "Raven.esp") : nullptr;
		if (!fire) {
			return;
		}
		const auto add = [&](RE::FormID a_list, std::string_view a_plugin) {
			auto* list = data->LookupForm<RE::BGSListForm>(a_list, a_plugin);
			if (list && !list->HasForm(fire)) {
				list->AddForm(fire);
			}
		};
		if (Patches::Has(Patches::kCampfire)) {
			for (const RE::FormID id : kCampHeatLists) {
				add(id, "Campfire.esm");
			}
			Log::Info("Raven's Fire counts as a fire for Campfire");
		}
		if (Patches::Has(Patches::kSmi)) {
			add(kSmiWarmUpList, "ccQDRSSE001-SurvivalMode.esl");
			Log::Info("Raven's Fire warms you for Survival Mode");
		}
	}

	bool Checkpoint::CanUseKey()
	{
		auto* ui = RE::UI::GetSingleton();
		auto* controls = RE::ControlMap::GetSingleton();
		if (!ui || ui->GameIsPaused() || ui->IsMenuOpen(RE::CursorMenu::MENU_NAME) || ui->IsMenuOpen(RE::Console::MENU_NAME) ||
			ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) || ui->IsItemMenuOpen() || ui->IsApplicationMenuOpen() || ui->IsModalMenuOpen()) {
			return false;
		}
		if (SKSEMenuFramework::IsInstalled() && SKSEMenuFramework::IsAnyBlockingWindowOpened()) {
			return false;
		}
		return !controls || (controls->GetRuntimeData().textEntryCount <= 0 && controls->IsMovementControlsEnabled());
	}

	void Checkpoint::Request(const char* a_source)
	{
		SKSE::GetTaskInterface()->AddTask([a_source] {
			SKSE::ModCallbackEvent event{ "Raven_Checkpoint", a_source, 0.0f, nullptr };
			if (auto* source = SKSE::GetModCallbackEventSource()) {
				source->SendEvent(&event);
				Log::Info(std::string("Checkpoint requested: ") + a_source);
			}
		});
	}

	bool Checkpoint::IsCampfireSeat(const RE::TESForm* a_base)
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		if (!a_base || !data) {
			return false;
		}
		return std::ranges::any_of(kCampSeats, [&](RE::FormID a_local) { return data->LookupForm(a_local, "Campfire.esm") == a_base; });
	}

	bool Checkpoint::IsWorkstation(const RE::TESForm* a_base)
	{
		const auto* furniture = a_base ? a_base->As<RE::TESFurniture>() : nullptr;
		if (!furniture) {
			return false;
		}
		if (furniture->workBenchData.benchType.get() != RE::TESFurniture::WorkBenchData::BenchType::kNone) {
			return true;
		}
		bool crafting = false;
		furniture->ForEachKeyword([&](const RE::BGSKeyword* a_keyword) {
			const std::string_view id = a_keyword ? a_keyword->GetFormEditorID() : "";
			crafting = id.starts_with("Crafting") || id.starts_with("isCrafting") || id == "isSmelter" || id == "isTanning";
			return crafting ? RE::BSContainer::ForEachResult::kStop : RE::BSContainer::ForEachResult::kContinue;
		});
		return crafting;
	}

	bool Checkpoint::IsTask(const RE::TESForm* a_base)
	{
		const auto* furniture = a_base ? a_base->As<RE::TESFurniture>() : nullptr;
		if (!furniture) {
			return false;
		}
		using Marker = RE::TESFurniture::ActiveMarker;
		if (!furniture->furnFlags.any(Marker::kCanSit, Marker::kCanSleep)) {
			return true;
		}
		constexpr std::array<std::string_view, 7> kRests{ "isSitCrossLegged", "isSitLedge", "isBarStool", "isJarlChair", "isLayDown",
			"isWritingChair", "isBeastRace" };
		constexpr std::array<std::string_view, 4> kWork{ "FurnitureWoodChoppingBlock", "FurnitureResourceObjectSawmill", "FurnitureExecutioner",
			"FurnitureCounterLeanMarker" };
		bool task = false;
		furniture->ForEachKeyword([&](const RE::BGSKeyword* a_keyword) {
			const std::string_view id = a_keyword ? a_keyword->GetFormEditorID() : "";
			const bool interaction = id.size() > 2 && (id[0] == 'i' || id[0] == 'I') && id[1] == 's' && std::isupper(static_cast<unsigned char>(id[2]));
			task = (interaction && !std::ranges::any_of(kRests, [&](std::string_view a_rest) { return a_rest == id; })) ||
			       std::ranges::any_of(kWork, [&](std::string_view a_work) { return a_work == id; });
			return task ? RE::BSContainer::ForEachResult::kStop : RE::BSContainer::ForEachResult::kContinue;
		});
		return task;
	}

	bool Checkpoint::CampfireCheckpointsOn()
	{
		return Settings::GetBool(Key::bCampfireCheckpoint) && Patches::Has(Patches::kCampfire) &&
		       Settings::GetInt(Key::iRespawnDestination) != ToInt(Destination::kBed);
	}

	bool Checkpoint::InBed()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return false;
		}
		using State = RE::SIT_SLEEP_STATE;
		const auto state = player->AsActorState()->GetSitSleepState();
		return state == State::kWantToSleep || state == State::kWaitingForSleepAnim || state == State::kIsSleeping;
	}

	bool Checkpoint::NearFire()
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		auto* fires = data ? data->LookupForm<RE::BGSListForm>(kCampFireList, "Campfire.esm") : nullptr;
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* tes = RE::TES::GetSingleton();
		if (!fires || !player || !tes) {
			return false;
		}
		bool found = false;
		tes->ForEachReferenceInRange(player, kFireReach, [&](RE::TESObjectREFR* a_ref) {
			const auto* base = a_ref ? a_ref->GetBaseObject() : nullptr;
			if (base && !a_ref->IsDisabled() && fires->HasForm(base)) {
				found = true;
				return RE::BSContainer::ForEachResult::kStop;
			}
			return RE::BSContainer::ForEachResult::kContinue;
		});
		return found;
	}

	RE::BSEventNotifyControl Checkpoint::ProcessEvent(const RE::TESFurnitureEvent* a_event, RE::BSTEventSource<RE::TESFurnitureEvent>*)
	{
		if (!a_event || a_event->type.get() != RE::TESFurnitureEvent::FurnitureEventType::kEnter || !a_event->actor || !a_event->actor->IsPlayerRef() ||
			!a_event->targetFurniture || !CampfireCheckpointsOn()) {
			return RE::BSEventNotifyControl::kContinue;
		}
		const auto* base = a_event->targetFurniture->GetBaseObject();
		const bool seat = IsCampfireSeat(base);
		if (!seat && (IsWorkstation(base) || IsTask(base))) {
			return RE::BSEventNotifyControl::kContinue;
		}
		SKSE::GetTaskInterface()->AddTask([seat] {
			if (!InBed() && (seat || NearFire())) {
				Request("campfire");
			}
		});
		return RE::BSEventNotifyControl::kContinue;
	}

	RE::BSEventNotifyControl Checkpoint::ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
	{
		if (!a_event || !a_event->opening || a_event->menuName != RE::SleepWaitMenu::MENU_NAME) {
			return RE::BSEventNotifyControl::kContinue;
		}
		if (!InBed() && CampfireCheckpointsOn() && NearFire()) {
			Request("campfire");
		}
		return RE::BSEventNotifyControl::kContinue;
	}

	RE::BSEventNotifyControl Checkpoint::ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*)
	{
		const int key = Settings::GetInt(Key::iKeyCheckpoint);
		if (!a_events || key <= 0) {
			return RE::BSEventNotifyControl::kContinue;
		}
		for (auto* event = *a_events; event; event = event->next) {
			if (event->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
				continue;
			}
			auto* button = event->AsButtonEvent();
			if (button && button->IsDown() && static_cast<int>(button->GetIDCode()) == key && CanUseKey()) {
				Request("key");
			}
		}
		return RE::BSEventNotifyControl::kContinue;
	}
}
