// Game events delivered to Papyrus as F4SE external events.
//
// A script subscribes with F4SE's ScriptObject.RegisterForExternalEvent(eventName, callback)
// (or the BigIron.RegisterFor* helpers); F4SE keeps those registrations in its co-save. When
// the engine raises the event, Big Iron calls each registered callback with typed arguments.
//
// Ports JohnnyGuitar's SetJohnnyOnAddPerk/OnRemovePerk (BigIron_OnPerkChanged) and
// SetJohnnyOnLimbGone (BigIron_OnLimbCrippled), and adds level-up, lock-pick and
// terminal-hack events, which Fallout 4 only exposes to the Story Manager.
//
// Event layouts: PerkValueChangedEvent is in this CommonLibF4 and in LucaDotGit/CommonLibF4;
// TESLimbCrippleEvent's layout matches LucaDotGit/CommonLibF4 and lelsliem/SUP_F4SE_AE, and
// its source getter is Address Library ID 2201847 (1.11 runtime), checked present in
// version-1-11-240-0.bin.
#include "Events.h"

namespace RE
{
	class TESLimbCrippleEvent
	{
	public:
		NiPointer<TESObjectREFR> target;    // 00
		ActorValueInfo*          limb;      // 08
		bool                     crippled;  // 10
		bool                     partial;   // 11
	};
	static_assert(sizeof(TESLimbCrippleEvent) == 0x18);
}

namespace BigIron::Events
{
	namespace
	{
		// Calls every script registered for a_event with the given arguments.
		template <class... Args>
		void Send(std::string_view a_event, Args... a_args)
		{
			const auto papyrus = F4SE::GetPapyrusInterface();
			const auto game = RE::GameVM::GetSingleton();
			const auto vm = game ? game->GetVM() : nullptr;
			if (!papyrus || !vm) {
				return;
			}
			struct Context
			{
				RE::BSScript::IVirtualMachine* vm;
				std::tuple<Args...>            args;
			} ctx{ vm.get(), std::make_tuple(a_args...) };

			papyrus->GetExternalEventRegistrations(a_event, &ctx,
				[](std::uint64_t a_handle, const char* a_script, const char* a_callback, void* a_data) {
					auto& c = *static_cast<Context*>(a_data);
					std::apply([&](auto... a_unpacked) {
						c.vm->DispatchMethodCall(a_handle, RE::BSFixedString(a_script), RE::BSFixedString(a_callback), nullptr, a_unpacked...);
					},
						c.args);
				});
		}

		RE::Actor* ActorFrom(const RE::ActorHandle& a_handle)
		{
			return a_handle.get().get();
		}

		// ---- perks (player) ----------------------------------------------------------------
		class PerkSink final : public RE::BSTEventSink<RE::PerkValueEvents::PerkValueChangedEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::PerkValueEvents::PerkValueChangedEvent& a_event, RE::BSTEventSource<RE::PerkValueEvents::PerkValueChangedEvent>*) override
			{
				const auto actor = ActorFrom(a_event.owner);
				const bool added = a_event.changeType == RE::PerkValueEvents::Type::kAdd;
				Send("BigIron_OnPerkChanged"sv, static_cast<RE::TESForm*>(actor), static_cast<RE::TESForm*>(a_event.perk), static_cast<std::int32_t>(a_event.rank), added);
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		// ---- crippled limbs (any actor) ------------------------------------------------------
		RE::BSTEventSource<RE::TESLimbCrippleEvent>* LimbSource()
		{
			using func_t = RE::BSTEventSource<RE::TESLimbCrippleEvent>* (*)();
			static REL::Relocation<func_t> func{ REL::ID(2201847) };
			return func();
		}

		class LimbSink final : public RE::BSTEventSink<RE::TESLimbCrippleEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::TESLimbCrippleEvent& a_event, RE::BSTEventSource<RE::TESLimbCrippleEvent>*) override
			{
				Send("BigIron_OnLimbCrippled"sv, static_cast<RE::TESForm*>(a_event.target.get()), static_cast<RE::TESForm*>(a_event.limb), a_event.crippled);
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		// ---- player progress (Story Manager events) --------------------------------------------
		class LevelSink final : public RE::BSTEventSink<RE::LevelIncrease::Event>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::LevelIncrease::Event& a_event, RE::BSTEventSource<RE::LevelIncrease::Event>*) override
			{
				Send("BigIron_OnLevelIncrease"sv, static_cast<std::int32_t>(a_event.newLevel));
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		class LockSink final : public RE::BSTEventSink<RE::LocksPicked::Event>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::LocksPicked::Event&, RE::BSTEventSource<RE::LocksPicked::Event>*) override
			{
				Send("BigIron_OnLockPicked"sv);
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		class TerminalSink final : public RE::BSTEventSink<RE::TerminalHacked::Event>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::TerminalHacked::Event& a_event, RE::BSTEventSource<RE::TerminalHacked::Event>*) override
			{
				Send("BigIron_OnTerminalHacked"sv, static_cast<RE::TESForm*>(a_event.terminal.get().get()));
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		PerkSink     g_perkSink;
		LimbSink     g_limbSink;
		LevelSink    g_levelSink;
		LockSink     g_lockSink;
		TerminalSink g_terminalSink;
		bool         g_installed = false;
	}

	void Install()
	{
		if (g_installed) {
			return;
		}
		g_installed = true;

		if (const auto player = RE::PlayerCharacter::GetSingleton()) {
			static_cast<RE::BSTEventSource<RE::PerkValueEvents::PerkValueChangedEvent>*>(player)->RegisterSink(&g_perkSink);
		} else {
			REX::WARN("Events: no player yet; perk events unavailable");
		}
		if (const auto src = LimbSource()) {
			src->RegisterSink(&g_limbSink);
		}
		if (const auto src = RE::LevelIncrease::GetEventSource()) {
			src->RegisterSink(&g_levelSink);
		}
		if (const auto src = RE::LocksPicked::GetEventSource()) {
			src->RegisterSink(&g_lockSink);
		}
		if (const auto src = RE::TerminalHacked::GetEventSource()) {
			src->RegisterSink(&g_terminalSink);
		}
		REX::INFO("Events: sinks installed");
	}
}
