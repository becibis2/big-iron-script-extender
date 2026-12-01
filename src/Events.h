#pragma once

// Engine events forwarded to Papyrus as F4SE external events (see Events.cpp).
namespace BigIron::Events
{
	// Call once on F4SE kGameDataReady, when the player and event sources exist.
	void Install();
}
