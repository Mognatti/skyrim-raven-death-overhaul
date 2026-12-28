#pragma once

namespace Raven
{
	/// @brief The respawn widget on the HUD (Prisma UI, Data/PrismaUI/views/Raven/hud.html): where you would respawn
	/// now (the destination the menu picks, with its fallbacks) and its place, on the side and spot the menu sets.
	/// Hidden in menus, while loading, on the downed screen, with the SKSE Menu Framework or a time-freezing overlay open,
	/// and with the HUD off.
	class Hud :
		public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		/// @brief Listens to menus and starts the watch thread. Main Menu counts as open from the start: the game
		/// begins there and its close event clears it.
		static void Register();

		/// @brief True while an overlay that sends no menu event is open: the SKSE Menu Framework, or any tool that
		/// freezes game time (IED with its "Freeze time" option, photo modes).
		static bool OverlayOpen();

		/// @brief Queues Update on the game thread. Safe from any thread.
		static void Refresh();

		/// @brief Tracks covering menus and updates at once: a loading screen stops the frames that would carry a queued update.
		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override;

	private:
		/// @brief True for a menu that covers the world (inventory, map, loading screen...).
		static bool Covers(std::string_view a_menu);
		/// @brief True when no covering menu is open and the HUD is showing.
		static bool WorldShowing();
		/// @brief Sends the widget its state when it changed: after a new place, a menu, or a setting. Notifications wait
		/// while an overlay is open, or they would stay on top of it. Game thread.
		static void Update();
		/// @brief Sends the state again even if unchanged (the page has just loaded).
		static void Resend();
		/// @brief Starts the thread that queues Update every 100 ms, from Register on: overlays such as the SKSE Menu
		/// Framework send no menu event and may swallow the key that opened them, so the widget polls. A thread, not a task
		/// that queues itself again: SKSE runs the task queue until it is empty, so that would never end. Any thread.
		static void Watch();

	};
}
