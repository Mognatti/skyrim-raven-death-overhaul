#pragma once

namespace Raven
{
	/// @brief The Undeath patch: the lich's phylactery takes the fall when it is ready.
	///
	/// With the phylactery perk (NecroPhylacteryRegenPerk), Undeath puts the player in an alias of NecroTrackingQuest
	/// that reacts to bleedout. Undeath alone: once per game day (NecroPerkPhylacteryRegenTimer), invulnerable for
	/// 15 seconds, then back at the phylactery if Health is still under half. With Undeath - Classical Lichdom
	/// (UndeathFixes.esp): every fall, straight back to the phylactery; it no longer sets the timer, and fills the
	/// alias again after each return. On such a fall Raven opens no menu and leaves it to Undeath.
	class Undeath
	{
	public:
		/// @brief True when the Undeath patch is installed, the player has the phylactery perk and fills an alias of
		/// NecroTrackingQuest, and the daily timer has run out (always, with Classical Lichdom): Undeath handles this fall.
		static bool TakesFall();
	};
}
