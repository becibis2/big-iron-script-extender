#include "API.h"
#include "AuxVars.h"
#include "Dependencies.h"
#include "Events.h"
#include "Papyrus/Registry.h"

namespace
{
	void OnMessage(F4SE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case F4SE::MessagingInterface::kPostLoad:
			// Every F4SE plugin is loaded by now: check the PMM JIP requirement, then hand it
			// (and any other listener) the shared interface.
			BigIron::Deps::CheckRequirements();
			BigIron::API::Broadcast();
			break;
		case F4SE::MessagingInterface::kGameDataReady:
			REX::INFO("Game data ready");
			BigIron::Events::Install();
			break;
		default:
			break;
		}
	}
}

F4SE_PLUGIN_LOAD(const F4SE::LoadInterface* a_f4se)
{
	F4SE::Init(a_f4se);

	REX::INFO("Big Iron Script Extender v{} loading", BigIron::API_VERSION);

	if (const auto papyrus = F4SE::GetPapyrusInterface(); !papyrus || !papyrus->Register(BigIron::Papyrus::RegisterAll)) {
		REX::CRITICAL("Failed to register Papyrus functions");
		return false;
	}

	BigIron::AuxVars::InstallSerialization();

	if (const auto messaging = F4SE::GetMessagingInterface()) {
		messaging->RegisterListener(OnMessage);
	}

	REX::INFO("Big Iron loaded");
	return true;
}
