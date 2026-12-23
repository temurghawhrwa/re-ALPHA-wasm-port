/* Generated from h_export.cpp DLLEXPORT declarations. */
extern void ClientConnect(void);
extern void ClientDisconnect(void);
extern void ClientKill(void);
extern void DispatchBlocked(void);
extern void DispatchKeyValue(void);
extern void DispatchRestore(void);
extern void DispatchSave(void);
extern void DispatchSpawn(void);
extern void DispatchThink(void);
extern void DispatchTouch(void);
extern void DispatchUse(void);
extern void DllEntryPoint(void);
extern void GiveFnptrsToDll(void);
extern void PlayerPostThink(void);
extern void PlayerPreThink(void);
extern void PutClientInServer(void);
extern void SetChangeParms(void);
extern void SetNewParms(void);
extern void StartFrame(void);

static const struct { const char *name; void *fn; } g_StaticExports[] = {
	{ "ClientConnect", (void *)ClientConnect },
	{ "ClientDisconnect", (void *)ClientDisconnect },
	{ "ClientKill", (void *)ClientKill },
	{ "DispatchBlocked", (void *)DispatchBlocked },
	{ "DispatchKeyValue", (void *)DispatchKeyValue },
	{ "DispatchRestore", (void *)DispatchRestore },
	{ "DispatchSave", (void *)DispatchSave },
	{ "DispatchSpawn", (void *)DispatchSpawn },
	{ "DispatchThink", (void *)DispatchThink },
	{ "DispatchTouch", (void *)DispatchTouch },
	{ "DispatchUse", (void *)DispatchUse },
	{ "DllEntryPoint", (void *)DllEntryPoint },
	{ "GiveFnptrsToDll", (void *)GiveFnptrsToDll },
	{ "PlayerPostThink", (void *)PlayerPostThink },
	{ "PlayerPreThink", (void *)PlayerPreThink },
	{ "PutClientInServer", (void *)PutClientInServer },
	{ "SetChangeParms", (void *)SetChangeParms },
	{ "SetNewParms", (void *)SetNewParms },
	{ "StartFrame", (void *)StartFrame },
};
#define STATIC_EXPORT_COUNT (sizeof(g_StaticExports) / sizeof(g_StaticExports[0]))
