HINSTANCE DLLInstance = nullptr;

BOOL CALLBACK DllMain(HINSTANCE hInstance, DWORD reason, LPVOID)
{
	switch (reason)
	{
	case DLL_PROCESS_ATTACH: // DLL was loaded by an executable, store the instance of the DLL
	{
		DLLInstance = hInstance;
		break;
	}
	}

	return TRUE;
}