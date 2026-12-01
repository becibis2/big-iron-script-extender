#pragma once

// Each Papyrus module registers its natives onto the "BigIron" script.
namespace BigIron::Papyrus
{
	void RegisterMath(VM& a_vm);
	void RegisterString(VM& a_vm);
	void RegisterFile(VM& a_vm);
	void RegisterForms(VM& a_vm);
	void RegisterRefs(VM& a_vm);
	void RegisterWeapons(VM& a_vm);
	void RegisterUI(VM& a_vm);
	void RegisterAuxVars(VM& a_vm);
	void RegisterInfo(VM& a_vm);
	void RegisterItems(VM& a_vm);
	void RegisterData(VM& a_vm);
	void RegisterCombat(VM& a_vm);
	void RegisterRefMaps(VM& a_vm);
	void RegisterMisc(VM& a_vm);
	void RegisterRecords(VM& a_vm);

	bool RegisterAll(VM* a_vm);
}
