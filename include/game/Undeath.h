#pragma once

namespace Raven
{
	/// @brief The Undeath patch: the lich's phylactery takes the fall when it is ready.
	///
	/// With the phylactery perk, Undeath puts the player in an alias of NecroTrackingQuest that reacts to bleedout
	/// once per game day (NecroPerkPhylacteryRegenTimer): invulnerable for 15 seconds, then back at the phylactery if
	/// Health is still under half. On such a fall Raven opens no menu and leaves it to Undeath.
	class Undeath
	{
	public:
		/// @brief True when the Undeath patch is installed, the player fills an alias of NecroTrackingQuest and the
		/// phylactery's daily timer has run out: Undeath handles this fall.
		static bool TakesFall();
	};
}
