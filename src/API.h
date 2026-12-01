#pragma once

// Plugin-to-plugin interface (include/BigIronAPI.h), used by PMM JIP F4SE.
namespace BigIron::API
{
	// Call on F4SE kPostLoad, once every plugin has registered its listeners.
	void Broadcast();
}
